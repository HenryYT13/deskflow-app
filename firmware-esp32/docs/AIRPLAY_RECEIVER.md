# DeskFlow ESP32-S3 — Native AirPlay Audio Receiver

## Overview

DeskFlow ESP32-S3 (`firmware-esp32/deskflow_s3/`) includes a native **AirPlay 1 (RAOP)** audio receiver that advertises the station as **`DeskFlow`** over mDNS (`_raop._tcp`) and streams decoded audio from an iPhone, iPad, or Mac to the onboard **MAX98357A** I2S Class-D amplifier.

> **Implemented Protocol Version:** **AirPlay 1 (RAOP)** over RTSP/1.0 (`TCP 5000`) + UDP RTP (`ALAC` and uncompressed `PCM L16`, 44.1 kHz 16-bit stereo downmixed to mono for MAX98357A), with RSA-2048/AES-128-CBC transport crypto (ESP-IDF Mbed TLS 3.6.6), DMAP metadata (`minm`/`asar`/`asal`), progress, and receiver volume control. This is **not** AirPlay 2 (no HAP/FairPlay/PTPv2 multi-room).

---

## Architecture

```text
AirPlay Client (iPhone / iPad / Mac)
                |
        Wi-Fi (Existing STA)
                |
   airplay_raop.{h,c}  (mDNS _raop._tcp + RTSP/1.0 + UDP RTP + Mbed TLS)
        |                    |
   airplay_alac.{h,c}   airplay_dmap.{h,c}
   (ALAC / L16 Decode)  (Title/Artist/Album)
        |                    |
   airplay_receiver.{h,cpp}  (256 KiB PSRAM Jitter Buffer + Safe Vol Cap)
                |
       AudioManager          (Multi-source I2S Arbitration + 256 KiB PSRAM Ring
                              + Dedicated Core 1 FreeRTOS `df_audio_tx` Task)
                |
       I2sAudioDriver        (Internal SRAM 12x512 DMA Bounce Ring, I2S Port 0)
                |
           MAX98357A         (GPIO18 AMP_EN, GPIO21 BCLK, GPIO40 LRCLK, GPIO41 DOUT)
```

### Multi-Source Audio Arbitration (`AudioSource`)

`AudioManager` arbitrates exclusive I2S ownership across:
- `AudioSource::SystemTone` (existing nav beep / speaker test)
- `AudioSource::AirPlay` (active in this phase)
- `AudioSource::LocalStorage` (reserved for future MicroSD playback)
- `AudioSource::AndroidWifiAudio` (reserved for future custom DeskFlow Android Wi-Fi Audio protocol)
- `AudioSource::DlnaUpnp` (reserved for future DLNA/UPnP renderer)

Only one source can own I2S at a time. While AirPlay owns I2S, non-critical system tones are suppressed instead of interrupting or corrupting playback.

### Display-Update Noise Mitigation

Previously, `AudioManager::update()` drained PCM only inside Arduino `loop()` alongside blocking ST7789 SPI frame transfers (`s3Display.present()`), allowing I2S DMA underruns during display updates. Streaming sources now run a dedicated FreeRTOS task (`df_audio_tx`, Core 1, priority 4 — above `loopTask` priority 1) that preempts display SPI flushes for <100 µs per DMA chunk, uses a 12×512 Internal SRAM DMA ring (~139 ms headroom @ 44.1 kHz mono), keeps I2S initialized throughout the session, and automatically pulls `I2S_AMP_EN_PIN` LOW after 400 ms of pause/silence so MAX98357A stays dead silent when idle.

### Power-Supply Safety

To protect temporarily limited USB power rails:
- `DESKFLOW_AIRPLAY_MAX_VOLUME_PCT` defaults to `70` (AirPlay `0.0 dB` maps to 70%, `-144 dB` maps to 0%).
- `DESKFLOW_AIRPLAY_DEFAULT_VOLUME_PCT` defaults to `45`.
- Existing LED brightness and system volume defaults are untouched.

---

## Feature Flag & Rollback

Compile-time flag in `s3_hardware_config.h`:

