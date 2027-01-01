# DeskFlow — Project Memory & Architecture Reference

> **Canonical Version:** `4.0.8` (from [`VERSION`](VERSION))
> **Repository:** `HenryYT13/deskflow-app`  
> **Scope:** Cross-platform client applications (Android, iOS, Windows, Linux, macOS) + ESP32-S3 / ESP32 Classic Station firmware. The backend REST/MQTTS server lives in `HenryYT13/deskflow-backend`.

---

## 1. Project Identity

- **What DeskFlow is:** A multi-device study/work ecosystem pairing a physical **ESP32 desk hardware station** with native clients on **Android**, **Windows**, **Linux**, and **macOS**, coordinated by a central backend (`https://df.api.thetechdude.io.vn`).
- **Main purpose:** Enforce distraction-free Focus Mode sessions (with server-verified arithmetic unlock challenges), manage alarms, sticky notes, exam countdowns, timetables (TKB), Google Calendar events, weather/AQI, Spotify playback/lyrics, PC telemetry, and hardware lighting/display/buzzer controls.
- **Intended users:** Students and knowledge workers (primary localization in Vietnamese `vi` and English `en`, including Vietnamese school timetable & uniform tracking).
- **Core design principles (observed in source):**
  - **Backend-authoritative state:** Focus sessions, notes, countdowns, alarms, and device pairing state are owned by the backend; clients sync and avoid optimistic state overrides on destructive actions (e.g., deleting the last note).
  - **Platform-native UI:** Each client uses its OS-native UI toolkit (Jetpack Compose Material 3, WinUI 3 Mica, GTK4 + Libadwaita, SwiftUI) rather than a cross-platform web wrapper.
  - **Anti-bypass Focus locking:** Active Focus sessions lock clients to varying degrees (Android overlay + foreground service, Windows/macOS always-on-top + close/quit blocking, Linux close/quit blocking + X11 `_NET_WM_STATE_ABOVE`) until unlocked via `/api/focus/challenge` + `/api/focus/verify` or session expiry.

---

## 2. Repository Structure

| Path | Responsibility |
|---|---|
| [`VERSION`](VERSION) | Single source of truth for semver (`4.0.8`). |
| [`global.json`](global.json) | Pins .NET SDK `8.0.100` (`latestFeature`). |
| [`scripts/sync_version.py`](scripts/sync_version.py) | Propagates `VERSION` across Linux, Windows, macOS, and ESP32 (`android-app` reads `VERSION` directly in Gradle). |
| [`shared/api-contracts/`](shared/api-contracts/) | Partial [`openapi.yaml`](shared/api-contracts/openapi.yaml) and [`mqtt-contracts.json`](shared/api-contracts/mqtt-contracts.json) (**lagging behind actual clients/firmware**). |
| [`shared/design-tokens/tokens.json`](shared/design-tokens/tokens.json) | Dark/Light hex palette, spacing/radii, 9 canonical `stationViews`, 7 `clockStyles`. |
| [`shared/assets/`](shared/assets/) | Shared SVG app icon ([`deskflow-icon.svg`](shared/assets/deskflow-icon.svg)). |
| [`android-app/`](android-app/) | Kotlin + Jetpack Compose Android client, home widgets, Quick Settings tiles, foreground service. |
| [`win/`](win/) | C# (.NET 8) + WinUI 3 desktop client, xUnit tests, Inno Setup script. |
| [`linux/`](linux/) | Python 3 + GTK4 + Libadwaita desktop client, unit/integration tests, `.deb`/`.rpm`/`AppImage`/`.tar.gz` packager. |
| [`macos/`](macos/) | Swift 5.9 + SwiftUI macOS 13+ app, MenuBarExtra, DMG/ZIP packager & bundle verifier. |
| [`firmware-esp32/khkt/`](firmware-esp32/khkt/) | Arduino C++ firmware for ESP32-WROOM-32 station (`khkt.ino` + modular headers/cpp). |
| [`firmware-esp32/deskflow_s3/`](firmware-esp32/deskflow_s3/) | ESP32-S3-WROOM-1-N16R8 station firmware (`s3_hardware_config.h`, `DESKFLOW_TOUCH_PANEL_TTP223` option). |
| [`hardware/deskflow-controller/`](hardware/deskflow-controller/) | Rev 2.0 custom ESP32-S3 Main Controller KiCad 8 project (9 schematics, 2-layer `108×86 mm` PCB w/ 2S `VEC3R0335QG` supercap hold-up + `TPS2116` mux + full `.wrl`/`.step` 3D models, Gerbers/BOM/CPL, docs). |
| [`hardware/deskflow-touch-panel/`](hardware/deskflow-touch-panel/) | Rev 2.0 Capacitive Touch Panel KiCad 8 project (`3× TTP223-BA6`, 2-layer `84×33 mm` PCB, `1–2 mm` ABS/PC thru-plastic). |
| [`.github/workflows/release.yml`](.github/workflows/release.yml) | Tag-triggered (`v*`) & manual CI releasing Android APK, Linux packages, Windows EXE/ZIP, macOS DMG/ZIP, ESP32 BIN/ELF. |

---

## 3. Architecture

