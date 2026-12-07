# Floating Community Centre – Power & Control System
**University:** The University of Queensland (UQ)

**Course:** ENGG1100 – Introduction to Engineering

**Year:** 2026

**Project Type:** Team-based Engineering Prototype

**My Role:** Power & Control Subsystem

## Project Overview

This project involved the design and development of a small-scale floating community centre prototype intended to improve resilience against flooding and water disturbances.

The overall system consisted of three interconnected subsystems: Structure, Drive, and Power & Control.

I was responsible for the Power & Control subsystem, integrating an Arduino-based embedded controller, infrared remote control, servo-driven winches and DC power distribution. The system enabled the operator to independently control four servo motors and adjust tether tension to assist with the repositioning and stability of the floating structure.

## Project Objectives

- Develop a functional embedded control system for the floating prototype.
- Enable independent control of four continuous-rotation servo winches.
- Implement wireless manual control through an infrared remote.
- Design a power distribution architecture using a 12 V DC supply and regulated 6 V servo power.
- Integrate the electronic control system with the mechanical drive and structural subsystems.
- Evaluate design feasibility, power consumption, reliability, implementation complexity and cost.
- Identify practical engineering limitations through prototype testing and troubleshooting.

## Hardware Components

| Component | Quantity | Function |
|---|---:|---|
| Arduino UNO R3 | 1 | Main embedded controller |
| Continuous-rotation servo motors | 4 | Winch actuation |
| IR remote control | 1 | Wireless operator input |
| IR receiver | 1 | Infrared command reception |
| 12 V DC power supply | 1 | Main power source |
| 6 V / 5 A UBEC | 1 | DC voltage conversion for servo motors |
| Three-way power connector | 1 | Main power distribution |
| Five-way lever connectors | 2 | Positive and ground distribution |
| Winch spools and tether lines | 4 sets | Mechanical force transmission |
| Connecting wires | As required | Electrical connections |

## System Architecture

The 12 V DC input is distributed into two power branches:

- The first branch supplies the Arduino UNO through its VIN input.
- The second branch supplies the UBEC, which converts 12 V DC to 6 V DC for the four servo motors.

The Arduino processes commands received from the IR receiver and generates individual control signals for each servo motor.

## Software Implementation

The embedded control software was developed in C/C++ using the Arduino IDE.

The main software functions include:

- Infrared signal reception and command decoding.
- Independent control of four continuous-rotation servo motors.
- Direction control for winding and releasing tether lines.
- Low-speed servo operation.
- Mapping remote-control commands to individual servo actions.
- A central stop command to stop all four servo motors.

The final implementation uses operator-supervised manual control rather than automatic closed-loop position control.

### Pin Configuration

| Component | Arduino Pin |
|---|---|
| IR Receiver | D2 |
| Servo Motor 1 | D5 |
| Servo Motor 2 | D6 |
| Servo Motor 3 | D9 |
| Servo Motor 4 | D10 |

## Engineering Design Process

Several control approaches were investigated during the conceptual design stage, including manual control, sensor-assisted control and fully automatic control.

An MPU6050 inertial measurement unit and an OLED display were initially considered for monitoring the roll and pitch of the floating structure.

The design was subsequently simplified to manual infrared control for the final prototype.

## My Contributions

- Designed the electrical power distribution architecture.
- Evaluated electronic components and control strategies.
- Developed Arduino-based servo control software.
- Integrated the infrared receiver and servo motors.
- Performed electrical wiring and hardware assembly.
- Conducted component testing and troubleshooting.
- Contributed to power budgeting and engineering design evaluation.
- Collaborated with the Structure and Drive subsystem teams to integrate the complete prototype.

## Testing and Troubleshooting

During prototype development, different tether materials were investigated, including nylon line, steel wire and fishing line.

Practical challenges included:

- Tether breakage under mechanical loading.
- Unwanted rotation caused by tether attachment arrangements.
- Excessive stiffness of steel wire during winding.
- Electrical power requirements under servo loading.
- Integration between electronic control and mechanical actuation.

Fishing line was selected for the final installation, although further testing was required to validate its performance.

## Technical Skills Demonstrated

- Embedded C/C++ programming
- Arduino microcontroller programming
- DC power distribution
- DC-DC voltage conversion
- Servo motor control
- Infrared communication
- Hardware and software integration
- Electrical circuit prototyping
- Engineering concept evaluation
- System integration and troubleshooting
- Multidisciplinary engineering teamwork

## Future Improvements

- Implement real-time current monitoring and overload protection.
- Introduce tether tension feedback.
- Investigate automatic position and attitude control.
- Improve mechanical winch reliability.
- Conduct further load and repeatability testing.
