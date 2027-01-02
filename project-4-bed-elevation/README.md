# Project 4 — Intelligent Remote Bed Elevation Control

ESP32-based smart hospital bed elevation prototype simulated in **Wokwi** and integrated with **Adafruit IO** over MQTT. Supports smooth angle ramping (`0–90°`), condition-driven presets, manual slider overrides with jump clamping, an SSD1306 OLED readout, and emergency visual/audio alarms.

## Hardware & Pin Mapping (Wokwi)
| Component | ESP32 Pin | Notes |
| --- | --- | --- |
| Servo Motor (bed actuator) | GPIO 18 | 500–2400 µs PWM via `ESP32Servo`, `0–90°` |
| SSD1306 OLED (128×64, I2C `0x3C`) | GPIO 21 (SDA), GPIO 22 (SCL) | Displays status, condition, actual angle, target angle |
| Red Alert LED | GPIO 2 | Series 220 Ω resistor; flashes every 200 ms on alarm |
| Buzzer | GPIO 27 | 2200 Hz PWM via `ledcAttach`; pulses every 200 ms on alarm |

## Libraries (`libraries.txt`)
```text
PubSubClient
Adafruit GFX Library
Adafruit SSD1306
ESP32Servo
