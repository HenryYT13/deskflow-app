<p align="center">
  <img src="shared/assets/deskflow-icon.svg" alt="DeskFlow Icon" width="72" />
</p>

<h1 align="center">DeskFlow</h1>

<p align="center">
  Cross-platform focus and desk-station ecosystem (v2.4.11) pairing ESP32 hardware stations with native Android, Windows, Linux, and macOS apps.
</p>

> **Rev 3.0 PCB Readiness: `NO-GO` for Fabrication** — Automated CAD, DFM, and KiCad checks pass on `revision 37`, but release is held pending independent electrical engineering sign-off (Kerem), physical peripheral pinout measurement (`J2–J7`), enclosure Z-height redesign, and manual Cuprio web CPL export.

---

## 1. Overview

**DeskFlow** reduces study and work distractions through backend-enforced **Focus Mode** sessions that stay locked until a server-verified arithmetic challenge is solved or the timer expires, while surfacing schedules, reminders, and telemetry on a dedicated physical desk station.

### Core Features
- **Anti-Bypass Focus Locking:** Native lock enforcement on Android (`SYSTEM_ALERT_WINDOW` + foreground service), Windows (`TopMost` + close block), Linux (close/quit block + X11 always-on-top), macOS (`.floating` + shortcut blocking), and ESP32 focus display.
- **Synchronized Productivity:** Backend-authoritative sticky notes, exam countdowns, persistent alarms (with math dismissal), dual-day timetables (TKB), Google Calendar, weather/AQI, AI quotes, and Spotify playback/lyrics.
- **Desk Station Hardware (`ST7789 240×320`):** 18 display views, 7 clock styles, `24× WS2812B` RGB ring, buzzer chimes / Morse studio / MIDI playback, 3 physical or capacitive inputs, battery voltage ADC, local Wi-Fi portal (`:80`), and 10 mini-games.
- **Device Pairing & Telemetry:** Code/QR pairing across devices (`1s` CPU/RAM/battery polling on desktops; battery/RSSI telemetry from ESP32).

*Repository scope:* This repository contains the **4 native client apps**, **ESP32 Classic & ESP32-S3 firmware**, and **custom KiCad PCB designs**. The central REST/MQTT backend (`https://df.api.thetechdude.io.vn`) and browser extension are maintained outside this repository.

---

## 2. System Architecture

```mermaid
flowchart LR
    subgraph Hardware["Desk Hardware Station"]
        ESP["ESP32 Classic / S3\nST7789 + 24x WS2812B + Buzzer"]
        PORTAL["Local Web Portal\n192.168.4.1 / LAN"]
    end

    subgraph Clients["Native Client Apps"]
        MOB["Mobile App\nAndroid (Kotlin / Compose)"]
        DESK["Desktop Apps\nWindows / Linux / macOS"]
    end

    subgraph External["External Infrastructure"]
        API["DeskFlow Backend\nREST API + MQTT Broker"]
        EXT["Browser Extension\nExternal Web Focus Client"]
    end

    MOB -->|"HTTPS REST + Bearer Token"| API
    DESK -->|"HTTPS REST (1s telemetry poll)"| API
    EXT -->|"HTTPS REST (Focus sync)"| API
    API <-->|"MQTT Pub/Sub (TCP 1883)"| ESP
    ESP -->|"HTTPS Pair / OTA / Screenshot"| API
    PORTAL <-->|"SoftAP / LAN Wi-Fi"| ESP
```

- **Backend-Authoritative State:** Focus sessions, notes, countdowns, alarms, and pairing state are owned by the backend; HTTP `200` payloads are treated as truth, and `401` clears local auth tokens.
- **Real-Time Hardware Sync:** ESP32 stations subscribe to MQTT topics (`PubSubClient`) and serve a local setup/control web UI over Wi-Fi/SoftAP.
- **Unified Versioning:** [`VERSION`](VERSION) (`2.4.11`) is propagated across clients and firmware via [`scripts/sync_version.py`](scripts/sync_version.py).

---

## 3. Current Development Status

