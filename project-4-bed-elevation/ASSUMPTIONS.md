## Project 4 — Intelligent Remote Bed Elevation Control
* **Simplified 4-Feed Contract:** `bed-mode` was intentionally dropped in favor of direct control via `bed-condition` (`NORMAL`, `RESPIRATORY`, `CRITICAL`) and `bed-angle-cmd` (`0–90°` slider) to keep the UI uncluttered and avoid state-desync bugs.
* **Safety Elevation Rule:** Any elevation reaching `>= 89.5°` (whether from `CRITICAL` condition or manual slider) is treated as an emergency/high-risk position (`EMERGENCY_90`) with flashing LED and buzzer feedback.
* **Actuator & Limits:** Wokwi servo simulates linear bed elevation between `0°` and `90°`; `MAX_STEP_DEG = 3.0°` per `250 ms` and `MAX_SINGLE_JUMP = 45.0°` represent mechanical ramp and anti-shock constraints.
* **Cloud Rate Limits:** Telemetry gating (`2500 ms` minimum spacing, `5.0°` threshold, `5000 ms` heartbeat) assumes an Adafruit IO free-tier account (30 data points/min).
* **Credentials Hygiene:** Repository commits keep `AIO_KEY` scrubbed as `"YOUR_AIO_KEY"`.
