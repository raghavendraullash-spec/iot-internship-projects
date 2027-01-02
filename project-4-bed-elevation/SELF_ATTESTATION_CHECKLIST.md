	## Self-Attestation Checklist — Project 4 (`project-4-bed-elevation/`)

- [ ] **Architecture & Feeds:** Uses the 4-feed `ullashg` layout (`bed-angle-cmd`, `bed-condition`, `bed-angle-actual`, `bed-status`) with `bed-mode` removed.
- [ ] **Credentials Scrubbed:** `AIO_KEY` in `sketch.ino` is set to `"YOUR_AIO_KEY"` (no live Adafruit IO key or Wi-Fi secrets in Git).
- [ ] **Wiring & Libraries:** `diagram.json` and `libraries.txt` match ESP32 pins (`SERVO=18`, `SDA=21`, `SCL=22`, `LED=2`, `BUZZER=27`) and required libraries (`PubSubClient`, `Adafruit GFX Library`, `Adafruit SSD1306`, `ESP32Servo`).
- [ ] **Safety & Alarms:** Smooth `3.0°/250 ms` ramping, `45.0°` single-jump guard, and `200 ms` LED/buzzer alarm at `CRITICAL` or `>= 89.5°` are verified.
- [ ] **Rate-Limit Hygiene:** Telemetry respects `2500 ms` spacing and `5000 ms` heartbeat with zero `THROTTLE WARNING` messages during test runs.
- [ ] **Artifacts & Docs:** Fresh `wokwi-dashboard.png`, `serial-monitor.png`, and `adafruit-dashboard.png` are saved under `project-4-bed-elevation/screenshots/`, and root `README.md`, `BUG_LOG.md`, and `ASSUMPTIONS.md` are in sync.
