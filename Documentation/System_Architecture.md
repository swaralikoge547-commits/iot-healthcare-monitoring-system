
# System Architecture

## 1. Architecture Overview

The system follows a two-node embedded architecture.

- **Primary Node:** Arduino Mega 2560
- **Secondary Node:** ESP32 DevKit

The primary node handles sensor acquisition, processing, user interaction, and local display. The secondary node handles telemetry reception and optional wireless communication.

## 2. Functional Block Diagram

```text
          TEMPERATURE SENSORS
             LM35 × 2
                 |
                 |
          ANALOG PULSE SENSOR
                 |
                 v
        +----------------------+
        |   ARDUINO MEGA 2560  |
        |                      |
        | Sensor Acquisition   |
        | Data Processing      |
        | BPM Estimation       |
        | ECG Simulation       |
        | Switch Handling      |
        +----------------------+
          |        |        |
          |        |        |
          v        v        v
      Parallel   I2C LCD  Buzzer
        LCD       Display  + Switches
          |
          |
          v
      UART Serial2
       9600 baud
          |
          v
        +----------------------+
        |        ESP32         |
        |                      |
        | UART Reception       |
        | CSV Parsing          |
        | Wi-Fi Connectivity   |
        | HTTP Communication  |
        +----------------------+
                  |
                  v
          OPTIONAL CLOUD
          / ThingSpeak
```

## 3. Primary Node: Arduino Mega 2560

The Arduino Mega is responsible for:

- Reading the room-temperature LM35 sensor.
- Reading the body-temperature demonstration LM35 sensor.
- Sampling the analog pulse sensor.
- Estimating heart rate in BPM.
- Generating the simulated ECG waveform and fault sequence.
- Reading four switches.
- Controlling the buzzer.
- Updating both LCD displays.
- Sending telemetry data to the ESP32.

## 4. Secondary Node: ESP32

The ESP32 performs the following functions:

- Receives serial data from the Arduino Mega.
- Reads newline-terminated telemetry packets.
- Validates the packet prefix and expected fields.
- Extracts temperature, BPM, ECG value, and ECG status.
- Supports optional Wi-Fi connectivity.
- Can send HTTP requests to a configured ThingSpeak endpoint.
- Returns a serial acknowledgement to the Mega.

## 5. Communication Protocol

### Packet Structure

```text
DATA,roomTemp,bodyTemp,bpm,ecgValue,ecgStatus
```

### Example

```text
DATA,25.4,36.5,72,512,OK
```

### Communication Settings

| Parameter | Configuration |
|---|---|
| Protocol | UART |
| Baud rate | 9600 |
| Data bits | 8 |
| Parity | None |
| Stop bits | 1 |
| Mega interface | Serial2 |
| ESP32 interface | Serial2 |
| Packet terminator | Newline |
| Acknowledgement | UPLOAD_OK |

## 6. Data Processing

### Temperature

The code averages ten analog readings to reduce fluctuations.

```text
Average ADC = Sum of 10 ADC readings / 10

Voltage = Average ADC × (5.0 / 1023.0)

Temperature (°C) = Voltage × 100
```

This conversion follows the LM35 sensitivity of 10 mV per °C and the code's assumed 5 V ADC reference.

### Pulse Rate

The pulse sensor is sampled approximately every 10 milliseconds.

The code detects threshold crossings, calculates the inter-beat interval, converts it into BPM, and averages the last four valid readings.

```text
BPM = 60,000 / IBI
```

Here, IBI is the inter-beat interval in milliseconds.

### ECG Simulation

The default configuration generates a stored P–QRS–T-like waveform and transitions through normal, unstable, and fault demonstration states.

It does not measure a person's ECG.

## 7. Task Scheduling

The Mega uses `millis()`-based timing for periodic tasks.

| Task | Approximate interval |
|---|---:|
| Pulse sampling | 10 ms |
| ECG update | 35 ms |
| Temperature and potentiometer reading | 500 ms |
| LCD refresh | 300 ms |
| Background telemetry | 5 seconds |
| Switch and acknowledgement checks | Each main-loop pass |

## 8. Fault Handling

The supplied project demonstrates:

- Pulse signal timeout by resetting the displayed BPM.
- Simulated ECG instability and signal-loss states.
- Audible warning when the simulated ECG fault begins.
- ESP32 packet parsing and acknowledgement handling.

## 9. Operating Modes

| Switch | Function |
|---|---|
| SW1 | Temperature detail |
| SW2 | Pulse / BPM detail |
| SW3 | ECG waveform and fault demonstration |
| SW4 | Telemetry request to ESP32 |

All four switches use `INPUT_PULLUP`. An idle switch reads HIGH and a pressed switch reads LOW.

## 10. Cloud Communication

Cloud transmission is optional.

The supplied ESP32 code has Wi-Fi disabled by default. To enable cloud transmission, the Wi-Fi configuration and a valid ThingSpeak write API key must be supplied.

An `UPLOAD_OK` acknowledgement in offline mode indicates successful packet handling in the serial test path. It must not be described as confirmation of cloud storage.
