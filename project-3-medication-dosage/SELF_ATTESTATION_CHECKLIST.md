# Assumptions Document — Project 3

1. **Simulation Platform:** All runs are executed in Wokwi using ESP32 DevKitC v4 and `Wokwi-GUEST` Wi-Fi.
2. **Credential Scrubbing:** `AIO_KEY` in `sketch.ino` is replaced with `"YOUR_AIO_KEY"` prior to GitHub upload; real keys are never committed.
3. **Feed Slot Management:** Free-tier Adafruit IO limits required archiving Project 2 (`iot-project-2-dual-role`) to GitHub and clearing its feeds before running Project 3.
4. **Rate-Limit Cadence:** Infusion updates every `2000 ms` with `+5.0 mg/hr` max step-up and `-15.0 mg/hr` max step-down.
5. **Confirmation Policy:** Doctor confirmation (`dosage-confirm = 1`) is required before `actualDosage` can exceed `80.0 mg/hr`.
6. **Submission Alignment:** This folder documents Project 3 artifacts; single-repo consolidation, final report updates, and public link checks are completed before one-time submission.
