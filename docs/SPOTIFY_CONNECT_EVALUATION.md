# DeskFlow v4.0.1 — Spotify Connect Technical Evaluation

## Summary

DeskFlow does **not** claim native Spotify Connect hardware playback on ESP32-S3, because Spotify's official embedded Spotify Connect SDK (`eSDK`) is closed-source and restricted to commercial Spotify hardware partners, while open-source reverse-engineered implementations (`librespot` / `cspot`) bypass Spotify authentication/DRM protocols and are intentionally excluded from DeskFlow.

Instead, DeskFlow v4.0.1 implements two **legitimate, fully supported** Spotify playback paths and clearly distinguishes them in firmware, backend, and client UIs:

| Capability | Protocol / API | Audio Output | Status in v4.0.1 |
|---|---|---|---|
| **Spotify Web API Remote Control & Display Sync** | Official Spotify Web API (`spotipy`) + Hardened MQTTS (`mqtt.thetechdude.io.vn:8883`) | Active Spotify Connect device (iPhone, Mac, PC, etc.) | **Implemented & verified live** (play/pause, next, previous, seek, volume, active device selection/transfer, lyrics, progress, and live `48×48` RGB565 spinning album cover art on the ESP32 vinyl screen) |
| **Companion-Device Spotify Audio Playback on MAX98357A** | Native Apple AirPlay 1 (RAOP / ALAC / PCM + DACP touch controls) over local Wi-Fi | **DeskFlow ESP32-S3 I2S → MAX98357A speaker** | **Implemented & verified** (iPhone/iPad/Mac selects `DeskFlow` in Spotify's *"AirPlay or Bluetooth"* / iOS AirPlay selector; DeskFlow decodes and plays audio through MAX98357A without bypassing Spotify DRM) |
| **Native Embedded Spotify Connect (`eSDK`)** | Commercial Spotify eSDK | N/A | **Not supported** (requires Spotify hardware partner agreement & NDA) |

## Resource & Architecture Analysis (ESP32-S3 N16R8)

- **PSRAM budget:** `8 MB` OPI PSRAM cleanly hosts the dual `150 KB` ST7789 framebuffers, `64 KB` AirPlay/audio PCM ring buffer, ALAC decoder state, and `48×48` RGB565 cover art (`4,608 B` BSS) with `> 7 MB` PSRAM free.
- **I2S arbitration:** `AudioManager` enforces single-owner I2S access (`AudioSource::AirPlay`, `LocalStorage`, `SystemTone`). High-priority alarms cleanly preempt media playback; routine UI tones do not interrupt active AirPlay audio.
- **DACP touch controls:** When an iPhone/iPad/Mac streams Spotify via AirPlay to `DeskFlow`, the 3× TTP223 touch buttons (`PLAY/PAUSE`, `NEXT`, `PREV`) route commands via DACP (`_dacp._tcp` + `Active-Remote`) when the sender advertises DACP, and automatically route via Spotify Web API MQTT when AirPlay is inactive.