```mermaid
flowchart LR
    subgraph Clients["Client Apps (REST + Bearer Token)"]
        AND["Android (Kotlin / Compose)"]
        WIN["Windows (C# / WinUI 3)"]
        LIN["Linux (Python / GTK4 + Adw)"]
        MAC["macOS (Swift / SwiftUI)"]
    end

    subgraph External["External Infrastructure (Not in Repo)"]
        API["DeskFlow Backend REST API\nhttps://df.api.thetechdude.io.vn"]
        MQTT["Authenticated MQTTS Broker\nmqtt.thetechdude.io.vn:8883 (TLS)"]
    end

    subgraph Hardware["ESP32 Station (deskflow_s3 & khkt)"]
        ESP["ESP32-S3 N16R8 / ESP32 Classic\nST7789 240x320 + 24x WS2812B\n+ MAX98357A I2S / Buzzer + 3x TTP223 + SD"]
        PORTAL["Local HTTP Portal\nhttp://192.168.4.1 / LAN IP"]
    end

    AND -->|HTTPS JSON| API
    WIN -->|HTTPS JSON (1s telemetry poll)| API
    LIN -->|HTTPS JSON (1s telemetry poll)| API
    MAC -->|HTTPS JSON (1s telemetry poll)| API

    API <-->|Loopback Auth 1883| MQTT
    MQTT <-->|Authenticated TLS 8883| ESP
    ESP -->|HTTPS: signed OTA; pair-code/screenshot transport constraints documented| API
    PORTAL <-->|Local Wi-Fi / SoftAP| ESP
```

- **State & Sync Pattern:**
  - Desktop & Android clients communicate strictly via HTTP polling (`1s` loop on Windows/Linux/macOS for telemetry + station status + Spotify; `12s` notification polling and `30s` focus polling in Android services). There are **no** WebSockets or SSE streams in client code.
  - ESP32 receives real-time updates via MQTT (`PubSubClient`) and serves a bounded, recoverable local HTTP server on port 80 for Wi-Fi/broker provisioning, live screen mirroring, and direct hardware controls; mDNS and captive DNS recover across STA/AP/DHCP transitions.

---

## 4. Platform Details

