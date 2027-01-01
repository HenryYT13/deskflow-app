<p align="center">
  <img src="shared/assets/deskflow-icon.svg" alt="DeskFlow Icon" width="84" />
</p>

# DeskFlow

**Cross-platform study & focus companion ecosystem combining dedicated ESP32 hardware stations with native Android, Windows, Linux, and macOS clients.**

![Version](https://img.shields.io/badge/version-4.0.8-0ea5e9)
![ESP32 Classic](https://img.shields.io/badge/hardware-ESP32--WROOM--32%20(Core%20Verified%20%7C%20Exp.%20Untested)-0284c7)
![ESP32-S3](https://img.shields.io/badge/hardware-ESP32--S3%20N16R8%20(Proposed%20%2F%20Untested)-d97706)
![Clients](https://img.shields.io/badge/clients-Android%20%7C%20Windows%20%7C%20Linux%20%7C%20macOS-6366f1)

DeskFlow synchronizes backend-enforced Focus Mode sessions (with math-challenge unlock verification), alarms, sticky notes, exam countdowns, timetables, calendar events, weather, Spotify playback/lyrics, and PC telemetry across a physical ESP32 desk station and desktop/mobile apps.

---

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Supported Hardware](#supported-hardware)
  - [DeskFlow ESP32 Classic (`ESP32-WROOM-32`)](#deskflow-esp32-classic-esp32-wroom-32)
  - [DeskFlow ESP32-S3 (`ESP32-S3-WROOM-1-N16R8`)](#deskflow-esp32-s3-esp32-s3-wroom-1-n16r8)
  - [Companion Client Applications](#companion-client-applications)
- [Hardware Architecture](#hardware-architecture)
- [GPIO Pin Mapping](#gpio-pin-mapping)
- [Wiring Diagrams](#wiring-diagrams)
- [Memory Architecture](#memory-architecture)
- [Software Architecture](#software-architecture)
- [Build Instructions](#build-instructions)
- [Configuration](#configuration)
- [MicroSD Setup](#microsd-setup)
- [Audio Setup](#audio-setup)
- [Troubleshooting](#troubleshooting)
- [Development](#development)
- [Roadmap](#roadmap)

---

## Overview

- **What DeskFlow is:** A multi-device desk productivity system pairing custom Arduino C++ ESP32 station firmware with native client applications (`Kotlin/Compose` Android, `C#/WinUI 3` Windows, `Python/GTK4` Linux, `SwiftUI` macOS), coordinated through a central backend API (`https://df.api.thetechdude.io.vn`) and MQTT broker.
- **Purpose:** Minimize study/work distractions through server-verified Focus Mode locks while providing a dedicated physical desk display (`ST7789 240×320`), ambient `24× WS2812B` lighting ring, tactile controls, audio alerts, and schedule/telemetry views.
- **Project Goals:**
  - Keep **DeskFlow ESP32 Classic** (`ESP32-WROOM-32`) completely stable for existing station builds.
  - Develop **DeskFlow ESP32-S3** (`ESP32-S3 N16R8`) as a **separate** next-generation hardware/firmware target leveraging `16 MB` Flash and `8 MB` Octal PSRAM for flicker-free double-buffered UI, single-pass screenshots, large JSON parsing, audio ring staging, and future hardware expansion.

---

## Features

Status labels below distinguish **implemented source code** (`Implemented` in existing apps & Classic firmware) from **code written without physical hardware validation** (`Untested`), **external add-ons** (`Hardware-dependent`, disabled by default), and **reserved APIs** (`Planned`). Note that on this host, `arduino-cli` firmware builds did not run.

### Core Functionality
- **Focus Mode & Anti-Bypass Lock:** **Implemented** across Android (`SYSTEM_ALERT_WINDOW` + foreground service), Windows (`TopMost` + close block), Linux (`close-request`/`quit` block + X11 `_NET_WM_STATE_ABOVE`), macOS (`.floating` + `⌘Q/W/M/H` intercept), and ESP32 focus display (`khkt.ino` / `deskflow_s3.ino`).
- **Code & QR Pairing + Device Management:** **Implemented** (REST pairing + QR approval flow + Station Menu item 10 QR view).
- **Notes, Exam Countdowns, Alarms & Math Unlock Challenges:** **Implemented** (authoritative backend sync + ESP32 NVS persistence).
- **Timetable (TKB), Google Calendar, Weather, AI Quotes & Spotify Mirror:** **Implemented** (desktops/Android/ESP32; Spotify lyrics & vinyl view on station).
- **PC & Station Telemetry:** **Implemented** (`1s` CPU/RAM/battery polling on desktops; ADC battery & Wi-Fi RSSI reporting on ESP32).

### Display & UI (`ST7789 240×320`)
- **18 Station Display Views & 7 Clock Styles:** **Implemented** (`digital_classic`, `digital_minimal`, `digital_neon`, `analog`, `flip`, `binary`, `word`, Arcade hub with 10 mini-games, Lunar/Stopwatch/Formulas, VI/EN `vn_font.h` rendering).
- **PSRAM Offscreen & Differential Double Buffering (`S3DisplayManager`):** **Implemented (ESP32-S3 Only) · Untested on Physical Hardware** (`150 KiB` front + `150 KiB` shadow canvas in PSRAM + `7.5 KiB` internal SRAM DMA bounce buffer; host-verified only).
- **Single-Pass PSRAM Screenshot Capture:** **Implemented (ESP32-S3 Only) · Untested on Physical Hardware** (Classic uses 8-pass `40`-line heap strips in `extra_views.h`).
- **Touchscreen UI & PWM Screen Dimming:** **Planned / Hardware-dependent** (Classic ST7789 backlight is fixed at `3.3 V`; S3 reserves `GPIO8`/`9`/`42` for future I2C touch — or `GPIO8`/`9` I2C polling — and `GPIO2` for optional `TFT_BLK` PWM, with no touch driver implemented yet).

### Connectivity
- **Simultaneous `WIFI_AP_STA` + Local HTTP Portal (`:80`) + MQTT (`PubSubClient`):** **Implemented** (SoftAP `DeskFlow-Station` `192.168.4.1`, `/api/status`, `/api/logs`, `/api/memory` on S3).
- **HTTPS OTA, Pair-Code & Screenshot Upload (`WiFiClientSecure`):** **Implemented with signed OTA verification** for OTA manifests/images; pair-code and screenshot paths retain their separately documented transport constraints.
- **BLE Features:** **Planned** (hardware radio exists on Classic and BLE 5 on S3; no BLE application service is implemented).

### Hardware Peripherals
- **`24× WS2812B` RGB LED Ring, 3 Tactile Buttons, Buzzer, Battery Divider ADC:** **Implemented** on Classic (`khkt.ino`), **Ported / Untested** on S3 (`deskflow_s3.ino`).
- **`DHT11` / `DHT22` Temperature & Humidity Sensor:** **Not Implemented** *(previously listed in stale docs; absent from all firmware and CI library dependencies)*.

### Audio
- **Passive/Active Buzzer Chimes, Morse Studio & Monophonic MIDI (`alarm_tune`, `melody.h`):** **Implemented** on Classic (`GPIO32`), **Ported / Untested** on S3 (`GPIO17`).
- **I2S Class-D Audio Output (`I2sAudioDriver`, `AudioManager` for `MAX98357A`):** **Hardware-dependent / Reservation Only · Untested on Physical Hardware** (disabled by default via `DESKFLOW_ENABLE_AUDIO=0` / `DESKFLOW_ENABLE_EXTERNAL_SPEAKER=0`; includes `256 KiB` PSRAM ring staging on S3).
- **Full MP3 / WAV Music Player & Streaming Services:** **Planned / Not Implemented** (abstraction hooks only).

### Storage
- **SPI MicroSD Driver & Storage Manager (`SdCardDriver`, `StorageManager`):** **Hardware-dependent / Reservation Only · Untested on Physical Hardware** (disabled by default via `DESKFLOW_ENABLE_SDCARD=0`; creates `/deskflow/{audio,music,logs,cache,offline}` when mounted; includes `64 KiB` PSRAM staging cache on S3).
- **Full On-Device File Manager:** **Planned / Not Implemented**.

### Experimental / Unimplemented / Partially Implemented Features
- **Phone Battery & Incoming Call Sync (`v24_views.h` / `DeviceSyncV24Helper.kt`):** **Partially implemented** (firmware views exist; Android helper has no active callers).
- **Auto-Update Checkers:** **Partially implemented** on desktop clients (unwired in Linux/Windows UI).
- **Scalable External PSRAM Region (`MemoryRegion::ExternalPsram`):** **Planned / Reservation API Only** (`MemoryManager` abstracts `> 8 MB` boards for future custom `16 MB` / `32 MB` PCBs).

---

## Supported Hardware

### DeskFlow ESP32 Classic (`ESP32-WROOM-32`)

- **Target Board:** Standard **ESP32 NodeMCU / DevKit** (`ESP32-WROOM-32`, Dual-Core LX6 @ `240 MHz`, `4 MB` Flash, **no PSRAM**).
- **Firmware & Header:** [`firmware-esp32/khkt/khkt.ino`](firmware-esp32/khkt/khkt.ino) · [`firmware-esp32/khkt/hardware_config.h`](firmware-esp32/khkt/hardware_config.h).
- **Memory Constraints:** `~520 KB` internal SRAM (`~160–220 KB` typical free heap during Wi-Fi + SoftAP + MQTT operation); requires `PartitionScheme=min_spiffs` to fit firmware alongside OTA.
- **Compatible Peripherals:** `ST7789` `240×320` SPI display (`80 MHz` default, `40 MHz` with SD), `24× WS2812B` LED ring (`GPIO2`), `3×` tactile buttons (`14/27/26`), buzzer (`32`), `2:1` Li-Ion divider (`GPIO34`), optional SPI MicroSD (`CS=5`, `MISO=13`), optional `MAX98357A` I2S amp + `4 Ω` speaker (`33/25/22/17`).
- **Status:** Preserved completely intact as the primary production board target; physical core peripherals verified in station firmware, optional SD/I2S extensions pending physical bench verification.

### DeskFlow ESP32-S3 (`ESP32-S3-WROOM-1-N16R8`)

> **Important:** `DeskFlow ESP32-S3` is a **separate hardware/firmware target** and **does NOT replace Classic ESP32**. Its dedicated pinout is **PROPOSED / NOT HARDWARE-VALIDATED** on physical silicon yet. Because no board photo was attached and `ESP32-S3 N16R8` clones differ across revisions (e.g., onboard RGB LED on `GPIO48` vs `GPIO38`, single vs. dual USB-C `USB`/`UART` ports, VBUS diode presence), verify your specific DevKit silkscreen before wiring.

- **Target Board:** **ESP32-S3 N16R8 Dev Board** (`ESP32-S3-WROOM-1-N16R8` / `ESP32-S3R8` SoC, Dual-Core LX7 @ `240 MHz`).
- **Memory:** **`16 MB` Quad-SPI Flash** + **`8 MB` In-Package Octal SPI (`OPI`) PSRAM** (`PSRAM=opi`) + `512 KB` internal SRAM.
- **USB Capabilities:** Native Full-Speed USB-C PHY (`GPIO19` D-, `GPIO20` D+; `USBMode=hwcdc,CDCOnBoot=cdc`) plus hardware `UART0` (`GPIO43`/`GPIO44` bridge on dual-USB DevKits).
- **Firmware & Header:** [`firmware-esp32/deskflow_s3/deskflow_s3.ino`](firmware-esp32/deskflow_s3/deskflow_s3.ino) · [`firmware-esp32/deskflow_s3/s3_hardware_config.h`](firmware-esp32/deskflow_s3/s3_hardware_config.h).
- **RAM Expansion Findings:** N16R8's `8 MB` PSRAM die sits inside the `ESP32-S3R8` package on the sole `SPICS1` bus and cannot be expanded via add-on chips on the dev board. Future PCBs needing more RAM must upgrade to `ESP32-S3-WROOM-2-N32R16V` (`16 MB` OPI PSRAM) or a bare `ESP32-S3` SoC + external `APS25608N` (`~28–31 MB` mapped PSRAM). See [`docs/hardware/esp32_s3_ram_expansion.md`](docs/hardware/esp32_s3_ram_expansion.md).

### Companion Client Applications

| Platform | Stack | Path | Notes |
|---|---|---|---|
| **Android** | Kotlin + Jetpack Compose + Material 3 (`minSdk 26`, `targetSdk 35`) | [`android-app/`](android-app/) | QR scanner/approver, `SYSTEM_ALERT_WINDOW` Focus overlay, 7 widgets, Quick Settings tiles, web-parity tools |
| **Windows** | C# `.NET 8` + WinUI 3 (`WindowsAppSDK 1.5`) | [`win/`](win/) | Self-contained `x64`/`ARM64` EXE + Inno Setup installer; crash logs in `%LOCALAPPDATA%\DeskFlow\crash.log` |
| **Linux** | Python `>= 3.10` + GTK4 + Libadwaita | [`linux/`](linux/) | `.deb`, `.rpm`, `.AppImage`, `.tar.gz`; `0600` config in `~/.config/deskflow/settings.json` |
| **macOS** | Swift `5.9` + SwiftUI + AppKit (`macOS 13+`) | [`macos/`](macos/) | `MenuBarExtra`, DMG/ZIP packager; see [macOS Install Guide](docs/MACOS_INSTALL.md) |

Precompiled desktop/mobile/firmware artifacts are published on [GitHub Releases](https://github.com/HenryYT13/deskflow-app/releases).

---

## Hardware Architecture

```mermaid
flowchart TB
    subgraph PWR["Power Subsystem"]
        USB5V["5V USB / Dedicated 5V Adapter (>=2A)"]
        LDO33["3.3V Regulator (MCU / TFT / MicroSD)"]
        BAT["Li-Ion Battery + 2:1 Divider"]
        USB5V --> LDO33
    end

    subgraph MCU["MCU Target (Separate Builds)"]
        CL["ESP32 Classic (khkt.ino)\nESP32-WROOM-32 | 4MB Flash | 0 PSRAM"]
        S3["ESP32-S3 (deskflow_s3.ino)\nN16R8 | 16MB Flash | 8MB OPI PSRAM"]
    end

    subgraph BUS["Buses & Peripherals"]
        TFT["ST7789 240x320 TFT\n(Shared VSPI/FSPI)"]
        SD["MicroSD Slot (FAT32)\n(DESKFLOW_ENABLE_SDCARD)"]
        UI["3x Tactile Buttons\n24x WS2812B LED Ring\nBuzzer"]
        AMP["MAX98357A Class-D Amp\n+ 4-Ohm Mono Speaker\n(DESKFLOW_ENABLE_AUDIO)"]
    end

    PWR --> MCU
    USB5V -->|"5V + 470uF/100nF"| AMP
    USB5V -->|"5V"| UI
    LDO33 -->|"3.3V"| TFT
    LDO33 -->|"3.3V + 10uF/100nF"| SD
    BAT -->|"ADC1 Only"| MCU
    MCU <-->|"SPI + CS"| TFT
    MCU <-->|"Shared SPI + CS"| SD
    MCU <--> UI
    MCU -->|"I2S + AMP_EN (100k PD)"| AMP
```

- **MCU:** Classic runs on `ESP32-WROOM-32`; S3 runs on `ESP32-S3-WROOM-1-N16R8`.
- **Display:** `ST7789` `240×320` IPS TFT (SPI write-only; fixed `3.3 V` backlight on Classic; optional `GPIO2` PWM backlight on S3 **only if the display breakout has an onboard backlight FET/transistor**, otherwise tie `BLK` to `3.3 V` and set `#define TFT_BLK -1`). Clocked at `80 MHz` TFT-only or `40 MHz` when sharing SPI with MicroSD.
- **Buttons:** `3` momentary tactile buttons (`PLAY`, `NEXT`, `PREV`) using internal `INPUT_PULLUP` switched to `GND`.
- **LEDs:** `24× WS2812B` RGB LED ring (`NEO_GRB + NEO_KHZ800`), powered from `5 V`.
- **Buzzer:** Active-LOW idle (`digitalWrite(BUZZER_PIN, HIGH)` in `initBuzzer()`/`stopBuzzer()`), driven with `tone()` / `noTone()`. Use a driver transistor + flyback diode if driving an inductive magnetic buzzer coil rather than a buffered module or piezo element.
- **Battery Monitoring:** **1S Li-Ion cell (`<= 4.20 V` only)** (`3.20 V – 4.20 V` piecewise curve) through a **`2:1` equal-value resistor divider** into `ADC1` (`12-bit`, `ADC_11db`, `<= 2.1 V` at pin vs `3.3 V` max). S3 moves this to `GPIO1` (`ADC1_CH0`) so Wi-Fi never blocks `ADC2`.
- **MicroSD:** 3.3 V passive MicroSD socket over shared SPI (`20 MHz` on Classic VSPI, `25 MHz` on S3 native FSPI IOMUX).
- **I2S Audio & Speaker Amplifier:** Uses `I2S_NUM_0` GPIO Matrix driving an external **`MAX98357A`** Class-D mono amplifier into a **`4 Ω` speaker**. Never wire a speaker directly to an ESP32 GPIO.
- **Power & Back-Powering Safety:** `MAX98357A VIN` and `24× WS2812B` LEDs require `5 V` (`>= 2 A` adapter recommended under combined load), never the DevKit `3.3 V` LDO, with `100 µF–470 µF + 100 nF` decoupling at the amplifier and star ground isolated from the battery ADC divider. Keep an external `5 V` LED/speaker power supply isolated from PC USB VBUS unless your DevKit has a verified VBUS blocking diode (connect common `GND` only).

---

## GPIO Pin Mapping

### DeskFlow ESP32 Classic (`ESP32-WROOM-32`)

Source: [`firmware-esp32/khkt/hardware_config.h`](firmware-esp32/khkt/hardware_config.h) & [`firmware-esp32/khkt/khkt.ino`](firmware-esp32/khkt/khkt.ino) *(Verified)*

| Peripheral | Signal | GPIO | Notes |
|---|---|---|---|
| **ST7789 TFT** | `TFT_SCLK` (`SCK`) | `GPIO18` | Shared `VSPI` clock (`80 MHz`, or `40 MHz` when `DESKFLOW_ENABLE_SDCARD=1`). |
| **ST7789 TFT** | `TFT_MOSI` (`MOSI`) | `GPIO23` | Shared `VSPI` data out. |
| **ST7789 TFT** | `TFT_CS` (`CS`) | `GPIO21` | Dedicated TFT Chip Select. |
| **ST7789 TFT** | `TFT_DC` (`D/C`) | `GPIO19` | Data / Command line. |
| **ST7789 TFT** | `TFT_RST` (`RST`) | `GPIO4` | Display hardware reset. |
| **Tactile Buttons** | `BTN_PLAY` | `GPIO14` | `INPUT_PULLUP`, active `LOW` to `GND`. |
| **Tactile Buttons** | `BTN_NEXT` | `GPIO27` | `INPUT_PULLUP`, active `LOW` to `GND`. |
| **Tactile Buttons** | `BTN_PREV` | `GPIO26` | `INPUT_PULLUP`, active `LOW` to `GND`. |
| **LED Ring (`24×`)** | `LED_PIN` | `GPIO2` | Strapping pin & DevKit LED; do not pull `HIGH` at boot. |
| **Buzzer** | `BUZZER_PIN` | `GPIO32` | Passive/active buzzer (`HIGH` idle). |
| **Battery Monitor** | `PIN_BATTERY` | `GPIO34` | `ADC1_CH6` input-only across `2:1` divider; no internal pull resistors. |
| **MicroSD *(Reserved)*** | `SD_CS_PIN` | `GPIO5` | Strapping pin (`VSPI CS0`). Needs external `10 kΩ` pull-up to `3.3 V` and NO pull-down. |
| **MicroSD *(Reserved)*** | `SD_SCK_PIN` | `GPIO18` | Shared `VSPI` clock with `TFT_SCLK`. |
| **MicroSD *(Reserved)*** | `SD_MOSI_PIN` | `GPIO23` | Shared `VSPI` MOSI with `TFT_MOSI`. |
| **MicroSD *(Reserved)*** | `SD_MISO_PIN` | `GPIO13` | Reassigned from `GPIO19` (`TFT_DC`); `10 kΩ` pull-up to `3.3 V` recommended. |
| **I2S Audio *(Reserved)*** | `I2S_BCLK_PIN` | `GPIO33` | Reassigned from `GPIO26` (`BTN_PREV`). `I2S_NUM_0` GPIO Matrix. |
| **I2S Audio *(Reserved)*** | `I2S_LRCLK_PIN` | `GPIO25` | `I2S_NUM_0` Word Select (`LRC` / `WS`). |
| **I2S Audio *(Reserved)*** | `I2S_DOUT_PIN` | `GPIO22` | `I2S_NUM_0` Data Out (`MAX98357A DIN`). |
| **Speaker Amp *(Reserved)*** | `I2S_AMP_EN_PIN` | `GPIO17` | Reassigned from `GPIO21` (`TFT_CS`). Needs external `100 kΩ` pull-down to `GND`. |

- **Unavailable / Forbidden Classic Pins:** `GPIO6–GPIO11` (internal SPI Flash), `GPIO12` (`MTDI` flash voltage strap, kept unused), `GPIO1/GPIO3` (`UART0`), `GPIO0/GPIO15` (strapping pins), `GPIO34–GPIO39` (input-only).

---

### DeskFlow ESP32-S3 (`ESP32-S3-WROOM-1-N16R8`)

Source: [`firmware-esp32/deskflow_s3/s3_hardware_config.h`](firmware-esp32/deskflow_s3/s3_hardware_config.h) *(**PROPOSED / NOT HARDWARE-VALIDATED**)*

| Peripheral | Signal | GPIO | Notes |
|---|---|---|---|
| **Battery Monitor** | `PIN_BATTERY` | `GPIO1` | **`ADC1_CH0` (`GPIO1–10`)** — avoids `ADC2` Wi-Fi contention; `2:1` divider. |
| **ST7789 TFT** | `TFT_BLK` | `GPIO2` | Optional `LEDC` PWM backlight (`HIGH` at boot; `-1` if fixed `3.3 V`). |
| **Tactile Buttons** | `BTN_PLAY` | `GPIO4` | `INPUT_PULLUP`, active `LOW` to `GND`. |
| **Tactile Buttons** | `BTN_NEXT` | `GPIO5` | `INPUT_PULLUP`, active `LOW` to `GND`. |
| **Tactile Buttons** | `BTN_PREV` | `GPIO6` | `INPUT_PULLUP`, active `LOW` to `GND`. |
| **LED Ring (`24×`)** | `LED_PIN` | `GPIO7` | Uses `GPIO7` to avoid DevKitC-1 onboard RGB LEDs (`GPIO38`/`GPIO48`). |
| **I2C *(Reserved)*** | `I2C_SDA_PIN` | `GPIO8` | Reserved for future capacitive touch / I2C sensors. |
| **I2C *(Reserved)*** | `I2C_SCL_PIN` | `GPIO9` | Reserved I2C clock. |
| **ST7789 TFT** | `TFT_CS` | `GPIO10` | Native `FSPI` (`SPI2`) IOMUX `FSPICS0`. |
| **Shared SPI** | `TFT_MOSI` / `SD_MOSI_PIN` | `GPIO11` | Native `FSPI` IOMUX `FSPID` (`80 MHz`-capable). |
| **Shared SPI** | `TFT_SCLK` / `SD_SCK_PIN` | `GPIO12` | Native `FSPI` IOMUX `FSPICLK` (safe on ESP32-S3). |
| **MicroSD *(Reserved)*** | `SD_MISO_PIN` | `GPIO13` | Native `FSPI` IOMUX `FSPIQ`; `10 kΩ` pull-up to `3.3 V` recommended. |
| **ST7789 TFT** | `TFT_DC` | `GPIO14` | Non-strapping Data / Command. |
| **ST7789 TFT** | `TFT_RST` | `GPIO15` | Non-strapping Reset. |
| **MicroSD *(Reserved)*** | `SD_CS_PIN` | `GPIO16` | Dedicated non-strapping Chip Select. |
| **Buzzer** | `BUZZER_PIN` | `GPIO17` | Non-strapping tone output (`HIGH` idle). |
| **Speaker Amp *(Reserved)*** | `I2S_AMP_EN_PIN` | `GPIO18` | `MAX98357A SD_MODE` enable; add `100 kΩ` pull-down to `GND`. |
| **I2S Audio *(Reserved)*** | `I2S_BCLK_PIN` | `GPIO21` | `I2S_NUM_0` GPIO Matrix `BCLK`. |
| **Touch *(Reserved)*** | `TOUCH_INT_PIN` | `GPIO42` | Reserved capacitive touch interrupt (`MTMS`; keeps `GPIO38` free for `DevKitC-1 v1.1` RGB LED; I2C polling via `-1` also supported). |
| **I2S Audio *(Reserved)*** | `I2S_LRCLK_PIN` | `GPIO40` | `I2S_NUM_0` Word Select (`LRC`/`WS`). |
| **I2S Audio *(Reserved)*** | `I2S_DOUT_PIN` | `GPIO41` | `I2S_NUM_0` Data Out (`MAX98357A DIN`). |
| **MicroSD Card Detect** | `SD_CD_PIN` | `-1` *(Disabled)* | Disabled: SPI mode uses `SD.begin()`/`SD.cardType()`, freeing `GPIO42`. |

- **Unavailable / Forbidden ESP32-S3 Pins:** `GPIO26–GPIO32` (internal Flash/MSPI), **`GPIO33–GPIO37` (internal 8 MB Octal PSRAM — strictly forbidden; note `GPIO35–37` appear on `DevKitC-1 v1.1` header `J3` but must never be wired)**, `GPIO19/GPIO20` (native USB-C `D-/D+`), `GPIO43/GPIO44` (`UART0`), `GPIO0/GPIO3/GPIO45/GPIO46` (strapping pins), **`GPIO38` (`DevKitC-1 v1.1` onboard RGB LED — guarded unused)**, `GPIO39` (`MTCK` HIGH reset glitch), `GPIO47/GPIO48` (`1.8 V VDD_SPI` forward-compatibility & `DevKitC-1 v1.0` RGB LED), `GPIO11–GPIO20` (`ADC2` blocked by Wi-Fi). Official `DevKitC-1 v1.1`/`v1.0` and third-party `N16R8` clones may differ — verify your PCB before wiring.

---

## Wiring Diagrams

Full board guides, overview diagrams, and color-coded SVG/PNG schematics live in [`docs/hardware/`](docs/hardware/README.md):

| Board | Hardware Guide | Overview Diagram | Detailed Pin-to-Pin Diagram |
|---|---|---|---|
| **ESP32 Classic** (`ESP32-WROOM-32`) | [`docs/hardware/esp32-classic/README.md`](docs/hardware/esp32-classic/README.md) | [`overview.png`](docs/hardware/esp32-classic/overview.png) · [`overview.svg`](docs/hardware/esp32-classic/overview.svg) | [`wiring.md`](docs/hardware/esp32-classic/wiring.md) · [`wiring.png`](docs/hardware/esp32-classic/wiring.png) · [`wiring.svg`](docs/hardware/esp32-classic/wiring.svg) |
| **ESP32-S3 N16R8** *(Proposed)* | [`docs/hardware/esp32-s3/README.md`](docs/hardware/esp32-s3/README.md) | [`overview.png`](docs/hardware/esp32-s3/overview.png) · [`overview.svg`](docs/hardware/esp32-s3/overview.svg) | [`wiring.md`](docs/hardware/esp32-s3/wiring.md) · [`wiring.png`](docs/hardware/esp32-s3/wiring.png) · [`wiring.svg`](docs/hardware/esp32-s3/wiring.svg) |

---

## Memory Architecture

> **Flash vs. RAM:** **Flash (`4 MB` on Classic / `16 MB` on S3 N16R8)** stores firmware instructions, read-only assets/fonts, and NVS/SPIFFS partitions. **RAM (`SRAM` + `PSRAM`)** holds runtime stacks, heaps, DMA buffers, and framebuffers.

- **Classic ESP32:** `~520 KB` internal SRAM only (`0` PSRAM). Heap fragmentation limits screenshots to 8 passes (`19.2 KB` strips) and forces `DynamicJsonDocument(32768)` onto scarce internal heap.
- **ESP32-S3 N16R8:** `512 KB` Internal SRAM + **`8 MB` In-Package Octal SPI PSRAM** (`PSRAM=opi`).
- **Allocation Strategy ([`MemoryManager`](firmware-esp32/deskflow_s3/memory_manager.h)):**
  - **Internal DMA SRAM (`allocateInternal(..., dmaRequired=true)`):** Reserved for ISRs, FreeRTOS stacks, I2S DMA descriptor rings (`8,192 B`), I2S bounce chunks (`1,024 B`), and SPI TFT bounce transfers (`7,680 B`) — avoids Octal PSRAM/CPU cache arbitration stalls during real-time DMA.
  - **Onboard PSRAM (`allocatePSRAM()`):** Holds the `240×320` offscreen canvas + shadow comparison buffer (`307,200 B`), transient `160 KiB` 1-pass RLE screenshots, `32 KiB+` MQTT JSON ASTs, optional `256 KiB` audio PCM ring, and optional `64 KiB` MicroSD staging cache (`~340 KB` baseline, leaving `> 7.6 MB` free).
  - **RAM Expansion Research:** Adding extra chips to the N16R8 dev board is impossible for heap/XIP memory (`SPICS1` is sealed inside `ESP32-S3R8`). Scaling past `8 MB` requires **`ESP32-S3-WROOM-2-N32R16V` (`16 MB` PSRAM)** or a custom **4-layer PCB with bare `ESP32-S3` + `APS25608N` (`~28–31 MB` mapped PSRAM)**. Details: [`docs/hardware/esp32_s3_ram_expansion.md`](docs/hardware/esp32_s3_ram_expansion.md).

---

## Software Architecture

- **Firmware Structure:**
  - [`firmware-esp32/khkt/`](firmware-esp32/khkt/): Classic ESP32 sketch (`khkt.ino`), `hardware_config.h`, shared clock/i18n/alarm/arcade/view headers, and MicroSD/I2S drivers.
  - [`firmware-esp32/deskflow_s3/`](firmware-esp32/deskflow_s3/): Dedicated S3 sketch (`deskflow_s3.ino`), `s3_hardware_config.h`, `MemoryManager`, `S3DisplayManager` (PSRAM canvas + differential dirty-span flush + single-pass RLE), SPI-mutexed `SdCardDriver`/`StorageManager` (PSRAM cache), `AudioManager`/`I2sAudioDriver` (PSRAM PCM ring + internal DMA bounce), and `/api/memory` endpoint.
- **Client Synchronization:** Desktop & Android apps poll backend REST endpoints (`1s` desktop loop); ESP32 stations receive real-time events over MQTT (`PubSubClient` on port `1883`) and serve a local HTTP configuration portal on port `80`.
- **Canonical Versioning:** [`VERSION`](VERSION) (`4.0.8`) is synchronized across all clients and both `.ino` sketches via [`scripts/sync_version.py`](scripts/sync_version.py).

---

## Build Instructions

### Prerequisites & Firmware Dependencies

Install [`arduino-cli`](https://arduino.github.io/arduino-cli/) and the Espressif ESP32 core + 5 required libraries (matching [`.github/workflows/release.yml`](.github/workflows/release.yml)):

```bash
arduino-cli config init --overwrite
arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32
arduino-cli lib install "Adafruit GFX Library" "Adafruit ST7735 and ST7789 Library" "Adafruit NeoPixel" "PubSubClient" "ArduinoJson"
```

### 1. Build & Flash — DeskFlow ESP32 Classic (`ESP32-WROOM-32`)

- **FQBN:** `esp32:esp32:esp32:PartitionScheme=min_spiffs`

```bash
# Build
./firmware-esp32/scripts/build_classic.sh

# Flash (replace /dev/ttyUSB0 with your UART port)
arduino-cli upload -p /dev/ttyUSB0 --fqbn esp32:esp32:esp32:PartitionScheme=min_spiffs firmware-esp32/khkt

# Serial monitor
arduino-cli monitor -p /dev/ttyUSB0 -c baudrate=115200
```

### 2. Build & Flash — DeskFlow ESP32-S3 (`N16R8`)

- **FQBN:** `esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,FlashMode=qio,PartitionScheme=default_16MB,CPUFreq=240,USBMode=hwcdc,CDCOnBoot=cdc`

```bash
# Build (default: PSRAM framebuffer enabled, external SD/I2S flags off)
./firmware-esp32/scripts/build_s3.sh

# Build with MicroSD + I2S Audio + External Speaker enabled
EXTRA_FLAGS="-DDESKFLOW_ENABLE_SDCARD=1 -DDESKFLOW_ENABLE_AUDIO=1 -DDESKFLOW_ENABLE_EXTERNAL_SPEAKER=1" \
  ./firmware-esp32/scripts/build_s3.sh

# Flash via Native USB-C port (GPIO19/20, /dev/ttyACM0 on Linux hwcdc, or COM port on Windows)
# Note: Dual-USB-C DevKits also have a UART port (GPIO43/44); build_s3.sh routes Serial to USB via CDCOnBoot=cdc (use CDCOnBoot=default for UART).
arduino-cli upload -p /dev/ttyACM0 \
  --fqbn esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,FlashMode=qio,PartitionScheme=default_16MB,CPUFreq=240,USBMode=hwcdc,CDCOnBoot=cdc \
  firmware-esp32/deskflow_s3

# Serial monitor
arduino-cli monitor -p /dev/ttyACM0 -c baudrate=115200
```

### 3. Build Companion Clients

- **Android:** `cd android-app && ./gradlew testDebugUnitTest assembleDebug`
- **Linux:** `./linux/bin/deskflow` · Tests: `python3 -m unittest discover -s linux/tests -v` · Package: `./linux/packaging/build_packages.sh`
- **Windows:** `powershell -ExecutionPolicy Bypass -File .\win\scripts\build_windows.ps1` · Tests: `dotnet test win/Tests/DeskFlow.Tests.csproj -c Release`
- **macOS:** `cd macos && swift build -c release` · Package: `./scripts/build_macos_dmg.sh`

---

## Configuration

All hardware pins and expansion toggles are centralized in [`firmware-esp32/khkt/hardware_config.h`](firmware-esp32/khkt/hardware_config.h) (Classic) and [`firmware-esp32/deskflow_s3/s3_hardware_config.h`](firmware-esp32/deskflow_s3/s3_hardware_config.h) (S3).

| Flag | Classic Default | S3 Default | Purpose |
|---|---|---|---|
| `DESKFLOW_ENABLE_SDCARD` | `0` | `0` | Enables SPI MicroSD mounting (`SD` + `FS`) and `StorageManager` |
| `DESKFLOW_ENABLE_AUDIO` | `0` | `0` | Enables `I2S_NUM_0` driver (`I2sAudioDriver`) and `AudioManager` |
| `DESKFLOW_ENABLE_EXTERNAL_SPEAKER` | `0` | `0` | Enables amplifier enable pin (`GPIO17` Classic / `GPIO18` S3); requires `DESKFLOW_ENABLE_AUDIO=1` |
| `DESKFLOW_ENABLE_PSRAM_FRAMEBUFFER` | N/A | `1` | Enables `S3DisplayManager` offscreen PSRAM framebuffer + dirty-span flush |
| `DESKFLOW_ENABLE_MEM_TRACKING` | N/A | `1` | Tracks active allocation sizes/regions for `MemoryManager` diagnostics |

Customize pins using `#define` before including config or pass `-D...` flags via `EXTRA_FLAGS`. Compile-time `#error` checks immediately reject forbidden Flash/PSRAM, USB, UART0, strapping, or duplicate pin definitions.

---

## MicroSD Setup

- **Card Expectations:** SPI-mode `3.3 V` passive MicroSD breakout formatted as **FAT32** (`SD` + `FS` libraries; `SDSC`/`SDHC`). Never connect `5 V` logic levels.
- **Pins & Shared SPI:** Both TFT and SD share `SCK`/`MOSI` using separate `CS` pins (`GPIO5`/`13` on Classic at `20 MHz`; `GPIO16`/`13` on S3 native FSPI at `25 MHz`, with `TFT` capped to `40 MHz` when `DESKFLOW_ENABLE_SDCARD=1`).
- **Auto-Created Directory Layout:** Mounting automatically initializes `/deskflow`, `/deskflow/audio`, `/deskflow/music`, `/deskflow/logs`, `/deskflow/cache`, and `/deskflow/offline`.
- **Non-Blocking Behavior:** `StorageManager::update()` skips `SD.usedBytes()` (`FATFS f_getfree()` scans can stall `loop()` for `>1s` on multi-GB cards); query capacity on demand via `refreshUsageStats()`. Full guide: [`docs/hardware/sdcard.md`](docs/hardware/sdcard.md).

---

## Audio Setup

- **Hardware Target:** External **`MAX98357A`** I2S Class-D mono amplifier wired to a **`4 Ω` speaker** (never connect a speaker to an ESP32 GPIO).
- **Compatibility:** Supports both Arduino-ESP32 `v2.x` (`driver/i2s.h`) and `v3.x` (`driver/i2s_std.h`) on `I2S_NUM_0` (`22,050 Hz`, `16-bit` Mono default).
- **Pop Prevention & Power:** `AudioManager` holds `I2S_AMP_EN_PIN` `LOW` at boot (`ensureAmpPinSafeLow()`), warms up I2S clocks with zero frames for `20 ms` before asserting `SD_MODE = HIGH`, and drains for `15 ms` before teardown. Wire an external **`100 kΩ` pull-down to `GND`** on `SD_MODE` (`GPIO17` Classic / `GPIO18` S3) and power `VIN` from `5 V` with `470 µF + 100 nF` decoupling. Full guide: [`docs/hardware/audio.md`](docs/hardware/audio.md).

---

## Troubleshooting

- **ESP32-S3 Board Not Detected / No Serial Output:** Ensure you use a data-capable USB-C cable plugged into the **native `USB` port** (`USBMode=hwcdc,CDCOnBoot=cdc` routes `Serial` to `GPIO19`/`20`), not the `CH343`/`CP2102` `UART` port on dual-USB-C N16R8 boards; hold `BOOT` (`GPIO0`) while pressing `RESET` for first flash if needed.
- **Upload Failure (`Partition` / Size Error):** Verify `PartitionScheme=min_spiffs` on Classic (`4 MB`) and `FlashSize=16M,PartitionScheme=default_16MB` on ESP32-S3 (`16 MB`).
- **PSRAM Initialization Failure on S3:** Verify `PSRAM=opi` (Octal SPI) is selected for `N16R8` (`Quad/qspi` fails on `R8` modules), and never attach wires to `GPIO33–GPIO37`.
- **SD Card Mount Failure (`MountFailed` / `NoCard`):** Confirm `DESKFLOW_ENABLE_SDCARD=1`, external `10 kΩ` pull-ups to `3.3 V` on `MISO` (`GPIO13`) and Classic `SD_CS` (`GPIO5`), a passive `3.3 V` breakout (avoid `TXS0108E` shifters), and FAT32 formatting.
- **TFT White/Blank Screen:** Check `TFT_CS`/`DC`/`RST`/`MOSI`/`SCK` match the **board-specific** header (`khkt` vs `deskflow_s3`), confirm `3.3 V` backlight (`TFT_BLK`), and check `GPIO5` didn't hold SD selected on Classic cold boot.
- **Compile-Time `#error` GPIO Conflict:** Custom `#define` pins hit built-in Flash (`GPIO6–11` Classic, `26–32` S3), Octal PSRAM (`GPIO33–37` S3), `UART0`, `USB`, or existing peripherals—check [`hardware_config.h`](firmware-esp32/khkt/hardware_config.h) or [`s3_hardware_config.h`](firmware-esp32/deskflow_s3/s3_hardware_config.h).
- **Audio Silent or Pops:** Confirm both `DESKFLOW_ENABLE_AUDIO=1` and `DESKFLOW_ENABLE_EXTERNAL_SPEAKER=1`, verify `5 V` rail + `100 kΩ` pull-down on `SD_MODE`, and check `/api/memory` / `audioManager.powerState()`.
- **Memory Allocation Failure:** Check `/api/memory` on S3 (`internal_sram` vs `onboard_psram` largest free block). Keep DMA buffers in Internal SRAM via `allocateInternal(..., true)`.

---

## Development

- **Repository Layout:**
  - `android-app/`, `win/`, `linux/`, `macos/` — Native client applications
  - `firmware-esp32/khkt/` — Classic `ESP32-WROOM-32` firmware (**do not break**)
  - `firmware-esp32/deskflow_s3/` — Separate `ESP32-S3 N16R8` firmware
  - `firmware-esp32/scripts/` — Independent `build_classic.sh` and `build_s3.sh`
  - `docs/hardware/` — Board guides, SVG/PNG wiring diagrams, RAM expansion study
  - `shared/` — Canonical design tokens, SVG icon, partial API/MQTT contracts
- **Adding Drivers / Modifying Pins:** Edit only the target board's hardware config (`hardware_config.h` vs `s3_hardware_config.h`), implement UI-free driver modules, and guard new pins with compile-time conflict macros.
- **Testing & Validation Limitations:** Host-side `g++ -std=c++17 -Wall -Wextra -Werror` tests with stubbed Arduino/SD/I2S/PSRAM headers validate logic, `MemoryManager` policies, differential display flush, and compile-time pin guards. **Full `arduino-cli` firmware linking and physical ESP32-S3 / SD / I2S bench tests could not run on this Linux host** because ESP32 toolchains and target hardware are absent locally. See [`AGENTS.md`](AGENTS.md) and [`MEMORY.md`](MEMORY.md).

---

## Roadmap

- **Physical Bench Bring-Up:** Real `arduino-cli` compilation & hardware validation for `DeskFlow ESP32-S3 N16R8`, shared SPI TFT+SD stress testing, and MAX98357A Class-D audio verification (`Classic` & `S3`).
- **Future Audio & Offline Storage:** Dedicated FreeRTOS audio decoder task (WAV/MP3 from MicroSD staged through PSRAM ring buffers) and offline TKB/flashcard bundles.
- **Touch & Backlight PWM PCB Revision:** Carrier PCB integrating capacitive touch (`GPIO8/9/42` or I2C polling), `GPIO2` ST7789 backlight dimming, and optional migration to `ESP32-S3-WROOM-2-N32R16V` (`16 MB` PSRAM).
- **Security Hardening:** Replace `WiFiClientSecure.setInsecure()` with pinned CA certificates and add authentication/TLS for station MQTT & provisioning.
# Bank-transfer donations

Use Settings → Support DeskFlow on Android, Windows, Linux, or macOS. Scan the QR,
enter an amount in your banking app, and keep the transfer memo. Confirmation
shows the amount DeskFlow Backend received.