| Area | Status | Verified Facts & Scope Notes |
| :--- | :--- | :--- |
| **Android, Windows, Linux, macOS Clients** | **Completed (Core)** | Pairing, Focus Lock, Notes/Countdowns, Alarms, Clock Styles, LED/Morse/Melody, TKB/Calendar/Weather/Spotify, Telemetry, and bank-transfer donation flow implemented. Android includes additional web-parity tools (AI Copilot, OTA trigger, Boot Logo, Screenshot capture, Melody library) not present on desktop clients. |
| **ESP32 Classic Firmware (`firmware-esp32/khkt/`)** | **Completed (Core)** | Production `ESP32-WROOM-32` (`min_spiffs`) station firmware. Optional MicroSD (`DESKFLOW_ENABLE_SDCARD=0`) and I2S audio (`DESKFLOW_ENABLE_AUDIO=0`) drivers are disabled by default and hardware-dependent. |
| **ESP32-S3 Firmware (`firmware-esp32/deskflow_s3/`)** | **In Progress (Untested on Silicon)** | Dedicated `ESP32-S3-WROOM-1-N16R8` target with PSRAM double-buffered display (`S3DisplayManager`) and `DESKFLOW_CUSTOM_PCB_REV2_1=1` (`GPIO4/5/6` TTP223 touch, `GPIO38` `PWR_FAIL_N`). Not yet validated on physical S3 hardware. |
| **DeskFlow Rev 3.0 Mainboard PCB (`hardware/deskflow-rev3/`)** | **Blocked (`NO-GO` for Fab)** | Design-complete `revision 37` baseline passes all automated CAD, DFM, and KiCad checks, but fabrication is held on P0 engineering safety sign-off, physical `J2–J7` pinout verification, enclosure Z-height fix, and manual Cuprio CPL export. |
| **Known Non-Implemented / Unwired Items** | **Not Implemented / Partial** | No `DHT11`/`DHT22` sensor support, no BLE app service, no full WAV/MP3 streaming. `DeviceSyncV24Helper` (Android) and desktop self-update checkers remain unwired; ESP32 HTTPS currently uses `WiFiClientSecure.setInsecure()` and plaintext MQTT. |

---

## 4. DeskFlow Rev 3.0 PCB

- **Board Identity & Stackup (Verified):** Existing Cuprio Connect board `3f88a833-6bbf-4639-8590-7c587f87fdb3` (`3F88A8`), **`revision 37`**. `94.0 × 70.0 × 1.6 mm`, 4-layer (`Top / In1 GND / In2 3V3_MCU / Bottom`), Green HASL, single-sided Top SMT (`113` factory SMT + `2` DNP local `3.0 V 3.3 F` supercapacitors = `115` parts), `ESP32-S3-WROOM-1U-N16R8` (`C3013946`), `J3` preserved as `1×5`, mandatory 1S2P brownout backup (`U7`, `U8`, `U4`, `U5`).

| Dimension | Verified Result / Estimate | Status |
| :--- | :--- | :---: |
| **Automated CAD & Routing (`rev 37`)** | `270/270` routed (`0` opens), `0` Cuprio blockers, `USB_DP_MCU / USB_DM_MCU` `Z_diff = 93 Ω` (`1.34 mm` skew), `0` JLCPCB DFM findings (`PASS`). | **Verified (`PASS`)** |
| **Local KiCad Verification** | Verified with `kicad-cli 9.0.2` (Debian) & `10.0.8` (handover): `ERC=0 \| DRC=0 \| Unconnected=0 \| Parity=0` with all 5 courtyard checks enabled, `J1` NPTH holes intact, `SC1/SC2` DNP synced. | **Verified (`PASS`)** |
| **Firmware GPIO Parity** | 100% pin-for-pin match between live `rev 37` schematic and [`s3_hardware_config.h`](firmware-esp32/deskflow_s3/s3_hardware_config.h). | **Verified (`PASS`)** |
| **Manufacturing Readiness** | **STRICT `NO-GO` HOLD** — no fabrication sign-off, order, or payment submitted. | **Blocked (`NO-GO`)** |
| **Estimated JLCPCB Cost** *(5 bare / 2 assembled, Green Econ. PCBA)* | **Estimate (not a final cart quote):** `$90.45` live `connect_cost` (Dec 2026; `$26.57` parts incl. MOQ/attrition, `$46.05` = `15 × $3.07` Extended) vs. `$84.01` earlier manual baseline; `5` assembled = `$122.54` (`$24.51`/board). Excludes shipping, duties/tax, and local `SC1`/`SC2`. Verified zero-compromise `U8 → CJ431` (`C3113`, Basic) saves `$3.05`. | **Estimate** |
| **Pending Power-Switch Upgrade** | Proposed **`SW4` (BAT) + `SW5` (MASTER Mode B)** (`+$4.50` est.) is **not implemented** on `rev 37`; held pending independent electrical engineering sign-off. | **Pending Decision** |

