# iot-healthcare-monitoring-system
IoT-based healthcare monitoring prototype using Arduino Mega 2560 and ESP32 with sensor interfacing, dual LCD displays, pulse-rate estimation and optional wireless telemetry.



# IoT-Based Healthcare Monitoring System

An Arduino Mega 2560 and ESP32-based healthcare monitoring prototype integrating temperature sensing, pulse-rate estimation, dual LCD displays, audible alerts, ECG fault simulation, and wireless telemetry.

## Overview

The IoT-Based Healthcare Monitoring System is an embedded systems project designed to demonstrate the collection, processing, local display, and communication of selected health-related signals.

The system uses an **Arduino Mega 2560** as its primary sensing and control unit and an **ESP32** as a secondary communication unit. Sensor readings are processed by the Mega and displayed through two LCDs. The ESP32 receives telemetry packets over UART and can optionally forward the data to a cloud service.

> **Disclaimer:** This project is an educational prototype. It is not a certified medical device and must not be used for diagnosis, treatment, or medical decision-making. The ECG waveform in the supplied configuration is software-generated, not measured from a person.

## Key Features

- Room and body-temperature demonstration using two LM35 sensors.
- Pulse signal sampling and heart-rate estimation in BPM.
- Dual 16×2 LCD interface:
  - Parallel LCD for the continuous monitoring dashboard.
  - I2C LCD for selected modes and system status.
- Four physical switches for mode selection and telemetry requests.
- Buzzer-based audible feedback and fault alerts.
- Software-generated ECG-like waveform and fault-state demonstration.
- UART-based communication between Arduino Mega and ESP32.
- Optional Wi-Fi and ThingSpeak HTTP telemetry integration.
- Offline serial communication testing without Wi-Fi.

## System Architecture

The project is divided into two functional nodes:

### 1. Arduino Mega 2560 — Primary Monitoring Node

- Reads analog temperature and pulse sensors.
- Processes sensor readings.
- Calculates estimated pulse rate.
- Generates the ECG demonstration signal and fault states.
- Handles switches and buzzer feedback.
- Updates both LCD displays.
- Sends telemetry packets to the ESP32 through UART Serial2.

### 2. ESP32 — Secondary Communication Node

- Receives telemetry packets from the Arduino Mega.
- Parses the comma-separated data.
- Supports optional Wi-Fi connectivity.
- Can send data to a configured ThingSpeak endpoint.
- Returns an acknowledgement to the Mega.

### Data Flow

Sensors → Arduino Mega → LCD Displays / Buzzer → UART → ESP32 → Optional Wi-Fi / Cloud Endpoint

## Hardware Components

| Component | Purpose |
|---|---|
| Arduino Mega 2560 | Main sensing and control unit |
| ESP32 DevKit | Secondary wireless communication unit |
| LM35 × 2 | Room and body-temperature demonstration |
| Analog pulse sensor | Pulse signal acquisition |
| 16×2 parallel LCD | Continuous monitoring dashboard |
| 16×2 I2C LCD | Mode and diagnostic display |
| Four switches | User input and mode selection |
| Buzzer | Audible feedback |
| Potentiometer | Analog adjustment/diagnostic input |
| Resistors | UART voltage divider |

## Software and Libraries

**Arduino Mega**
- `Wire.h`
- `LiquidCrystal.h`
- `LiquidCrystal_I2C.h`

**ESP32**
- `WiFi.h`
- `HTTPClient.h`

The ESP32 libraries are provided by the ESP32 Arduino core. The I2C LCD library may need to be installed separately through the Arduino IDE Library Manager.

## Communication Protocol

The Mega sends a comma-separated telemetry packet:

```text
DATA,roomTemp,bodyTemp,bpm,ecgValue,ecgStatus
```

Example:

```text
DATA,25.4,36.5,72,512,OK
```

The values are illustrative and do not represent a medical reading.

- UART baud rate: 9600
- Data format: 8-N-1
- Mega interface: Serial2
- ESP32 interface: Serial2
- Acknowledgement: `UPLOAD_OK`

## Repository Structure

```text
iot-healthcare-monitoring-system/
├── Arduino_Mega/
│   └── healthcare_monitor.ino
├── ESP32/
│   └── esp32_receiver.ino
├── Documentation/
│   ├── Project_Overview.md
│   ├── System_Architecture.md
│   ├── Pin_Connections.md
│   └── Setup_Guide.pdf
├── Presentation/
│   └── IoT_Healthcare_Presentation.pptx
├── Images/
│   ├── system_architecture.png
│   ├── circuit_diagram.png
│   └── project_setup.jpg
├── README.md
└── .gitignore
```

## Getting Started

1. Read the setup guide in `Documentation/Setup_Guide.pdf`.
2. Install the Arduino IDE and required libraries.
3. Open `Arduino_Mega/healthcare_monitor.ino`.
4. Select the Arduino Mega 2560 board and correct port.
5. Upload the Mega sketch.
6. Open `ESP32/esp32_receiver.ino`.
7. Select the correct ESP32 board and port.
8. Upload the ESP32 sketch.
9. Follow the pin connection table and verify the UART voltage divider before connecting the boards.
10. Test local sensing and displays first, then test UART communication.
11. Configure Wi-Fi and cloud settings only after the offline serial test works.

See the detailed instructions in the [Setup Guide](Documentation/Setup_Guide.pdf).

## Current Implementation Notes

- The ECG waveform and fault sequence are simulated in the supplied default configuration.
- The physical ECG module is disconnected in the simulation setup.
- Wi-Fi is disabled by default using `ENABLE_WIFI = false`.
- `UPLOAD_OK` in offline mode confirms serial packet handling; it does not prove that data was stored in a cloud service.
- Actual sensor accuracy depends on wiring, calibration, sensor placement, and operating conditions.

## Future Scope

- Integrate a suitable ECG acquisition module and validate signal quality.
- Use calibrated sensors suitable for the intended measurement.
- Add secure cloud communication using HTTPS or MQTT.
- Develop a dashboard for historical readings and trends.
- Add timestamps, packet validation, and retry mechanisms.
- Improve device security and user-data privacy.
- Conduct appropriate validation before considering any clinical application.

## Contributors

This project is developed as an educational engineering project.

Add the names and GitHub profiles of all actual contributors here.

## License

No license has been selected yet. Until a license is added, the repository remains subject to the default copyright rules. Add a license only after the project contributors agree on its terms.
