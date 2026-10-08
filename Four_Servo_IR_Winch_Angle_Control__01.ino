/*
  IR remote + four winches + MPU6050 angle display
  Board: Arduino UNO

  CONTROL LOGIC (semi-automatic)
  ---------------------------------------
  The MPU6050 measures tilt and the OLED displays the angle.
  The angle does NOT automatically move the winches.
  The operator uses the IR remote to run the left group inward,
  the right group outward, or both groups at the same time.

  WIRING
  ---------------------------------------
  HX1838 IR receiver:  S -> D3, + -> 5V, - -> GND
  Left servo 1 signal:      -> D5
  Left servo 2 signal:      -> D6
  Right servo 1 signal:     -> D9
  Right servo 2 signal:     -> D10
  MPU6050 and OLED SDA:      -> A4
  MPU6050 and OLED SCL:      -> A5
  MPU6050 and OLED VCC/GND:  -> 5V/GND (use module ratings)

  Power all four continuous-rotation servos from an external,
  regulated 6 V supply. Connect the external supply GND to Arduino GND.
  Do NOT power the servos from the Arduino 5 V pin.

  REMOTE
  ---------------------------------------
  LEFT  : immediately run the two left winches IN
  RIGHT : immediately run the two right winches OUT
  0     : run left IN and right OUT at the same time
  1     : low speed
  2     : medium speed
  3     : high speed
  OK    : emergency stop for all four winches

  Example: press 2 for medium speed, then press LEFT.
  Pressing 1, 2 or 3 while moving changes the speed immediately.
*/

#include <Wire.h>
#include <IRremote.hpp>
#include <Servo.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <SSD1306Ascii.h>
#include <SSD1306AsciiWire.h>

// ---------------- Pins and I2C addresses ----------------
const byte IR_PIN = 3;
const byte LEFT_SERVO_1_PIN = 5;
const byte LEFT_SERVO_2_PIN = 6;
const byte RIGHT_SERVO_1_PIN = 9;
const byte RIGHT_SERVO_2_PIN = 10;

const uint8_t OLED_ADDRESS = 0x3C;
const uint8_t MPU_ADDRESS = 0x68;

// ---------------- IR remote command values ----------------
// Actual values measured from this project's 21-button NEC remote.
// Open Serial Monitor at 9600 baud to confirm each command received.
const byte BUTTON_UP    = 0x18;
const byte BUTTON_DOWN  = 0x52;
const byte BUTTON_LEFT  = 0x08;
const byte BUTTON_RIGHT = 0x5A;
const byte BUTTON_OK    = 0x1C;
const byte BUTTON_0     = 0x19;
const byte BUTTON_1     = 0x45;
const byte BUTTON_2     = 0x46;
const byte BUTTON_3     = 0x47;

// Recorded but not currently assigned to a winch function.
const byte BUTTON_4     = 0x44;
const byte BUTTON_5     = 0x40;
const byte BUTTON_6     = 0x43;
const byte BUTTON_7     = 0x07;
const byte BUTTON_8     = 0x15;
const byte BUTTON_9     = 0x09;
const byte BUTTON_STAR  = 0x16;
const byte BUTTON_HASH  = 0x0D;

// ---------------- Continuous-servo settings ----------------
// Adjust each stop value if a servo slowly moves when it should be stopped.
const int LEFT_1_STOP = 90;
const int LEFT_2_STOP = 90;
const int RIGHT_1_STOP = 90;
const int RIGHT_2_STOP = 90;

const int LOW_SPEED = 15;
const int MEDIUM_SPEED = 30;
const int HIGH_SPEED = 60;

// Direction calibration for each physical servo.
// If one servo turns the wrong way, change only its sign from +1 to -1.
const int LEFT_1_IN_SIGN = +1;
const int LEFT_2_IN_SIGN = +1;
const int RIGHT_1_OUT_SIGN = +1;
const int RIGHT_2_OUT_SIGN = +1;

// ---------------- Angle-display settings ----------------
const unsigned long SENSOR_INTERVAL_MS = 200;
const float FILTER_AMOUNT = 0.15;  // 0 to 1; larger = faster but noisier

enum MotionMode { STOPPED, LEFT_IN, RIGHT_OUT, BOTH_GROUPS };

Servo leftServo1;
Servo leftServo2;
Servo rightServo1;
Servo rightServo2;
Adafruit_MPU6050 mpu;
SSD1306AsciiWire oled;

MotionMode activeMode = STOPPED;
int speedOffset = LOW_SPEED;

bool mpuReady = false;
bool firstAngleReading = true;
float filteredAngle = 0.0;
unsigned long lastSensorUpdate = 0;

void writeStoppedServos() {
  leftServo1.write(LEFT_1_STOP);
  leftServo2.write(LEFT_2_STOP);
  rightServo1.write(RIGHT_1_STOP);
  rightServo2.write(RIGHT_2_STOP);
}

void stopAll() {
  activeMode = STOPPED;
  writeStoppedServos();
  Serial.println(F("STOP"));
}