### Android ([`android-app/`](android-app/))
- **Language / Framework:** Kotlin, Jetpack Compose (BOM `2024.12.01`), Material 3, Navigation Compose `2.8.5`, minSdk 26 / compileSdk & targetSdk 35, Java 17.
- **Entry Points:** [`DeskFlowApp`](android-app/app/src/main/java/com/deskflow/app/DeskFlowApp.kt) (`Application`), [`MainActivity`](android-app/app/src/main/java/com/deskflow/app/ui/MainActivity.kt), [`FocusNotificationService`](android-app/app/src/main/java/com/deskflow/app/service/FocusNotificationService.kt), [`BootReceiver`](android-app/app/src/main/java/com/deskflow/app/service/BootReceiver.kt).
- **Architecture:** Repository pattern without Jetpack `ViewModel`s—Compose screens observe `StateFlow`s directly from [`FocusRepository`](android-app/app/src/main/java/com/deskflow/app/data/repository/FocusRepository.kt) and [`SecurePreferences`](android-app/app/src/main/java/com/deskflow/app/data/local/SecurePreferences.kt).
- **Key Services & Integrations:**
  - Networking: Retrofit `2.11.0` + OkHttp `4.12.0` + `kotlinx.serialization` ([`ApiClientFactory`](android-app/app/src/main/java/com/deskflow/app/data/api/ApiClientFactory.kt), [`FocusApiService`](android-app/app/src/main/java/com/deskflow/app/data/api/FocusApiService.kt)).
  - Storage: `EncryptedSharedPreferences` (AES256-GCM/SIV, fallback to plain `SharedPreferences`) + [`ActivityStore`](android-app/app/src/main/java/com/deskflow/app/data/local/ActivityStore.kt) (max 100 events).
  - QR Scanning: `zxing-android-embedded:4.3.0` in [`PairingScreen.kt`](android-app/app/src/main/java/com/deskflow/app/ui/pairing/PairingScreen.kt) & [`SettingsScreen.kt`](android-app/app/src/main/java/com/deskflow/app/ui/settings/SettingsScreen.kt).
  - Focus Lock: Foreground service (`specialUse`) + `SYSTEM_ALERT_WINDOW` full-screen overlay (`WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY`) when app is backgrounded, 2.5s watchdog, `onTaskRemoved` self-restart.
  - Android Extras: 7 home-screen widgets ([`DeskFlowWidgetProvider`](android-app/app/src/main/java/com/deskflow/app/service/DeskFlowWidgetProvider.kt), [`DeskFlowTkbWidgetProvider`](android-app/app/src/main/java/com/deskflow/app/service/DeskFlowTkbWidgetProvider.kt), 5 card widgets in [`DeskFlowExtraWidgets.kt`](android-app/app/src/main/java/com/deskflow/app/service/DeskFlowExtraWidgets.kt)), 2 Quick Settings tiles ([`DeskFlowQuickTiles.kt`](android-app/app/src/main/java/com/deskflow/app/service/DeskFlowQuickTiles.kt)), accelerometer shake-to-dismiss alarm ([`ShakeAlarmDismissCard`](android-app/app/src/main/java/com/deskflow/app/ui/control/DeskFlowWebParityExtras.kt#L897)), background alert polling in `DeskFlowApp`.
- **Considerations:** `release` buildType currently uses `debug.keystore` signing; `allowBackup="false"`.

### Windows ([`win/`](win/))
- **Language / Framework:** C# / `.NET 8` (`net8.0-windows10.0.19041.0`), WinUI 3 (`Microsoft.WindowsAppSDK 1.5.240627000`), unpackaged self-contained (`WindowsPackageType=None`, `WindowsAppSDKSelfContained=true`, `x64` & `ARM64`).
- **Entry Points:** [`Program.cs`](win/DeskFlow/Program.cs) (`--version`, `--self-test`, global exception handlers -> `%LOCALAPPDATA%\DeskFlow\crash.log`), [`App.xaml.cs`](win/DeskFlow/App.xaml.cs), [`MainWindow.xaml.cs`](win/DeskFlow/MainWindow.xaml.cs).
- **Architecture:** Code-behind WinUI 3 `Window` (`NavigationView` + `Mica` titlebar) calling [`DeskFlowApiClient`](win/DeskFlow/Services/DeskFlowApiClient.cs) directly. Pure logic isolated in [`FocusLockPolicy.cs`](win/DeskFlow/Models/FocusLockPolicy.cs) and [`ApiModels.cs`](win/DeskFlow/Models/ApiModels.cs) for cross-platform `net8.0` xUnit testing.
- **Key Services & OS Integration:**
  - Telemetry via P/Invoke (`kernel32.dll`: `GlobalMemoryStatusEx`, `GetSystemTimes`, `GetSystemPowerStatus`).
  - Focus Lock via `user32.dll` `SetWindowPos(HWND_TOPMOST)`, disabling minimize/maximize (`OverlappedPresenter`), and canceling `AppWindow.Closing`.
  - Settings persisted as plaintext JSON in `%LOCALAPPDATA%\DeskFlow\settings.json`.
- **Considerations:** WinUI 3 unpackaged publish requires copying `DeskFlow.pri` -> `resources.pri` and bundling VC++ runtime DLLs (handled in `.csproj` + `release.yml`). No native Windows Toast notifications or tray icon.

### Linux ([`linux/`](linux/))
- **Language / Framework:** Python 3 (`>= 3.10`), PyGObject (`Gtk 4.0`, `Adw 1`), standard library `urllib.request`, optional `psutil` for local telemetry.
- **Entry Points:** [`linux/bin/deskflow`](linux/bin/deskflow) -> [`deskflow.main:main`](linux/src/deskflow/main.py) (`--version`, `--self-test`), [`DeskFlowMainWindow`](linux/src/deskflow/window.py).
- **Architecture:** [`DeskFlowApplication`](linux/src/deskflow/main.py) (`Adw.Application`) + [`DeskFlowMainWindow`](linux/src/deskflow/window.py) (`Adw.ApplicationWindow` with `Gtk.Paned` sidebar + `Gtk.Stack` of 8 sidebar pages + `weather` view) + [`DeskFlowApiClient`](linux/src/deskflow/api_client.py) + [`ConfigStore`](linux/src/deskflow/models.py).
- **Key Services & OS Integration:**
  - Background HTTP calls run via threading + `GLib.idle_add`.
  - Settings stored in `$XDG_CONFIG_HOME/deskflow/settings.json` (fallback `~/.config/deskflow/settings.json`) with `0600` permissions.
  - Focus Lock blocks `close-request` and `app.quit` (`Ctrl+Q`), and sends X11 `_NET_WM_STATE_ABOVE` via `ctypes` (`libX11`); on Wayland, always-on-top is not enforced by compositor design.
- **Packaging:** [`build_packages.sh`](linux/packaging/build_packages.sh) outputs `.tar.gz`, `.deb`, `.rpm`, and self-extracting `.AppImage` to `artifacts/linux/`.

### macOS ([`macos/`](macos/))
- **Language / Framework:** Swift 5.9, SwiftUI + AppKit (`macOS 13.0+`), SwiftPM (`Package.swift`) + Xcode project (`DeskFlow.xcodeproj`).
- **Entry Points:** [`DeskFlowApp`](macos/DeskFlow/DeskFlowApp.swift) (`--version`, `--run-tests`, `--self-test`), [`MainSplitView`](macos/DeskFlow/Views/MainSplitView.swift), [`FocusAppDelegate`](macos/DeskFlow/Services/FocusWindowLock.swift).
- **Key Services & OS Integration:**
  - [`DeskFlowApiClient`](macos/DeskFlow/Services/DeskFlowApiClient.swift) (`@MainActor ObservableObject`, `URLSession`).
  - Telemetry via `IOKit` (`IOPSCopyPowerSourcesInfo`) and Mach `host_statistics` / `host_statistics64`.
  - Native `MenuBarExtra` (`sparkles.tv`) for live status + quick LED/TKB/Focus 25m controls.
  - Focus Lock ([`FocusWindowLock`](macos/DeskFlow/Services/FocusWindowLock.swift)) sets `NSWindow.level = .floating`, disables close/miniaturize/zoom buttons, intercepts `⌘Q/⌘W/⌘M/⌘H` via `NSEvent.addLocalMonitorForEvents`, blocks `applicationShouldTerminate`, and unhides on `applicationDidHide`.
  - Settings & `deviceToken` stored in `UserDefaults.standard` (plaintext plist).
- **Considerations:** Hardened entitlement `com.apple.security.network.client` only; CI builds `arm64` DMG/ZIP with optional Developer ID signing & notarization or ad-hoc signing.

### ESP32 Station ([`firmware-esp32/khkt/`](firmware-esp32/khkt/) & [`firmware-esp32/deskflow_s3/`](firmware-esp32/deskflow_s3/))
- **Classic Target (`firmware-esp32/khkt/`):** Classic `ESP32-WROOM-32` (`esp32:esp32:esp32:PartitionScheme=min_spiffs`), Arduino C++.
- **ESP32-S3 Target (`firmware-esp32/deskflow_s3/`):** Dedicated `ESP32-S3-WROOM-1-N16R8` target (`16 MB` QIO Flash, `8 MB` Octal PSRAM `PSRAM=opi`, `CPUFreq=240`, `USBMode=hwcdc`), Arduino C++ featuring [`MemoryManager`](firmware-esp32/deskflow_s3/memory_manager.h), PSRAM double/differential display buffering ([`S3DisplayManager`](firmware-esp32/deskflow_s3/s3_display_manager.h)), 1-pass PSRAM screenshots, PSRAM MQTT JSON/SD/audio staging buffers, `/api/memory`, and dedicated S3 GPIO map ([`s3_hardware_config.h`](firmware-esp32/deskflow_s3/s3_hardware_config.h)).
- **Structure (Classic):** [`khkt.ino`](firmware-esp32/khkt/khkt.ino) + [`hardware_config.h`](firmware-esp32/khkt/hardware_config.h) + [`sd_card_driver.h/.cpp`](firmware-esp32/khkt/sd_card_driver.h) + [`storage_manager.h/.cpp`](firmware-esp32/khkt/storage_manager.h) + [`i2s_audio_driver.h/.cpp`](firmware-esp32/khkt/i2s_audio_driver.h) + [`audio_manager.h/.cpp`](firmware-esp32/khkt/audio_manager.h) + [`clock_styles.h/.cpp`](firmware-esp32/khkt/clock_styles.cpp) + [`i18n.h/.cpp`](firmware-esp32/khkt/i18n.cpp) + [`alarm_tune.h/.cpp`](firmware-esp32/khkt/alarm_tune.cpp) + [`melody.h`](firmware-esp32/khkt/melody.h) + [`arcade_games.h`](firmware-esp32/khkt/arcade_games.h) + [`extra_views.h`](firmware-esp32/khkt/extra_views.h) + [`v24_views.h`](firmware-esp32/khkt/v24_views.h) + [`vn_font.h`](firmware-esp32/khkt/vn_font.h).
- **Dependencies:** `Adafruit GFX Library`, `Adafruit ST7735 and ST7789 Library`, `Adafruit NeoPixel`, `PubSubClient`, `ArduinoJson` (plus built-in `SD`/`FS` & `driver/i2s*` when expansion flags are enabled).

---

## 5. Backend Contract (Observed Across Clients & Firmware)

Android, Windows, Linux, and macOS use the backend donation API. Free-amount
sessions send a null or omitted `amount_vnd`, and display the actual amount
only once the backend confirms it. The backend owns the QR proxy and SePay webhook.

> **Canonical Base URL:** `https://df.api.thetechdude.io.vn` (all clients auto-migrate away from legacy `10th012013.duckdns.org` HTTP URLs).  
> **Authentication:** `Authorization: Bearer <device_token>` header. HTTP `401` triggers `clearAuth()` on clients; `403 insufficient_scope` indicates pairing without `"control"` scope.

### REST Endpoints Verified in Client Code
| Group | Method & Path | Auth | Consumers | Notes / Schema Highlights |
|---|---|---|---|---|
| **Health** | `GET /api/app/health` | No | All 4 | Returns `{status, service, version}` |
| **Pairing** | `POST /api/focus/pair` | No | All 4 | Body: `{pairing_code/code, device_name, platform, client_version}` -> `{device_token, device_id, device_name, scopes[]}` |
| | `POST /api/focus/pair/session/create` | No | Win/Lin/Mac | Body: `{device_name, platform}` -> `{session_id, qr_payload, expires_in}` |
| | `GET /api/focus/pair/session/{id}` | No | Win/Lin/Mac | Polls until `status == "approved"` -> `{device_token, device_id, device_name, scopes}` |
| | `POST /api/focus/pair/session/{id}/approve`, `/reject` | Yes | Android | Approves/rejects desktop QR session from paired phone |
| | `GET /api/focus/devices`, `POST /api/focus/devices/{id}/rename`, `POST /api/focus/unpair` | Yes | All 4 | Device list, rename, unpair (`{device_id}`) |
| | `GET/POST /api/app/control/device/selected` | Mixed | All 4 | Select active ESP32/display target `{device_id}` |
| **Focus** | `GET /api/focus/status` | Yes | All 4 | `{enabled, focus_active, phase, remaining_seconds, total_seconds, cycle_count}` |
| | `POST /api/focus/enable` | Yes | All 4 | `{duration_minutes, break_minutes, session_type, reason, language}` |
| | `POST /api/focus/challenge` | Yes | All 4 | `{language, force_new}` -> `{challenge_id, question, ...}` |
| | `POST /api/focus/verify` | Yes | All 4 | `{challenge_id, answer, language}` |
| | `GET /api/focus/history`, `POST /api/focus/classify-url` | Yes | All 4 / And | History list; URL classification on Android |
| **Notes** | `GET/POST /api/app/control/notes`, `DELETE .../notes/{id}`, `POST .../notes/{id}/pin`, `POST .../notes/unpin` | Yes | All 4 | Returns full `notes[]` list + `active_note_id`/`active_station_note_id` |
| **Countdowns** | `GET/POST /api/app/control/countdowns`, `DELETE .../countdowns/{id}`, `POST .../countdowns/{id}/pin` | Yes | All 4 | `{name, title, target_date, days_left, pinned}` |
| **Alarms** | `GET/POST /api/app/control/alarms`, `PUT /api/app/control/alarms/{id}`, `DELETE .../alarms/{id}`, `POST .../alarms/{id}/toggle` | Yes | All 4 | Persistent alarms `{time, label, repeat_days, buzzer_duration, math_challenge, enabled}` |
| | `GET .../alarm/active`, `POST .../alarm/solve`, `/cancel`, `/emergency-stop`, `/confirm-awake`, `/buzz`, `/shake-dismiss` | Yes | And (most) / Win/Lin/Mac (stop & buzz) | Active math alarm resolution & manual buzz |
| **Display & Clock** | `POST /api/app/control/display/view` (fallback `/switch-view`) | No/Opt | All 4 | `{view}` (`main`, `stats`, `tkb`, `calendar`, `weather`, `lyrics`, `notes`, `countdown`, `focus`, `clock`, etc.) |
| | `GET/POST /api/app/control/clock-style` | No/Opt | All 4 | Note: **`clock-style` (hyphen)** in all clients vs `/clock/style` in `openapi.yaml` |
| **LED & Buzzer** | `POST /api/app/control/lamp/color`, `/dim`, `/off`, `POST /api/app/control/led` | Yes | All 4 | Hex color, brightness (`led: 0..100`), toggle/blink; Android also has `/lamp/effect`, `/lamp/ambient`, `/lamp/bpm-sync` |
| | `POST /api/app/control/morse/play`, `/stop` | Yes | All 4 | `{pattern, unit_ms (30-400), freq (400-5000)}` |
| | `GET .../melody/presets`, `POST .../melody/play`, `/stop`, `GET/POST/DELETE .../melody/library` | Yes | All 4 (presets/play/stop) / And (library, `/inspect`) | Preset ID, `midi_base64`, or note array |
| **Telemetry & Stats** | `POST /api/app/control/telemetry`, `GET /api/app/control/status` | Yes | All 4 | Desktop sends `{cpu, ram_pct, battery, device_id, device_name, timestamp}` every 1s; reads `station`, `server`, `computer` |
| **Weather / TKB / Quotes** | `GET /api/app/control/weather/forecast?city=...`, `GET /api/app/control/timetable/today`, `POST /api/app/control/quote/generate` | Yes | All 4 | Weather intervals, dual-day TKB (`today`/`tomorrow` + `week_number`), Groq AI quote `{topic, limit, pin}` |
| **Spotify** | `GET /api/app/spotify/status`, `POST /api/app/spotify/playback`, `/volume` | Yes | All 4 | Android also calls `/spotify/stats`, `/queue`, `/devices`, `/transfer` |
| **Calendar** | `GET .../calendar/status`, `POST .../sync`, `/config`, `/oauth/start`, `/oauth/disconnect`, `/events`, `DELETE .../events/{id}` | Yes | All 4 | Android also calls `/calendar/quick-add`, `/ai-sync-tkb`, `/control/calendar/holiday` |
| **Settings & Misc** | `GET/POST /api/app/control/settings`, `POST .../timer/start` | Yes | All 4 / And+Mac | ESP32 `darkmode_mode`/`start`/`end`, hardware config; `25m` quick timer |
| **Android-only Extras** | `GET /api/app/control/notifications`, `POST /api/app/ai/chat`, `/control/boot-logo`, `/game/mode`, `/ota/*`, `/backup`, `/restore`, `/github/sync`, `/screenshot/capture`, `/timetable/upload-excel`, `GET /api/public/status` | Yes | Android | Web-parity features implemented in Android `DeskFlowWebParityExtras.kt` / `FocusApiService.kt` |
| **ESP32 Direct HTTPS** | `GET /api/app/station/pair-code`, `POST /api/app/station/ota-trigger`, `GET /api/app/control/ota/firmware.bin`, `POST /api/app/station/screenshot?w=240&h=320` | No | ESP32 | Signed OTA uses the fixed HTTPS origin and ECDSA P-256 verification; pair-code/screenshot transport constraints remain documented in `SECURE_OTA.md` and source. |

### MQTT Contract (Verified in `deskflow_s3.ino` & `khkt.ino`)
- **Broker:** Authenticated TLS `mqtt.thetechdude.io.vn:8883` using ESP-IDF built-in CA certificate bundle (`DeskFlowStationTls::configureMqttTls()`, no `setInsecure()`); automatic NVS migration away from legacy `10th012013.duckdns.org:1883`.
- **ESP32 Subscribes:** `deskflow/display` (including `spotify_update`, `spotify_cover`, `spotify_volume`, `sd_audio_play`, `sd_audio_stop`, `audio_mute`), `deskflow/telemetry`, `deskflow/laptop_stats`, `deskflow/schedule`, `deskflow/alarm`, `deskflow/solve`, `deskflow/weather`, `deskflow/quote`, `deskflow/clock_style`, `deskflow/focus/status`, `deskflow/hardware`, `deskflow/spotify/ack`.
- **ESP32 Publishes:** `deskflow/status_update`, `deskflow/button_action`, `deskflow/hardware_settings_ack`, `deskflow/hardware_settings_request`, `deskflow/clock_style_ack`, `deskflow/clock_style_request`, `deskflow/pair_request`, `deskflow/device_watchdog`, `deskflow/system/restart`, `deskflow/screenshot`.

---

## 6. Existing Functionality Inventory

| Feature | Status | Platforms | Notes |
|---|---|---|---|
| **Code & QR Pairing + Device Management** | **Fully implemented** | Android, Win, Lin, Mac | Android scans QR & approves desktop QR sessions; desktops create/poll QR sessions. ESP32 fetches QR/code via Menu item 10. |
| **Focus Mode + Math Unlock Lock** | **Fully implemented** | Android, Win, Lin, Mac, ESP32 | Platform-native lock enforcement; ESP32 displays focus header/view. |
| **Notes & Countdowns CRUD + Pinning** | **Fully implemented** | Android, Win, Lin, Mac, ESP32 | Authoritative backend sync; ESP32 persists pinned item in NVS. |
| **Alarms (Persistent + Math Alarm + Emergency Stop)** | **Fully implemented** | Android, Win, Lin, Mac, ESP32 | ESP32 plays `alarm_tune.cpp` + red LED strobe; Android adds shake-to-dismiss (`ShakeAlarmDismissCard`). |
| **7 Clock Face Styles & Accent Color** | **Fully implemented** | Android, Win, Lin, Mac, ESP32 | `digital_classic`, `digital_minimal`, `digital_neon`, `analog`, `flip`, `binary`, `word`. |
| **WS2812B LED Ring Control** | **Fully implemented** | Android, Win, Lin, Mac, ESP32 | Color, brightness, on/off/blink on all; 8 effects + Kelvin + speed on ESP32 & Android (`ShopeeRgbEffectsCard`). |
| **Morse Code Studio & MIDI Melody Player** | **Fully implemented** | Android, Win, Lin, Mac, ESP32 | Up to 512 notes in `melody.h`; Android adds Mini Piano & saved melody library. |
| **Weather Forecast, TKB, Google Calendar, Spotify** | **Fully implemented** | Android, Win, Lin, Mac, ESP32 | Calendar month grid on ESP32; OAuth & iCal config on all 4 apps. |
| **PC Telemetry Reporting & Station Telemetry** | **Fully implemented** | Win, Lin, Mac, ESP32 | 1s polling on desktops; ESP32 reports ADC battery %, RSSI, active view. |
| **Scheduled Dark Mode & VI/EN Localization** | **Fully implemented** | Android, Win, Lin, Mac, ESP32 | Same-day & overnight `HH:MM` windows; station language syncs with server. |
| **Android Home Widgets (7) & Quick Tiles (2)** | **Fully implemented (static cards for 5)** | Android | `DeskFlowWidgetProvider` & `DeskFlowTkbWidgetProvider` fetch live API data; 5 extra widgets in `DeskFlowExtraWidgets.kt` are static tap-to-open cards. |
| **macOS MenuBarExtra** | **Fully implemented** | macOS | Live label + quick LED/TKB/25m Focus/Refresh/Quit. |
| **ESP32 Arcade Hub (10 Mini-Games)** | **Fully implemented** | ESP32 (launchable from Android) | Dino, Flappy, Snake, 2048, Tetris, Invaders, Pong, Reaction, Lucky Toolbox, Cookie Clicker. |
| **AI Copilot, Morning Briefing, OTA Trigger, Boot Logo, Screenshot Capture, Excel TKB Upload** | **Platform-specific / Partial** | Android + ESP32 | Available on Android + ESP32; **not** implemented in Win/Lin/Mac. |
| **Self-Update Checkers** | **Partially implemented / Dead code** | Lin (`updater.py`), Win (`CheckForUpdatesAsync`), Mac (`checkForUpdates`) | Linux & Windows update checkers are not wired to UI; Windows hardcodes `"2.4.0"`. |
| **Android Phone Battery & Incoming Call Sync (`DeviceSyncV24Helper`)** | **Dead / Unwired code** | Android (helper only) | `khkt.ino`/`v24_views.h` has receiver stubs, but `DeviceSyncV24Helper` has no callers in `android-app`. |
| **DHT11/DHT22 Room Temp/Humidity Sensor** | **Not implemented (Doc drift)** | None | Claimed in root `README.md`, absent from `khkt.ino` and CI dependencies. |

---

## 7. Hardware & Firmware ([`firmware-esp32/khkt/`](firmware-esp32/khkt/))

- **MCU:** Classic `ESP32-WROOM-32` (`min_spiffs` partition scheme required for firmware size; **NOT ESP32-S3**).
- **Pin Assignments (centralized in [`hardware_config.h`](firmware-esp32/khkt/hardware_config.h)):**
  - **Display (ST7789 240×320 SPI @ 80 MHz, rotation 0 portrait, backlight hard-wired 3.3V):** `CS=21`, `DC=19`, `RST=4`, `MOSI=23`, `SCLK=18`.
  - **Inputs (3 physical tactile buttons, `INPUT_PULLUP` active LOW):** `BTN_PLAY=14`, `BTN_NEXT=27`, `BTN_PREV=26`.
  - **Outputs:** WS2812B LED Ring (`LED_PIN=2`, `NUM_LEDS=24`, `NEO_GRB + NEO_KHZ800`), Passive/Active Buzzer (`BUZZER_PIN=32`).
  - **Sensors:** Battery voltage divider ADC on `PIN_BATTERY=34` (`12-bit`, `ADC_11db`, `x2.0` divider, piecewise Li-Ion curve `3.20V–4.20V`). **No environmental, motion, or touch sensors exist.**
  - **Reserved Expansion (`DESKFLOW_ENABLE_SDCARD=0`, `DESKFLOW_ENABLE_AUDIO=0`, `DESKFLOW_ENABLE_EXTERNAL_SPEAKER=0`):**
    - MicroSD SPI (shared VSPI): `CS=5`, `SCK=18`, `MOSI=23`, `MISO=13` (reassigned from `19` due to `TFT_DC`). See [`docs/hardware/sdcard.md`](docs/hardware/sdcard.md).
    - I2S Audio (MAX98357A mono Class-D): `BCLK=33` (reassigned from `26` due to `BTN_PREV`), `LRCLK=25`, `DOUT=22`, `AMP_EN=17` (reassigned from `21` due to `TFT_CS`). See [`docs/hardware/audio.md`](docs/hardware/audio.md) & [`docs/hardware/gpio_map.md`](docs/hardware/gpio_map.md).
- **Power & Boot:** Disables brownout detector (`WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0)`) to avoid voltage-dip resets; Wi-Fi sleep disabled (`WiFi.setSleep(false)`), TX power `17dBm`.
- **Connectivity:** Password-protected SoftAP `"DeskFlow"` (`192.168.4.1`) starts on disconnection or manual request + multi-network STA auto-connect by strongest RSSI (stored in NVS `wifi_array`).
- **Display Views:** 18 views in `VIEW_MENU_ITEMS` (long `PREV` opens View Selector; long `PLAY` cycles a subset of 11 views; long `NEXT` opens Hardware Settings menu including `"Pin ảo"` virtual battery override).
- **ESP32-S3 Unified Audio, AirPlay & MicroSD (`firmware-esp32/deskflow_s3/`):** `ESP32-S3-WROOM-1-N16R8` (`IO35/36/37` reserved for Octal PSRAM, `IO19/20` native USB, MAX98357A `BCLK=21`, `LRCLK=40`, `DIN=41`, `AMP_EN=18`, `I2S0`, TTP223 `GPIO4/5/6`). Unified `AudioManager` + `audio_output.h` routes UI feedback, Morse, MIDI, alarms (stream preemption), startup chime, experimental AirPlay 1 (RAOP/ALAC/DMAP/DACP), and MicroSD RIFF/WAV (`SdAudioPlayer`) with 4 ms anti-click ramps; `DESKFLOW_ENABLE_EXTERNAL_SPEAKER=0` retains legacy piezo buzzer fallback on both S3 and Classic.

---

## 8. Development Environment & Verified Commands

| Target | Toolchain / Requirements | Verified / CI Commands |
|---|---|---|
| **Version Sync** | Python 3 | `python3 scripts/sync_version.py [X.Y.Z]` |
| **Linux** | Python `>= 3.10`, `python3-gi`, `gir1.2-gtk-4.0`, `gir1.2-adw-1`, optional `psutil`, `rpm` & `binutils` for packaging | **Unit tests (verified locally):** `python3 -m unittest discover -s linux/tests -v` (22 passed, 1 skipped due to missing `aiohttp`)<br>**Self-test:** `./linux/bin/deskflow --self-test`<br>**Package:** `./linux/packaging/build_packages.sh [VERSION]` |
| **Android** | JDK 17, Android SDK (compileSdk 35) | **CI Build:** `cd android-app && ./gradlew assembleDebug --no-daemon`<br>**Tests (from README):** `./gradlew testDebugUnitTest assembleDebug` *(not run locally)* |
| **Windows** | .NET 8 SDK (`8.0.100`), Windows App SDK 1.5, Inno Setup 6 (on Windows) | **CI Publish:** `msbuild win\DeskFlow\DeskFlow.csproj -restore -t:Publish -p:Configuration=Release -p:Platform=x64 -p:RuntimeIdentifier=win-x64 -p:SelfContained=true -p:PublishDir=...`<br>**Tests:** `dotnet test win/Tests/DeskFlow.Tests.csproj -c Release` *(not run locally; no `dotnet`)* |
| **macOS** | macOS 13+, Swift 5.9 / Xcode Command Line Tools | **Self-test / Unit:** `swift test` or `DeskFlow --run-tests` / `--self-test`<br>**Package & Verify:** `./macos/scripts/build_macos_dmg.sh [VERSION]` & `./macos/scripts/verify_macos_bundle.sh` *(not run locally)* |
| **ESP32 (Classic & S3)** | `arduino-cli` + `esp32:esp32` core + 5 libs (`Adafruit GFX Library`, `Adafruit ST7735 and ST7789 Library`, `Adafruit NeoPixel`, `PubSubClient`, `ArduinoJson`) | **Classic:** `./firmware-esp32/scripts/build_classic.sh` (`esp32:esp32:esp32:PartitionScheme=min_spiffs`)<br>**ESP32-S3:** `./firmware-esp32/scripts/build_s3.sh` (`esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,...`) *(not run locally — no `arduino-cli`)* |

---

## 9. Important Technical Constraints & Security

- **API Contract Drift:** `shared/api-contracts/openapi.yaml` and `mqtt-contracts.json` do not reflect all live endpoints/topics. **Always inspect actual client code (`FocusApiService.kt`, `DeskFlowApiClient.cs`, `api_client.py`, `DeskFlowApiClient.swift`) and `khkt.ino` before changing contracts.**
- **Token Storage Asymmetry:** Android uses `EncryptedSharedPreferences`; Linux (`settings.json` `chmod 0600`), Windows (`settings.json`), and macOS (`UserDefaults`) store `device_token` in plaintext. Never log `device_token` or `Authorization` headers.
- **ESP32 Security Gaps:** Pair-code and screenshot HTTPS paths still require the transport constraints documented in source; review the unauthenticated local portal/system-control surface and `deskflow/system/restart` authorization before production deployment. Signed OTA itself uses the pinned HTTPS origin, built-in CA bundle, redirect rejection, ECDSA P-256 verification, and monotonic security floors.
- **Platform Focus Lock Limits:**
  - Linux Wayland compositors intentionally block `_NET_WM_STATE_ABOVE`; only X11 gets always-on-top.
  - Windows `AppWindow` pins Windows App SDK 1.5 (`IsClosable` is 1.6+, so `Closing` event cancellation is required).
  - Android overlay requires explicit `SYSTEM_ALERT_WINDOW` user grant.
- **Polling Overhead:** Desktop clients poll `/api/app/control/telemetry`, `/api/app/control/status`, and `/api/app/spotify/status` every `1s` on the main timer loop.

---

## 10. Current Project Status

- **Stable:** Core REST pairing, Focus Lock policies (with unit tests on all 5 native client platforms), Notes/Countdowns authoritative CRUD, Clock Style Studio (7 styles), Morse Code bidirectional converter, TKB/Weather/Calendar/Spotify integrations, optional Donate / Support DeskFlow section inside Settings across all 6 platforms (Android, iOS, Web, macOS, Windows, Linux — backed by server-authoritative `/api/donations*` + VietQR proxy with regression tests), hardware-aware ESP32 OTA telemetry (`mcu`, `chip_id`, `fw_variant`, `external_speaker`, `airplay`, `ota_slot_bytes`) matching backend variant verification, local HTTP/mDNS recovery and Wi-Fi QR host tests, and CI release pipelines for all targets.
- **Incomplete / Needs Refactoring:**
  - `khkt.ino` is a 5,341-line monolith with a stray [`khkt.ino.pre_validation_backup`](firmware-esp32/khkt/khkt.ino.pre_validation_backup) and blocking `delay()` calls in `v24_views.h`.
  - `shared/api-contracts/` and root/platform READMEs remain out of sync with the v4.0.8 feature set.
  - Cross-platform feature gap: Android has Web-parity v2.2/v2.3 features (AI Copilot, Morning Briefing, OTA manager, Boot Logo, Arcade launcher, Screenshot capture, Melody library) that desktop clients lack.
  - `DeviceSyncV24Helper.kt`, Linux `updater.py`, and Windows `CheckForUpdatesAsync()` are unwired; Windows `CheckForUpdatesAsync()` hardcodes `"2.4.0"`.

---

## 11. AI Context Rules

1. **Read `MEMORY.md` and `AGENTS.md` first** before proposing architectural or contract changes.
2. **Verify against source code, not docs:** Treat `README.md`, `CHANGELOG.md`, and `shared/api-contracts/` as potentially stale until verified in source.
3. **Preserve backend contract compatibility:** Never rename or reshape REST endpoints/JSON fields without checking all 4 client apps and `khkt.ino`.
4. **Respect platform parity boundaries:** Never claim a feature exists across all platforms unless verified in each platform's source.
5. **Do not invent APIs or secrets:** Only reference endpoints, fields, and hardware pins verified in source.
6. **Keep changes incremental and testable:** Update pure-logic test suites (`FocusLockPolicy`, `ScheduledDarkModeEvaluator`, `MorseCodeConverter`, API contract mocks) alongside client changes.
