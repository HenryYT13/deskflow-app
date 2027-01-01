# DeskFlow v4.0.7 — Audio Playback Regression Fix & Production Version Sync

Release Date: 2027-01-01

## Highlights

### 1. Root-Cause Fix for Non-Functional Alarm & Morse Audio Controls
- **Eliminated MQTT Telemetry Queue Backlog (`deskflow-backend` + ESP32 firmware):**
  - Root cause verified via live production logs and Mosquitto diagnostics: `deskflow/telemetry` was being published at 1 Hz with `qos=1`, while ESP32 firmware processed only one MQTT packet per `loop()` and logged every telemetry packet over USB HWCDC Serial. This caused 100–240 telemetry packets to backlog (and Mosquitto to drop outbound messages), delaying audio commands by up to 111+ seconds or dropping them completely.
  - Changed ephemeral `deskflow/telemetry` and `deskflow/schedule` broadcasts to `qos=0` with adaptive throttling (`2s` idle / `1s` on `stats` view), raised paho-mqtt inflight window to `64`, skipped serial logging for telemetry packets on ESP32-S3 and ESP32 Classic, and drained up to 8 pending MQTT packets per `loop()` iteration.
  - End-to-end live verification (HTTP → Backend → Mosquitto → ESP32-S3 MAX98357A → MQTT ACK → HTTP response) now completes in **54–69 ms**.
- **End-to-End Hardware ACK Correlation & Real Playback States:**
  - Every audio command (`buzz`, `morse_play`, `morse_stop`, `melody_play`, `melody_stop`, `math_alarm_trigger`, `stop_alarm`) now carries a `cmd_id` echoed back by firmware on `deskflow/audio/ack`.
  - Backend awaits hardware confirmation when the station is online and returns structured `playback_state` (`connecting` / `playing` / `stopped` / `failed`), `audio_output_mode` (`speaker_i2s` / `buzzer`), `acked`, `ack_ok`, `ack_detail`, and `error` (`station_offline`, `audio_muted`, `buzzer_muted`, `ack_timeout`, `mqtt_publish_failed`, `audio_hw_fault`).
  - Added `POST /api/app/control/alarm/test` for on-demand Alarm + Anti-Oversleep testing.

### 2. ESP32-S3 MAX98357A & ESP32 Classic Audio Engine Fixes
- **Zero Clipped Attack on Short Tones / Morse Dots / Mini-Piano Notes:** `AudioManager::outputTaskLoop()` now stabilizes I2S clocks with silence during `AMP_WARMUP_MS` before enabling MAX98357A and synthesizing tones, preventing short notes and fast Morse dots from being swallowed while `amp=0`.
- **Zero-Underrun Speaker Buzz & Automatic Fault Recovery:** Routed `triggerBuzz()` through `AudioManager::startTone()` with a non-blocking stop timer (eliminating `underrun=1` on short buzz clips) and added automatic recovery from transient `AudioPowerState::Fault`.
- **Clean Source Arbitration & View Preservation:** `deskflowAudioTone()` preempts conflicting streaming cleanly when commanded, `melody_play`/`morse_play` reject muted speaker state explicitly (`audio_muted`), natural playback completion publishes immediate `status_update`, and `stop_alarm` restores the previous view instead of forcing `tkb`.
- **Preserved all GPIO mappings & partition layouts:** MAX98357A (`BCLK=21`, `LRCLK=40`, `DIN=41`, `AMP_EN=18`, `I2S port=0`), ST7789, TTP223, WS2812B, MicroSD, AirPlay, Spotify, Donate v4.0.6, Focus, and signed ECDSA P-256 OTA remain intact.

### 3. Cross-Platform Client Parity & Production Version Fix
- **Fixed `v2.4.0` Version Label on Production Custom Domain:** Verified both `https://deskflow.thetechdude.io.vn` and `https://deskflow-red.vercel.app` serve the same Vercel production bundle; replaced the hardcoded `v2.4.0` string in `App.tsx` / `V24Modals.tsx` / `package.json` / `sw.js` with a shared `APP_VERSION = "4.0.7"`.
- **Web Dashboard (`AlarmsPage`):** Replaced buzzer-only labels with hardware-aware speaker/buzzer wording, added live `Connecting` / `Playing` / `Stopped` / `Failed` playback state badge, surfaced real error banners on every control (including Mini-Piano click & keyboard A–K, MIDI upload, Saved Melodies, Morse, Test Alarm, and Stop), and polled `/api/app/control/audio/status`.
- **Android, iOS, macOS, Windows, Linux:** Synchronized `/api/app/control/audio/status` and `/api/app/control/alarm/test` support, inspected `playback_state`/`ack_ok`/`station_online`/`audio_muted` on every audio command so failed playback never silently reports success, and replaced outdated buzzer-only terminology with speaker/audio-aware labels.

## Checksums & Signed Firmware
All firmware binaries (`esp32s3-speaker-airplay`, `esp32s3-standard`, `esp32-classic`) include SHA-256 checksums (`SHA256SUMS.txt`) and ECDSA P-256 signed OTA manifests (`*.manifest.txt`).