void applyMotion() {
  if (activeMode == STOPPED) {
    writeStoppedServos();
    return;
  }

  const int left1Command = constrain(
      LEFT_1_STOP + LEFT_1_IN_SIGN * speedOffset, 0, 180);
  const int left2Command = constrain(
      LEFT_2_STOP + LEFT_2_IN_SIGN * speedOffset, 0, 180);
  const int right1Command = constrain(
      RIGHT_1_STOP + RIGHT_1_OUT_SIGN * speedOffset, 0, 180);
  const int right2Command = constrain(
      RIGHT_2_STOP + RIGHT_2_OUT_SIGN * speedOffset, 0, 180);

  if (activeMode == LEFT_IN || activeMode == BOTH_GROUPS) {
    leftServo1.write(left1Command);
    leftServo2.write(left2Command);
  } else {
    leftServo1.write(LEFT_1_STOP);
    leftServo2.write(LEFT_2_STOP);
  }

  if (activeMode == RIGHT_OUT || activeMode == BOTH_GROUPS) {
    rightServo1.write(right1Command);
    rightServo2.write(right2Command);
  } else {
    rightServo1.write(RIGHT_1_STOP);
    rightServo2.write(RIGHT_2_STOP);
  }

  if (activeMode == LEFT_IN) Serial.print(F("LEFT IN, speed="));
  if (activeMode == RIGHT_OUT) Serial.print(F("RIGHT OUT, speed="));
  if (activeMode == BOTH_GROUPS) {
    Serial.print(F("LEFT IN + RIGHT OUT, speed="));
  }
  Serial.println(speedOffset);
}

void startMode(MotionMode newMode) {
  activeMode = newMode;
  applyMotion();
}

void setSpeed(int newSpeed) {
  speedOffset = newSpeed;
  applyMotion();  // Change speed immediately if a winch is moving.
}

void handleIR() {
  if (!IrReceiver.decode()) return;

  // Ignore held-key repeat frames. One press changes one stored setting.
  if (!(IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT)) {
    const byte command = IrReceiver.decodedIRData.command;

    Serial.print(F("IR command: 0x"));
    if (command < 0x10) Serial.print('0');
    Serial.println(command, HEX);

    switch (command) {
      case BUTTON_LEFT:
        startMode(LEFT_IN);
        break;

      case BUTTON_RIGHT:
        startMode(RIGHT_OUT);
        break;

      case BUTTON_0:
        startMode(BOTH_GROUPS);
        break;

      case BUTTON_1:
        setSpeed(LOW_SPEED);
        break;

      case BUTTON_2:
        setSpeed(MEDIUM_SPEED);
        break;

      case BUTTON_3:
        setSpeed(HIGH_SPEED);
        break;

      case BUTTON_OK:
        stopAll();
        break;

      default:
        // Unknown buttons are printed but cannot move the winches.
        break;
    }
  }

  IrReceiver.resume();
}

void updateAngleDisplay() {
  if (!mpuReady) return;

  const unsigned long now = millis();
  if (now - lastSensorUpdate < SENSOR_INTERVAL_MS) return;
  lastSensorUpdate = now;

  sensors_event_t acceleration;
  sensors_event_t gyro;
  sensors_event_t temperature;
  mpu.getEvent(&acceleration, &gyro, &temperature);

  const float rawAngle = atan2(acceleration.acceleration.y,
                               acceleration.acceleration.z) * 180.0 / PI;

  if (firstAngleReading) {
    filteredAngle = rawAngle;
    firstAngleReading = false;
  } else {
    filteredAngle += FILTER_AMOUNT * (rawAngle - filteredAngle);
  }

  // SSD1306Ascii uses very little UNO SRAM because it has no full framebuffer.
  oled.clear();
  oled.set1X();
  oled.println("TILT ANGLE");
  oled.set2X();
  oled.print(filteredAngle, 1);
  oled.println(" deg");
}

void setup() {
  Serial.begin(9600);

  // Stop outputs first for safety.
  leftServo1.attach(LEFT_SERVO_1_PIN);
  leftServo2.attach(LEFT_SERVO_2_PIN);
  rightServo1.attach(RIGHT_SERVO_1_PIN);
  rightServo2.attach(RIGHT_SERVO_2_PIN);
  stopAll();

  // Start the IR receiver.
  IrReceiver.begin(IR_PIN, ENABLE_LED_FEEDBACK);

  // MPU6050 and OLED share the same I2C bus (A4 SDA, A5 SCL on UNO).
  Wire.begin();
  Wire.setClock(100000);

  oled.begin(&Adafruit128x64, OLED_ADDRESS);
  oled.setFont(Adafruit5x7);
  oled.clear();
  oled.println("Starting...");

  mpuReady = mpu.begin(MPU_ADDRESS, &Wire);
  if (mpuReady) {
    mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
    oled.clear();
    oled.println("System ready");
    Serial.println(F("MPU6050 ready"));
  } else {
    // IR and winch control still work, but no angle is available.
    oled.clear();
    oled.println("MPU ERROR");
    Serial.println(F("MPU6050 not found at address 0x68"));
  }

  Serial.println(F("IR + four winches + angle display ready"));
  Serial.println(F("LEFT=left IN; RIGHT=right OUT; 0=both; 1/2/3 speed; OK stop"));
}

void loop() {
  handleIR();
  updateAngleDisplay();
}
