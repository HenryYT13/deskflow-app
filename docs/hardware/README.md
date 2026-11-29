# DeskFlow Hardware Documentation Hub

DeskFlow supports **two separate ESP32 hardware targets** built around completely independent hardware configuration headers and pin maps:

| Target | MCU / Module | Flash / RAM | Status | Documentation |
|---|---|---|---|---|
| **DeskFlow ESP32 Classic** | `ESP32-WROOM-32` (NodeMCU / DevKit) | `4 MB` Flash (`min_spiffs`), `~520 KB` SRAM (`0` PSRAM) | **Verified Existing Hardware + Reserved SD/I2S Expansion** | [Board Guide](esp32-classic/README.md) · [Wiring Diagrams](esp32-classic/wiring.md) |
| **DeskFlow ESP32-S3** | `ESP32-S3-WROOM-1-N16R8` (USB-C) | `16 MB` QIO Flash, **`8 MB` Octal PSRAM** (`512 KB` SRAM) | **PROPOSED / NOT HARDWARE-VALIDATED** | [Board Guide](esp32-s3/README.md) · [Wiring Diagrams](esp32-s3/wiring.md) |

---

## Topic Deep Dives

- **Classic ESP32 Subsystem References:**
  - [GPIO Pin Map & Restrictions (`ESP32-WROOM-32`)](gpio_map.md)
  - [MicroSD SPI Reservation & Shared VSPI Design](sdcard.md)
  - [I2S Audio & MAX98357A Speaker Integration](audio.md)
- **ESP32-S3 Architecture & RAM Expansion Research:**
  - [ESP32-S3 RAM Expansion Research & Custom PCB Options (`8 MB` -> `16 MB` -> `~30 MB`)](esp32_s3_ram_expansion.md)
  - [ESP32-S3 Memory Budgets (`MemoryManager`), Display & Future PCB Design](esp32_s3_architecture.md)
  - [ESP32-S3 Dedicated GPIO Pin Map](esp32_s3_gpio_map.md)

> **Important Cross-Board Safety Rule:** Never flash Classic firmware onto an ESP32-S3 or reuse Classic GPIO numbers (`GPIO2–GPIO34`) on an ESP32-S3 module. In particular, `GPIO26–GPIO37` on `ESP32-S3-WROOM-1-N16R8` are hard-wired internally to SPI Flash and 8 MB Octal PSRAM, while `GPIO6–GPIO11` on Classic `ESP32-WROOM-32` are internal SPI Flash.
