# ESP8266 Soil Moisture Monitoring System

## 1. Project Overview

This project implements an IoT-based soil moisture monitoring system using an ESP8266 microcontroller, a CS615 soil moisture sensor and an ESP32 M5Stack Core2.

The system measures soil water content, processes the sensor signal and wirelessly transmits the calculated moisture percentage to a monitoring device.

## 2. System Architecture

The system consists of two main devices:

**ESP8266 – Transmitter**
- Reads the output signal from the CS615 sensor.
- Measures the signal period.
- Calculates the soil water content percentage.
- Measures battery voltage.
- Sends the calculated values using ESP-NOW.

**ESP32 / M5Stack Core2 – Receiver**
- Receives wireless measurements.
- Processes received data.
- Displays soil moisture and battery voltage.

## 3. Hardware Components

- ESP8266 development board.
- ESP32 M5Stack Core2.
- CS615 soil moisture sensor.
- Battery and voltage measurement circuit.
- Connecting wires and power supply.

## 4. Software and Technologies

- Programming language: C/C++.
- Arduino IDE.
- ESP8266 and ESP32 platforms.
- ESP-NOW wireless communication.
- M5Stack Core2 display library.

## 5. Communication

The ESP8266 calculates the moisture percentage before transmission.

The receiver obtains the calculated water content and battery voltage through ESP-NOW.

## 6. Project Structure

- `ESP8266_Transmitter/`: transmitter firmware.
- `ESP32_Receiver/`: receiver firmware.
- `Documentation/`: circuit diagrams and project photographs.

## 7. How to Run

1. Install Arduino IDE.
2. Install the ESP8266 and ESP32 board packages.
3. Install the required libraries.
4. Open the transmitter firmware and configure the board.
5. Upload the transmitter firmware to ESP8266.
6. Open the receiver firmware and upload it to M5Stack Core2.
7. Power both devices and monitor the received measurements.

## 8. Future Improvements

- Add an IoT dashboard for remote monitoring.
- Store measurements in a database.
- Add historical moisture graphs.
- Improve power consumption.
- Add battery monitoring and low-battery alerts.

## 9. Author

[HEMDANA SOFIENE]

Master's Student – Embedded Systems / IoT

Faculty of Sciences of Bizerte, Tunisia.