# DeskFlow v4.0.1 — Production Release Notes

## Highlights

- **ESP32-S3 Native AirPlay 1 (RAOP) Receiver:** Advertises `DeskFlow` over mDNS on the existing Wi-Fi station connection, decodes ALAC/PCM streams into I2S (`MAX98357A`, `BCLK=GPIO21`, `LRCLK=GPIO40`, `DIN=GPIO41`, `AMP_EN=GPIO18`, `I2S0`), supports volume synchronization, DMAP metadata, and DACP touch playback controls (`PLAY/PAUSE`, `NEXT`, `PREV`).
- **Unified Audio Architecture (ESP32-S3 & ESP32 Classic):** Routes UI feedback sounds, Morse code, MIDI melodies, alarms, focus chimes, startup chime, AirPlay, and MicroSD RIFF/WAV (`16-bit PCM`) playback through `AudioManager` with soft 4 ms anti-click ramps, mute/volume limiting, and priority arbitration — while retaining full legacy piezo buzzer fallback (`DESKFLOW_ENABLE_EXTERNAL_SPEAKER=0`).
- **Hardened MQTTS Security (`mqtt.thetechdude.io.vn:8883`):** Authenticated TLS 1.2+/1.3 with ESP-IDF built-in CA certificate bundle validation (`useBuiltinCACertBundle()`, no `setInsecure()`), automatic NVS migration from legacy `10th012013.duckdns.org:1883`, 3 s socket timeout, and least-privilege per-device broker ACLs.
- **Spotify Control + Spinning Album Cover Art:** Restored end-to-end Spotify control over MQTTS and added live `48×48` RGB565 spinning album cover art on the ESP32 **Đĩa than Spotify** (`vinyl`) screen with fast PSRAM scanline blitting (`drawRGBBitmapFast`) and freeze fixes.
- **ESP32 Portal & Hardware Fixes:** Fixed ArduinoJson 7 overwrite bug causing `"Lỗi quét Wi-Fi"` on `/api/scan_wifi` & `/api/get_saved_wifi`, added presentation-only **"Pin ảo"** (Virtual Battery) mode, and fixed TTP223 touch navigation (`G4/G5/G6`).
- **iOS v4.0.1 App Upgrades:** Fixed full-bleed opaque DeskFlow AppIcon (`1024×1024` + iPhone/iPad sizes) & in-app brand logo, added hardware-independent Standalone Focus Mode, Spotify Remote + native `AVRoutePickerView` AirPlay selector, Station LED/View/Clock/Morse controls, Alarms & Timetable, Siri/Shortcuts `AppIntents`, and `UserNotifications` Focus completion alerts.

---

## Capability Inventory (Honest Status)

| Feature | ESP32-S3 (Speaker+AirPlay) | ESP32-S3 (Standard) | ESP32 Classic | Android | iOS | Windows / Linux / macOS |
|---|:---:|:---:|:---:|:---:|:---:|:---:|
| Focus Mode + Math Unlock | Yes | Yes | Yes | Yes | Yes (+ Standalone) | Yes |
| Hardened MQTTS (`8883` TLS) | Yes | Yes | Yes | Via HTTPS API | Via HTTPS API | Via HTTPS API |
| Spotify Remote Control + Sync | Yes | Yes | Yes | Yes | Yes | Yes |
| Spinning Vinyl Album Cover Art | Yes | Yes | Yes | N/A | Triggers `vinyl` view | Triggers `vinyl` view |
| Native AirPlay 1 (RAOP) Audio | Yes | Off by flag | N/A | N/A | Native `AVRoutePickerView` | macOS system AirPlay |
| Native Spotify Connect (`eSDK`) | No (proprietary) | No | No | N/A | Use AirPlay → `DeskFlow` | Use AirPlay → `DeskFlow` |
| Unified MAX98357A Speaker Audio | Yes | Piezo fallback | Optional build flag | N/A | N/A | N/A |
| MicroSD WAV Audio Playback | Yes (`SDCARD=1`) | Off by flag | Optional flag | N/A | N/A | N/A |
| Siri / App Intents & Notifications | N/A | N/A | N/A | Widgets / Quick Tiles | Yes (`AppIntents` + Local Notifs) | macOS MenuBarExtra |
| System Screen Time App Blocking | N/A | N/A | N/A | Overlay (`SYSTEM_ALERT_WINDOW`) | Not enabled (needs Apple `FamilyControls` entitlement) | Window lock (OS-specific) |

---

## Installation & Upgrade Instructions

### ESP32-S3 N16R8 (Recommended: `DeskFlow-4.0.1-esp32s3-speaker-airplay.bin`)
- **App-only upgrade (preserves NVS, Wi-Fi, MQTT credentials, SPIFFS, partition table):**
  ```bash
  esptool --port /dev/cu.usbmodem1101 --baud 921600 --after watchdog-reset \
    write-flash --flash-mode keep --flash-freq keep --flash-size keep \
    0x10000 DeskFlow-4.0.1-esp32s3-speaker-airplay.bin
  ```
- **Fresh full flash:** Extract `DeskFlow-4.0.1-esp32s3-speaker-airplay-flash-pkg.zip` and follow `FLASH_INSTRUCTIONS.md` inside.
- **Standard build (piezo buzzer, AirPlay disabled):** Use `DeskFlow-4.0.1-esp32s3-standard.bin`.

### ESP32-WROOM-32 Classic
- App-only upgrade (`min_spiffs` layout):
  ```bash
  esptool --port /dev/cu.usbserial-XXXX --baud 921600 write-flash 0x10000 DeskFlow-4.0.1-esp32-classic.bin
  ```

### Mobile & Desktop Clients
- **Android:** Install `DeskFlow-4.0.1-android.apk`.
- **iOS (Unsigned ARM64 IPA):** Sideload `DeskFlow-4.0.1-ios-unsigned-arm64.ipa` via Sideloadly / AltStore (see `ios-app/SIDELOADLY.md`).
- **Windows:** Run `DeskFlow-Setup-4.0.1.exe` or extract `DeskFlow-4.0.1-win-x64.zip`.
- **Linux:** Install `.deb`, `.rpm`, `.AppImage`, or `.tar.gz`.
- **macOS:** Open `DeskFlow-4.0.1-macos-arm64.dmg` (or extract `.zip`).

Verify any downloaded file against `SHA256SUMS.txt` before installing.
