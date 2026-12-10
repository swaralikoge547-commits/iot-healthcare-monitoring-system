
# Pin Connections and Wiring Reference

## 1. Arduino Mega 2560 Pin Allocation

| Component | Component Pin | Mega Pin | Function |
|---|---|---|---|
| Parallel LCD | RS | D2 | Register select |
| Parallel LCD | E | D3 | Enable |
| Parallel LCD | D4 | D4 | Data |
| Parallel LCD | D5 | D5 | Data |
| Parallel LCD | D6 | D6 | Data |
| Parallel LCD | D7 | D7 | Data |
| Buzzer | Positive | D8 | Audible feedback |
| Switch 1 | Signal | D9 | Temperature mode |
| Switch 2 | Signal | D10 | Pulse mode |
| Switch 3 | Signal | D11 | ECG demonstration |
| Switch 4 | Signal | D12 | Telemetry request |
| Room LM35 | OUT | A0 | Room temperature |
| Potentiometer | Wiper | A1 | Analog input |
| Body LM35 | OUT | A2 | Body-temperature demonstration |
| Pulse sensor | Signal | A3 | Pulse input |
| I2C LCD | SDA | D20 | I2C data |
| I2C LCD | SCL | D21 | I2C clock |
| ECG simulation | Software | A4 unused | Simulated signal |
| Optional ECG lead-off | LO+ | D22 | Optional input |
| Optional ECG lead-off | LO- | D23 | Optional input |
| ESP32 | RX GPIO16 | D16 / TX2 | UART transmit via divider |
| ESP32 | TX GPIO17 | D17 / RX2 | UART receive |
| ESP32 | GND | GND | Common ground |

## 2. Parallel LCD Connections

The parallel LCD operates in 4-bit mode.

| LCD Pin | Connection |
|---|---|
| RS | Mega D2 |
| E | Mega D3 |
| D4 | Mega D4 |
| D5 | Mega D5 |
| D6 | Mega D6 |
| D7 | Mega D7 |
| VSS | GND |
| VDD | 5V |
| RW | GND |
| V0 | Wiper of 10kΩ contrast potentiometer |
| LED+ / A | 5V, with suitable current limiting |
| LED- / K | GND |

LCD data pins D0–D3 are not used in this configuration.

## 3. I2C LCD Connections

| I2C LCD Pin | Arduino Mega |
|---|---|
| SDA | D20 |
| SCL | D21 |
| VCC | 5V |
| GND | GND |

The supplied code uses address `0x27`. Some I2C backpacks use `0x3F`; verify the actual module address if the display does not show text.

## 4. Sensors and Controls

| Component | Connection |
|---|---|
| Room LM35 output | A0 |
| Potentiometer wiper | A1 |
| Body LM35 output | A2 |
| Pulse sensor signal | A3 |
| Buzzer positive | D8 |
| Buzzer negative | GND |
| SW1 | D9 and GND |
| SW2 | D10 and GND |
| SW3 | D11 and GND |
| SW4 | D12 and GND |

The switches use the internal pull-up configuration (`INPUT_PULLUP`).

## 5. Mega-to-ESP32 UART Wiring

| Arduino Mega | ESP32 DevKit |
|---|---|
| D16 / TX2 | GPIO16 / RX2 through voltage divider |
| D17 / RX2 | GPIO17 / TX2 directly |
| GND | GND |

### Voltage Divider

The Mega uses 5 V logic, whereas ESP32 GPIO is designed for 3.3 V logic.

Use the divider described in the project guide:

```text
Mega D16 (TX2)
      |
    [1kΩ]
      |
      +---------- ESP32 GPIO16 (RX2)
      |
    [2kΩ]
      |
     GND
```

The expected divider output is approximately 3.33 V from a 5 V input.

**Do not connect Mega D16 directly to ESP32 GPIO16.**

The two boards must share a common ground.

The ESP32 TX signal from GPIO17 connects directly to Mega D17 in the supplied design.

## 6. Communication Settings

| Setting | Value |
|---|---|
| Baud rate | 9600 |
| Serial format | 8-N-1 |
| Mega UART | Serial2 |
| ESP32 UART | Serial2 |
| ESP32 RX | GPIO16 |
| ESP32 TX | GPIO17 |

## 7. Power and Safety Checklist

- Disconnect USB and external power before changing wiring.
- Verify the voltage divider before connecting the Mega TX line to the ESP32 RX pin.
- Confirm the common ground connection.
- Verify the exact board pin labels.
- Check sensor supply voltage and polarity.
- Avoid short circuits between 5V and GND.
- Do not connect or claim a real ECG measurement in the supplied simulation configuration.
- Power the boards only after checking the wiring.

## 8. Important Note

This document describes the pin allocation in the updated dual-display design. Use the updated allocation and complete sketches rather than older simplified wiring tables appearing earlier in the guide.
