
# Project Overview

## 1. Project Title

**IoT-Based Healthcare Monitoring System**

## 2. Introduction

The IoT-Based Healthcare Monitoring System is an embedded systems prototype developed to demonstrate the integration of sensors, microcontrollers, display interfaces, user controls, and wireless communication.

The system uses an Arduino Mega 2560 to acquire and process selected sensor signals. The processed values are presented through two 16×2 LCD displays. An ESP32 acts as a secondary communication node that receives telemetry data through UART and supports optional wireless transmission.

The project demonstrates the practical application of embedded programming, analog sensor interfacing, serial communication, signal processing, and IoT concepts.

## 3. Problem Statement

Health-related parameters may be collected using separate devices, making it difficult to demonstrate multiple readings through one integrated embedded platform.

This project explores a compact prototype that brings selected sensor inputs together, processes them through a microcontroller, displays information locally, and provides a pathway for optional remote telemetry.

## 4. Objectives

- Interface analog temperature and pulse sensors with an Arduino Mega.
- Acquire and process sensor readings.
- Estimate pulse rate in beats per minute (BPM).
- Display monitoring information using two LCD interfaces.
- Provide user interaction through physical switches.
- Generate audible feedback using a buzzer.
- Demonstrate ECG-like waveform and fault-state handling through software simulation.
- Establish serial communication between Arduino Mega and ESP32.
- Demonstrate optional Wi-Fi-based telemetry transmission.

## 5. System Components

### Hardware

- Arduino Mega 2560
- ESP32 DevKit
- Two LM35 temperature sensors
- Analog pulse sensor module
- 16×2 parallel LCD
- 16×2 I2C LCD
- Four switches
- Buzzer
- Potentiometer
- Resistors for UART voltage division
- Connecting wires and power supply

### Software

- Arduino IDE
- Arduino C/C++ programming
- Arduino core libraries
- ESP32 Arduino core
- Optional ThingSpeak integration

## 6. Working Principle

1. The LM35 sensors provide analog temperature signals.
2. The pulse sensor provides an analog signal used for pulse detection and BPM estimation.
3. The Arduino Mega samples and processes the sensor inputs.
4. The parallel LCD continuously displays the monitoring summary.
5. The I2C LCD displays information related to the selected operating mode.
6. Switch inputs allow the user to select temperature, pulse, ECG demonstration, and telemetry functions.
7. The buzzer provides audible feedback.
8. The Mega sends a comma-separated telemetry packet to the ESP32.
9. The ESP32 parses the received packet and can optionally transmit the values to a configured cloud endpoint.

## 7. ECG Demonstration

The supplied configuration uses a software-generated ECG-like waveform. It demonstrates three states:

- ECG_OK: waveform demonstration phase.
- ECG_UNSTABLE: noisy signal simulation.
- ECG_FAULT: simulated signal-loss/fault state.

This is not a real ECG acquisition system. The supplied physical ECG module is disconnected in this configuration.

## 8. Expected Outcomes

- Successful analog sensor interfacing.
- Local display of temperature and pulse-related values.
- Demonstration of user-controlled operating modes.
- Audible feedback through the buzzer.
- Visualization of the simulated ECG waveform and fault sequence.
- Successful UART packet exchange between the Mega and ESP32.
- Optional cloud transmission after configuration.

## 9. Applications and Learning Outcomes

The prototype provides practical learning experience in:

- Microcontroller programming.
- Analog-to-digital conversion.
- Sensor interfacing.
- Pulse signal processing.
- LCD interfacing.
- Switch debouncing.
- UART serial communication.
- Wi-Fi and HTTP-based IoT communication.
- Modular embedded-system design.

## 10. Limitations

- The project is not a certified medical device.
- The ECG signal is simulated in the default setup.
- Sensor readings are not clinically validated.
- Temperature accuracy depends on calibration and sensor placement.
- Wi-Fi and cloud upload are disabled by default.
- The offline acknowledgement confirms serial handling, not cloud storage.

## 11. Future Enhancements

- Integrate and validate a real ECG acquisition front end.
- Use calibrated and medically appropriate sensors.
- Add secure cloud communication.
- Create a web-based monitoring dashboard.
- Store historical readings and display trends.
- Add timestamps and robust communication error handling.
- Perform safety, accuracy, and usability validation.

## 12. Conclusion

The project demonstrates an integrated embedded monitoring prototype combining sensor acquisition, signal processing, dual-display interaction, audible feedback, and UART-based telemetry.

The Arduino Mega performs the primary monitoring and control tasks, while the ESP32 provides a separate communication interface. The project serves as a practical demonstration of embedded systems and IoT integration.
