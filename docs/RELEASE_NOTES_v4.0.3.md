# DeskFlow v4.0.3 Release Notes

**Release Date:** 2026-12-31  
**Type:** Bug-Fix Release (End-to-End Audio Playback, MAX98357A I2S Engine, MQTT Audio ACKs & Station Online Status)

---

## Highlights & Fixes

### 1. Fixed Non-Functional ESP32-S3 Melody, MIDI, Mini-Piano, Morse & Alarm Audio Playback
- **FreeRTOS Recursive Mutex Fix (`audio_manager.cpp`):** Fixed `lockState()` / `unlockState()` to call `xSemaphoreTakeRecursive()` / `xSemaphoreGiveRecursive()` matching `xSemaphoreCreateRecursiveMutex()`, eliminating mutex re-entry deadlocks during tone/clip transitions.
- **Dedicated High-Priority Output Task for `SystemTone` (`audio_manager.cpp`):** Extended the Core-1 priority-4 `df_audio_tx` FreeRTOS task to continuously synthesize and stream `SystemTone` (built-in melodies, uploaded MIDI files, Mini-Piano notes, Morse Studio, Math Alarm tune, Test Buzz, and Focus/Timer notifications) directly to I2S DMA. Previously, `SystemTone` only drained 128 samples (~5.8 ms) per Arduino `loop()` iteration, causing >90% DMA starvation during TFT redraws and Wi-Fi/MQTT activity.
- **Isolated Safe Volume Ceilings (`audio_manager.h/.cpp`, `s3_hardware_config.h`):** Separated `SystemTone` safe volume defaults (`DESKFLOW_TONE_DEFAULT_VOLUME_PCT=55`, capped at `DESKFLOW_TONE_MAX_VOLUME_PCT=60`, `TONE_PEAK_GAIN=0.62`) from AirPlay's low-volume USB power cap (`12%`–`25%`). Disconnecting or preempting AirPlay automatically restores `SystemTone` volume and default `22,050 Hz` mono I2S format so AirPlay never silently mutes melodies or alarms.
- **Clean Audio Source Arbitration & Emergency Stop (`deskflow_s3.ino`, `alarm_tune.cpp`):**
  - Explicit user-triggered `melody_play`, `morse_play`, `buzz`, and `math_alarm_trigger` commands cleanly preempt MicroSD and active AirPlay sessions without simultaneous I2S ownership conflicts.
  - `stop_alarm` with `emergency: true` / `stop_all_audio: true` immediately silences alarms, melodies, Morse, speaker clips, MicroSD playback, and AirPlay via `audioManager.stopAllAudio()`.
  - Guarded legacy `digitalWrite(BUZZER_PIN, HIGH)` calls in `alarm_tune.cpp` behind `#if !DESKFLOW_ENABLE_EXTERNAL_SPEAKER`.
  - Added local `deskflow/timer` countdown completion chimes and `deskflow/focus/status` phase-transition chimes routed through MAX98357A.

### 2. MQTT Buffer Capacity & Bidirectional Audio Acknowledgements
- Increased `PubSubClient` MQTT buffer size from `8,192` to `16,384` bytes on both ESP32-S3 (`deskflow_s3.ino`) and ESP32 Classic (`khkt.ino`), preventing silent drops of large MIDI payloads (up to 512 notes).
- Added structured `deskflow/audio/ack` (and `deskflow/status_update` `action: "audio_ack"`) acknowledgements from firmware on `melody_play`, `melody_stop`, `morse_play`, `morse_stop`, `buzz`, `math_alarm_trigger`, and `stop_alarm`, explicitly reporting `buzzer_muted` when hardware sound is disabled.
- Backend (`deskflow-backend`) now serializes `deskflow/alarm` payloads with compact JSON (`separators=(",", ":")`), subscribes to `deskflow/audio/ack`, and exposes `GET /api/app/control/audio/status`.

### 3. Accurate Device Online / Standby Status & Cross-Platform Audio Parity
- Fixed `/api/app/control/status` (`station_control.py`) to compute real `station.online` / `station.connected` / `esp_connected` from ESP32 heartbeat freshness (`last_seen <= 45s`), resolving the issue where the Web Dashboard always showed `"Standby"` even when the station was online over MQTTS.
- Updated Web Dashboard (`deskflow-frontend`) Alarm & Morse page with live Online/Standby + MAX98357A/Buzzer indicator, hardware mute warning with 1-click Unmute, hardware Audio ACK status, and chunked base64 MIDI upload.
- Added Test Buzz and Melody Presets play/stop support to iOS (`DeskFlowIOSCore` + `DeskFlowIOSApp`) and updated Android `StationStatusDto` with real online/audio telemetry fields.

### 4. Signed ECDSA P-256 OTA Continuity
- Preserves the ECDSA P-256 OTA trust store (`kDeskFlowOtaRootKeyIdV1`), increments `kDeskFlowOtaBaselineSecurityVersion` to `3`, and ships `.manifest` signatures for all three firmware binaries alongside `SHA256SUMS.txt`.
- Existing `v4.0.1` and `v4.0.2` releases remain preserved.

---

## Verification Summary
- **Firmware Host & Contract Tests:** `test_s3_audio_playback.sh` (new), `test_s3_speaker.sh`, `test_s3_airplay.sh`, `test_secure_ota.sh`, `test_partition_compatibility.py`, `test_ota_disabled.js`, `test_mqtt_tls_migration.js`, `test_network_recovery.js`, `test_wifi_portal.js` — all passed.
- **Backend E2E Tests (`deskflow-backend`):** `tests/test_audio_playback_e2e.py` (original Format-1 SMF inspect/parse, public-domain preset, Mini-Piano, Saved Melody Library, Morse, Test Buzz, Emergency Stop, MQTT ACKs, Online/Standby accuracy) + full regression suite — passed.
- **Web Frontend (`deskflow-frontend`):** `audioPlaybackRegression.test.mjs` + existing regression tests + `tsc && vite build` — passed.
- **Physical Hardware:** Firmware was NOT flashed automatically; physical MAX98357A audible verification on the connected ESP32-S3 awaits explicit user approval to flash or OTA update to `v4.0.3`.