```c
#define DESKFLOW_ENABLE_AIRPLAY 1 // Default 1 on ESP32-S3 when AUDIO & EXTERNAL_SPEAKER are 1
```

- **Build with AirPlay enabled:**
  `EXTRA_FLAGS="-DDESKFLOW_ENABLE_AIRPLAY=1" ./firmware-esp32/scripts/build_s3.sh`
- **Build with AirPlay disabled (clean rollback):**
  `EXTRA_FLAGS="-DDESKFLOW_ENABLE_AIRPLAY=0" ./firmware-esp32/scripts/build_s3.sh`
- **ESP32 Classic (`firmware-esp32/khkt/`):** AirPlay is excluded completely (`min_spiffs` 4 MB target untouched).

---

## Upstream Dependencies & Licensing

| Component | Source | License | Role |
|---|---|---|---|
| RAOP RTSP/RTP/DMAP Core | Adapted from [`sle118/squeezelite-esp32`](https://github.com/sle118/squeezelite-esp32) `components/raop` (Philippe, 2019–2020) & HairTunes (James Laird, 2011) | **MIT** | AirPlay 1 RTSP server, UDP RTP receiver, resend & timing, DMAP metadata |
| ALAC Decoder | [`mikebrady/shairport-sync`](https://github.com/mikebrady/shairport-sync) `alac.c`/`alac.h` (David Hammerton, 2005) | **MIT** | Pure-C Apple Lossless (ALAC) frame decoding |
| Mbed TLS 3.6.6 & `espressif/mdns` | Bundled in Arduino-ESP32 `3.3.12` | **Apache-2.0** | RSA-2048 OAEP/PKCS#1 v1.5, AES-128-CBC, mDNS `_raop._tcp` |

### Why `rbouteiller/airplay-esp32` (AirPlay 2) Was Not Directly Integrated

- Licensed **GPL-3.0-or-later** with a custom exception for Espressif's closed-source precompiled `espressif/esp_audio_codec`.
- Requires **ESP-IDF v6.1+** and external IDF Component Manager packages (`espressif/libsodium ^1.0.21`, `espressif/esp_audio_codec ^2.5.0`) that are not present in DeskFlow's Arduino-ESP32 `3.3.12` (ESP-IDF 5.5.x) build environment.
- AirPlay 1 (RAOP) provides native iPhone/iPad/Mac discovery and lossless playback with ~62 KB flash overhead, zero external libraries, MIT licensing, and full preservation of the existing DeskFlow firmware.

---

## Competition Networking & iPhone Personal Hotspot Notes

- **Important:** iPhone Personal Hotspot frequently enables **AP/client isolation** or restricts multicast mDNS (`224.0.0.251:5353`) between the iPhone host interface and Wi-Fi hotspot clients, which can prevent `_raop._tcp` discovery on some iOS versions. **Do not assume Personal Hotspot discovery works without physical testing on the exact competition iPhone.**
- **Recommended competition network setups (in order of reliability):**
  1. **Dedicated portable travel router** (e.g., GL.iNet / TP-Link Nano 2.4 GHz AP powered by a USB power bank) with **AP Isolation OFF** and multicast enabled. Connect both the competition iPhone and DeskFlow to this private SSID — zero venue Wi-Fi interference, works completely offline with no internet required!
  2. **Laptop Wi-Fi hotspot** (macOS/Windows/Linux shared Wi-Fi with mDNS forwarding) if a travel router is unavailable.
  3. **Venue Wi-Fi** only if verified in advance that AP/client isolation is disabled and mDNS multicast is allowed.

---

## Future Android Audio Scope (Not Implemented in This Phase)

- `AudioSource::DlnaUpnp` and `AudioSource::AndroidWifiAudio` are already reserved in `AudioManager`.
- **Note:** DLNA/UPnP only casts media from DLNA-capable apps and does **not** provide universal Android system-wide audio routing. Universal Android audio routing will require a custom DeskFlow Android Wi-Fi Audio sender (using Android `AudioPlaybackCapture`) paired with a lightweight PCM/Opus UDP receiver on ESP32-S3.
- **Bluetooth Classic A2DP** is hardware-unsupported on ESP32-S3 (BLE 5.0 only) and will not be attempted.