### Remaining Blockers (Rev 3.0)
1. **P0 — Independent Electrical Safety Sign-Off (Kerem):** Must resolve `E1–E4` (`R13–R15` `66 Ω` series supercap charge equilibrium `~2.55–2.65 V`, `U8 TL431` bare-board stability with DNP `SC1`/`SC2`, `U5.MODE` on `5V_SYS`), `T1–T3` (`J9` `2.0 A` rating vs. `F1` `3.0 A` / `~3.6 A` peak boost, single `Q1` SOT-23 peak thermals, `VBUS_RAW` `0.3 mm` neck), and Mode B (`SW4`/`SW5`). See [`ENGINEERING_REVIEW_KEREM.md`](hardware/deskflow-rev3/reports/ENGINEERING_REVIEW_KEREM.md).
2. **P0 — Physical Breakout Pinout Verification (`J2–J7`):** Actual ST7789, TTP223, MicroSD, MAX98357A, WS2812B, and buzzer breakout modules have not yet been bench-measured against the schematic.
3. **P1 — Enclosure Mechanical Clearance (`FAIL` in Audit):** Baseline `18.5 mm` Case Studio shell (`9.5 mm` ceiling) leaves only `1.0 mm` over `J2–J8` headers and collides with mated plugs and upright `20.5 mm` `SC1`/`SC2` supercapacitors (requires `>= 22–24 mm` internal Z headroom, or `>= 16 mm` with `SC1`/`SC2` laid flat).
4. **P2 — Official Cuprio Web Export & Stock Watch:** Cuprio MCP cannot download export archives; the owner must manually download JLCPCB-calibrated `CPL.csv` + Gerbers/BOM at release, verify every polarized part in JLCPCB's 3D SMT preview, and check low-stock headers (`C55218897` at `415` pcs).

---

## 5. Next Steps

1. **[P0 — Blocker] Close Kerem's Electrical Engineering Review:** Collect the completed `PASS` / `FAIL` / `REDLINE` response table in [`ENGINEERING_REVIEW_KEREM.md`](hardware/deskflow-rev3/reports/ENGINEERING_REVIEW_KEREM.md).
2. **[P0 — Blocker] Bench-Verify `J2–J7` Module Pinouts:** Measure Pin 1 → N and buzzer polarity on all 6 physical breakout modules against [`FIRMWARE_COMPATIBILITY.md`](hardware/deskflow-rev3/FIRMWARE_COMPATIBILITY.md).
3. **[P1] Apply Approved Updates on Cuprio Board `3F88A8`:** Archive `rev 37`, implement only Kerem-approved electrical/Mode B changes, any `J2–J7` pin corrections, and approved cost drops (e.g., `CJ431` `C3113`), then re-route and re-run Cuprio + KiCad verification.
4. **[P1] Update Production Enclosure CAD:** Increase internal Z headroom (`>= 22–24 mm` upright `SC1`/`SC2` or `>= 16 mm` flat), preserve `~8 mm` U.FL coax bend clearance, and add switch cutouts if Mode B is approved.
5. **[P2] Final Release Export & Live JLCPCB Quote Check:** Manually download Cuprio web `Gerbers`/`BOM`/`CPL`/`DNP`, run [`fix_and_verify_kicad.py`](hardware/deskflow-rev3/scripts/fix_and_verify_kicad.py), inspect JLCPCB 3D placement and live cart pricing, and obtain explicit owner authorization before ordering.
6. **[Post-Fab] Physical ESP32-S3 Bring-Up & Security Hardening:** Bench-test Rev 3.0 silicon, shared SPI TFT+SD, I2S audio, and replace `WiFiClientSecure.setInsecure()` / plaintext MQTT with TLS + authentication.

---

## 6. Quick Start

### Client Applications

| Platform | Build / Run | Tests & Packaging |
| :--- | :--- | :--- |
| **Android** | `cd android-app && ./gradlew assembleDebug` | `./gradlew testDebugUnitTest assembleDebug` |
| **Linux** | `./linux/bin/deskflow` | `python3 -m unittest discover -s linux/tests -v` · `./linux/packaging/build_packages.sh` |
| **Windows** | `powershell -ExecutionPolicy Bypass -File .\win\scripts\build_windows.ps1` | `dotnet test win/Tests/DeskFlow.Tests.csproj -c Release` |
| **macOS** | `cd macos && swift build -c release` | `swift test` · `./macos/scripts/build_macos_dmg.sh` |

