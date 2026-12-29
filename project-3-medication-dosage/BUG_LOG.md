# Bug Log — Project 3 (Smart Medication Dosage Adjustment System)

| ID | Issue Observed | Root Cause | Fix Applied | Verification |
|---|---|---|---|---|
| P3-01 | `CONF:YES` shown at `50 mg/hr` and status labels looked swapped | Retained MQTT value on `dosage-confirm` and mismatched dashboard feed bindings | Reset feeds to `0`, verified feed bindings, added `[RX]` Serial logs | Serial Monitor matched dashboard toggles |
| P3-02 | LED and buzzer did not trigger above `80 mg/hr` | Alarm timing/gating did not match `CRIT_THRESHOLD` / `HIGH_CRIT_THRESH` | Implemented `ledcAttach`/`ledcDetach` buzzer control and `150 ms` blink above `85.0` | GPIO 2 LED and GPIO 27 buzzer active |
| P3-03 | Dosage stayed at `80.0` (`HOLD_CONFIRM`) when slider was `100` | Intended confirmation gate holding at `80.0` until `dosage-confirm = 1` | Confirmed gate behavior; toggled `dosage-confirm = 1` to ramp past `80.0` | `[STATE]` progressed past `80.0` |
| P3-04 | OLED showed cumulative `mg` layout instead of `mg/hr` | Temporary cumulative-gauge edits altered `drawOled()` | Restored `INFUSION`, `Target`, large `actualDosage` + `mg/hr`, and `CRIT>80 CONF` lines | OLED matches baseline layout |
