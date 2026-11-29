# DeskFlow Station — MicroSD Expansion Architecture & Wiring (`SPI`)

**Feature Flag:** `DESKFLOW_ENABLE_SDCARD` (default `0` / disabled in [`hardware_config.h`](../../firmware-esp32/khkt/hardware_config.h))  
**Target Filesystem:** FAT32 / FATFS via ESP32 Arduino `SD` + `FS` libraries  
**Driver & Manager:** [`sd_card_driver.h`](../../firmware-esp32/khkt/sd_card_driver.h) / [`sd_card_driver.cpp`](../../firmware-esp32/khkt/sd_card_driver.cpp) → [`storage_manager.h`](../../firmware-esp32/khkt/storage_manager.h) / [`storage_manager.cpp`](../../firmware-esp32/khkt/storage_manager.cpp)

---

## 1. SPI Pin Assignment & Wiring

The MicroSD reader shares the **VSPI** (`SCK` + `MOSI`) bus with the ST7789 display using separate Chip Select (`CS`) lines:

| MicroSD Signal | ESP32 GPIO | Macro | Shared With | Electrical / Pull-Up Notes |
|---|---|---|---|---|
| **CS** | **GPIO5** | `SD_CS_PIN` | Dedicated | VSPI `CS0` strapping pin. **Must have a 10 kΩ pull-up to 3.3V** (standard on most SD modules) and **no pull-down** so GPIO5 boots HIGH and keeps SD deselected. |
| **SCK** | **GPIO18** | `SD_SCK_PIN` | `TFT_SCLK` | Shared VSPI clock. Keep jumper wires short (< 10 cm). |
| **MOSI (DI)** | **GPIO23** | `SD_MOSI_PIN` | `TFT_MOSI` | Shared VSPI data out. |
| **MISO (DO)** | **GPIO13** | `SD_MISO_PIN` | Dedicated | Reassigned from `GPIO19` (used by `TFT_DC`). Recommend 10 kΩ pull-up to 3.3V on MISO if using a bare socket. |
| **VCC** | **3.3V** | — | — | **Use a 3.3V MicroSD module** (or bypass onboard 5V LDO if powering at 3.3V). Never apply 5V logic to ESP32 GPIOs. |
| **GND** | **GND** | — | — | Common ground with ESP32. |

### `GPIO5` Boot Strapping Analysis
- On classic `ESP32-WROOM-32`, `GPIO5` controls **SDIO slave timing** (internal pull-up = `1` at reset) and emits a brief SPI/PWM signal during ROM boot. It does **not** alter boot mode (`GPIO0`/`GPIO2`) or Flash voltage (`GPIO12`).
- With a 10 kΩ pull-up on `SD_CS` to `3.3V`, the SD card remains deselected (`CS = HIGH`) throughout reset and flash boot, preventing SPI bus contention with the ST7789 display.
- **Module Warning:** Avoid SD breakout modules containing active TXS0108E level shifters or pull-downs that pull `GPIO5` LOW at power-on. Use direct 3.3V passive breakout boards.
- If a future hardware revision needs zero strapping pins on SD CS, `SD_CS_PIN` can be overridden to `GPIO16` in `hardware_config.h`.

---

## 2. Shared SPI Bus Coexistence (`ST7789` + `MicroSD`)

- When `DESKFLOW_ENABLE_SDCARD == 0` (default):
  - `SD.begin()` is **never called** and `SD_CS_PIN` (`GPIO5`) is untouched.
  - ST7789 runs at the original `80 MHz` (`SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS)`).
- When `DESKFLOW_ENABLE_SDCARD == 1`:
  - Both `TFT_CS` (`GPIO21`) and `SD_CS_PIN` (`GPIO5`) are initialized `HIGH` before `SPI.begin(TFT_SCLK, SD_MISO_PIN, TFT_MOSI, -1)`. Because Arduino-ESP32 `SPIClass::begin()` returns early if VSPI is already active, calling `SPI.begin` once up front locks `MISO = GPIO13` so neither `Adafruit_ST7789` nor `SD.begin()` overrides it.
  - Because `SD_MISO_PIN` (`GPIO13`) routes via the ESP32 GPIO Matrix, ST7789 SPI speed is capped conservatively to `40 MHz` and MicroSD SPI clock defaults to `20 MHz` (`SD_SPI_FREQ_HZ`). Add an external **10 kΩ pull-up resistor to 3.3V** on `MISO` (`GPIO13`) and `SD_CS_PIN` (`GPIO5`); do **not** call `pinMode(SD_MISO_PIN, INPUT_PULLUP)` after `SPI.begin()` as that detaches GPIO Matrix SPI routing.
  - On failed mount or `CARD_NONE`, `SdCardDriver::begin()` explicitly forces both `SD_CS_PIN` and `TFT_CS` back `HIGH` and leaves `SPI` intact for `ST7789` (`SD.end()` calls `sdcard_unmount`, not `SPI.end()`).
  - Periodic `StorageManager::update()` skips `SD.usedBytes()` (which invokes a blocking FATFS `f_getfree()` cluster scan over SPI). Capacity stats (`usedBytes`/`freeBytes`) are queried only on explicit `StorageManager::refreshUsageStats()` / `SdCardDriver::refreshStats(true)`. Note that without a physical Card Detect (`CD`) switch (e.g., on `GPIO35`/`36`/`39`), `SD.cardType()` reflects cached mount state rather than live hot-unplug detection.

---

## 3. Software Architecture & Reserved FATFS Layout

```
hardware_config.h  (pins, SD_SPI_FREQ_HZ, DESKFLOW_ENABLE_SDCARD)
        ↓
SdCardDriver       (SPI mount/unmount, card type, byte stats, exists/mkdir)
        ↓
StorageManager     (non-blocking health tick, path resolution, reserved layout)
```

Reserved directory layout created automatically when `DESKFLOW_ENABLE_SDCARD == 1` and a formatted FAT32 card is mounted:

| Directory | Future Purpose |
|---|---|
| `/deskflow/audio` | Short UI chimes, voice prompts, alarm clips |
| `/deskflow/music` | Offline audio / MIDI / background tracks |
| `/deskflow/logs` | Persistent diagnostic & telemetry logs |
| `/deskflow/cache` | Cached album thumbnails, weather icons, API snapshots |
| `/deskflow/offline` | Offline flashcards, timetable, and calendar bundles |

---

## 4. Power Requirements

- MicroSD cards draw **30–100 mA peak** during write/init bursts at `3.3V`.
- Ensure the board's `3.3V` regulator (typically AMS1117-3.3 on NodeMCU/DevKit, rated ~800 mA peak) has adequate headroom alongside the ESP32 Wi-Fi TX peaks (~240–350 mA) and ST7789 display (~40–80 mA). Place a **10 µF + 100 nF** decoupling capacitor close to the MicroSD module `VCC`/`GND` pins.
