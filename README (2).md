# Airplane Cabin Temperature & Humidity Control System

An Internet of Things class project that simulates an airplane cabin monitoring system. Two ESP32 boards with three sensors between them share their readings over a CAN bus, and an agreement algorithm picks the most reliable temperature and humidity values.

This repository holds my board's code (Board A). The project was built with a partner, Gwendolyn Chapman, who built Board B.

## About the project

A single sensor can give a wrong reading. Airplanes solve this with backup sensors and cross-checks. This project copies that idea on a small scale: three sensors measure the same air, the boards exchange readings over a CAN bus (the same kind of network used inside cars and aircraft), and the system trusts the two readings that agree with each other instead of any one sensor on its own.

Course: CSC 333 Internet of Things Programming, Oral Roberts University, Spring 2026.

## How it works

**Board A (my board)**

- ESP32 with a DHT11 temperature and humidity sensor and an SH1106 OLED display
- Reads its DHT11 sensor (GPIO 15)
- Sends its readings to Board B over CAN (message ID 0x100)
- Receives Board B's readings (message ID 0x200)
- Runs the agreement algorithm and shows the final temperature and humidity on the OLED display

**Board B (my partner's board)**

- ESP32 with a DHT22 sensor and a BME680 sensor
- Sends both of its sensors' readings to Board A over CAN

**The CAN bus**

- The ESP32's built-in TWAI (CAN) driver, running at 500 kbps
- Readings are sent as whole numbers multiplied by 10, so one decimal place survives the trip (for example, 23.5 degrees is sent as 235)

**The agreement algorithm**

1. Compare the three temperature readings and find the two that are closest to each other
2. Average those two and ignore the third
3. Do the same for humidity

If one sensor is off, its reading is the odd one out and gets ignored, so the final values stay accurate.

## Tech used

- ESP32 microcontrollers
- C++ with the Arduino framework, written in Arduino IDE
- CAN bus communication (ESP32 TWAI driver)
- DHT11, DHT22, and BME680 environmental sensors
- SH1106 OLED display over I2C
- Libraries: Adafruit GFX, Adafruit SH110X, DHT sensor library

## How to run it

1. Wire Board A: DHT11 on GPIO 15, CAN transceiver on GPIO 5 (TX) and GPIO 4 (RX), OLED on the I2C pins (SDA 21, SCL 22)
2. Connect both boards to the same CAN bus through their transceivers
3. Open the sketch in Arduino IDE, select your ESP32 board, and upload
4. Open the Serial Monitor at 115200 baud to see all three sensor readings and the final agreed values

## Files

- The `.ino` sketch: all of Board A's code, including CAN setup, sensor reading, the agreement algorithm, and the display code
