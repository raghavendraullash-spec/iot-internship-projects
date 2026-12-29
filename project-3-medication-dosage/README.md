# Project 3: Smart Medication Dosage Adjustment System

- **Internship Track:** IoT (Wokwi + ESP32 DevKitC v4 + Adafruit IO MQTT)
- **Username / Broker:** `ullashg` (`io.adafruit.com`, port `1883`)
- **Hardware / Pins:**
  - SSD1306 OLED (128x64, I2C `0x3C`): SDA = GPIO 21, SCL = GPIO 22
  - Red alert LED: GPIO 2 (with 220 Ω resistor)
  - Buzzer: GPIO 27 (PWM via `ledcAttach` / `ledcDetach`)

## Adafruit IO Feeds
- `dosage-cmd` — Slider input (`0–100 mg/hr`)
- `dosage-confirm` — Toggle confirmation gate (`0` = unconfirmed, `1` = confirmed)
- `dosage-actual` — Rate-limited active infusion rate (`mg/hr`)
- `dosage-status` — Alert status text (`NORMAL`, `WARNING`, `HOLD_CONFIRM`, `CRITICAL`, `HIGHLY_CRITICAL`)

## Safety & Alert Logic
- **Rate limiting:** Steps up by at most `+5.0 mg/hr` and steps down by up to `-15.0 mg/hr` every `2000 ms`.
- **Confirmation gate:** When `dosage-cmd > 80.0` and `dosage-confirm == 0`, `actualDosage` holds at `80.0 mg/hr` (`HOLD_CONFIRM`).
- **Status thresholds:**
  - `NORMAL`: `< 60.0 mg/hr` (LED off, buzzer off)
  - `WARNING`: `60.0–80.0 mg/hr` (LED off, buzzer off)
  - `CRITICAL`: `> 80.0` to `85.0 mg/hr` (LED pulse, buzzer off)
  - `HIGHLY_CRITICAL`: `> 85.0 mg/hr` (rapid LED blink + buzzer)

## Evidence Included
- `sketch.ino` (`AIO_KEY` scrubbed to `"YOUR_AIO_KEY"`)
- `diagram.json`
- `libraries.txt`
- `screenshots/wokwi-dashboard.png`
- `screenshots/serial-monitor.png`
- `screenshots/adafruit-dashboard.png`
