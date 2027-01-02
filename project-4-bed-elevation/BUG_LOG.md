## Project 4 — Intelligent Remote Bed Elevation Control (`project-4-bed-elevation/`)

| ID | Component / Feed | Symptom | Root Cause | Fix Applied | Status |
| --- | --- | --- | --- | --- | --- |
| P4-01 | `bed-angle-cmd` / `sketch.ino` | Slider commands (`40`, `77`) did not move the bed | Initial state was locked to `SLEEP`, ignoring manual slider input unless already in `MANUAL` | Allowed `bed-angle-cmd` to directly set `targetAngle` and activate manual override | Resolved |
| P4-02 | `MQTT` / `PubSubClient` | Repeated `[MQTT] Connected` reconnect loops | Broker keepalive/timeout defaults and unthrottled retries | Set `keepAlive(60)`, `socketTimeout(15)`, and a `3000 ms` retry backoff | Resolved |
| P4-03 | `bed-status` / ramp logic | Status stayed stuck on `HOLD_SAFE` after large slider jumps | Single-jump clamping flag stayed asserted on subsequent ticks | Cleared `HOLD_SAFE` once `|targetAngle - actualAngle| <= 2.0°` or alarm takes precedence | Resolved |
| P4-04 | GPIO 2 LED & GPIO 27 buzzer | No alarm blinking/buzzing at `90°` via slider | Alarm condition only checked `EMERGENCY` and `AUTO + CRITICAL` | Triggered alarm on `CRITICAL` condition or `actualAngle >= 89.5°` | Resolved |
| P4-05 | `bed-mode` & dashboard sync | `bed-mode` / `bed-condition` stayed frozen (`MANUAL` / `NORMAL`) and collided with UI | Extra mode layer plus reconnect seeding conflicted with dashboard inputs | Removed `bed-mode` (4-feed design) and stopped republishing input feeds on reconnect | Resolved |
| P4-06 | Adafruit IO (`ullashg`) | `THROTTLE WARNING` (43 s cooldown) during servo ramping | Publishing two feeds on fast `250 ms` ramp ticks exceeded rate limits | Enforced `2500 ms` min spacing, `>= 5.0°` angle delta, `5000 ms` heartbeat, no slider burst | Resolved |
| P4-07 | Dashboard widgets | Stale `Infusion Status(...)` labels and border clipping | Reused Project 3 block headers/sizing | Removed `Bed Mode` block; renamed remaining cards to `Bed Condition` and `Bed Status` | Pending screenshot |