### ESP32 Firmware (`arduino-cli`) & PCB Verification

```bash
# 1. Install ESP32 core and required libraries
arduino-cli core install esp32:esp32
arduino-cli lib install "Adafruit GFX Library" "Adafruit ST7735 and ST7789 Library" "Adafruit NeoPixel" "PubSubClient" "ArduinoJson"

# 2. Build ESP32 Classic (ESP32-WROOM-32, min_spiffs)
./firmware-esp32/scripts/build_classic.sh

# 3. Build ESP32-S3 (N16R8; add -DDESKFLOW_CUSTOM_PCB_REV2_1=1 for Rev 3.0 hardware)
./firmware-esp32/scripts/build_s3.sh

# 4. Run read-only KiCad ERC/DRC/Parity verification for DeskFlow Rev 3.0
python3 hardware/deskflow-rev3/scripts/verify_kicad.py

# 5. Synchronize VERSION across clients and firmware after bumping VERSION
python3 scripts/sync_version.py
```

---

## 7. Documentation

### DeskFlow Rev 3.0 PCB Engineering & Handover
- [Master Handover (`HANDOVER.md`)](hardware/deskflow-rev3/HANDOVER.md) · [Requirements (`REQUIREMENTS.md`)](hardware/deskflow-rev3/REQUIREMENTS.md) · [Current Status (`CURRENT_STATUS.md`)](hardware/deskflow-rev3/CURRENT_STATUS.md)
- [Engineering Review Package for Kerem (`ENGINEERING_REVIEW_KEREM.md`)](hardware/deskflow-rev3/reports/ENGINEERING_REVIEW_KEREM.md)
- [Pre-Production Audit (`PRE_PRODUCTION_AUDIT_REV37.md`)](hardware/deskflow-rev3/reports/PRE_PRODUCTION_AUDIT_REV37.md)
- [Factory-SMT Cost Optimization Study (`COST_OPTIMIZATION_STUDY_REV37.md`)](hardware/deskflow-rev3/reports/COST_OPTIMIZATION_STUDY_REV37.md) · [Cost Analysis (`COST_ANALYSIS.md`)](hardware/deskflow-rev3/COST_ANALYSIS.md)
- [Bill of Materials (`BOM.md`)](hardware/deskflow-rev3/BOM.md) · [Design Decisions (`DESIGN_DECISIONS.md`)](hardware/deskflow-rev3/DESIGN_DECISIONS.md) · [Known Issues (`KNOWN_ISSUES.md`)](hardware/deskflow-rev3/KNOWN_ISSUES.md)
- [Firmware GPIO Compatibility (`FIRMWARE_COMPATIBILITY.md`)](hardware/deskflow-rev3/FIRMWARE_COMPATIBILITY.md) · [Next Steps (`NEXT_STEPS.md`)](hardware/deskflow-rev3/NEXT_STEPS.md)
- [Cuprio MCP Guide (`CUPRIO_MCP_GUIDE.md`)](hardware/deskflow-rev3/CUPRIO_MCP_GUIDE.md) · [Export Limitations (`EXPORT_LIMITATIONS.md`)](hardware/deskflow-rev3/exports/EXPORT_LIMITATIONS.md) · [Linux Migration Guide (`MIGRATION_GUIDE.md`)](hardware/deskflow-rev3/MIGRATION_GUIDE.md)

### Hardware, Firmware & Platform Guides
- [Hardware & Wiring Index (`docs/hardware/README.md`)](docs/hardware/README.md) · [ESP32 Classic Wiring](docs/hardware/esp32-classic/wiring.md) · [ESP32-S3 Wiring](docs/hardware/esp32-s3/wiring.md) · [MicroSD](docs/hardware/sdcard.md) · [I2S Audio](docs/hardware/audio.md)
- [Rev 2.0/2.1 Main Controller (`hardware/deskflow-controller/`)](hardware/deskflow-controller/) · [Capacitive Touch Panel (`hardware/deskflow-touch-panel/`)](hardware/deskflow-touch-panel/)
- [ESP32 Firmware README](firmware-esp32/README.md) · [Android](android-app/README.md) · [Windows](win/README.md) · [Linux](linux/README.md) · [macOS](macos/README.md) · [macOS Install Guide](docs/MACOS_INSTALL.md)
- [Architecture Memory (`MEMORY.md`)](MEMORY.md) · [Agent Operational Manual (`AGENTS.md`)](AGENTS.md) · [Changelog (`CHANGELOG.md`)](CHANGELOG.md)
