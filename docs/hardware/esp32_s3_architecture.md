# DeskFlow ESP32-S3 Architecture, Memory Budgets & Future PCB Design

**Target Sketch:** [`firmware-esp32/deskflow_s3/deskflow_s3.ino`](../../firmware-esp32/deskflow_s3/deskflow_s3.ino)  
**Classic Target (Preserved Intact):** [`firmware-esp32/khkt/khkt.ino`](../../firmware-esp32/khkt/khkt.ino)  
**Hardware Header:** [`firmware-esp32/deskflow_s3/s3_hardware_config.h`](../../firmware-esp32/deskflow_s3/s3_hardware_config.h)

---

## 1. Scalable `MemoryManager` Architecture

Implemented in [`memory_manager.h`](../../firmware-esp32/deskflow_s3/memory_manager.h) and [`memory_manager.cpp`](../../firmware-esp32/deskflow_s3/memory_manager.cpp):

- **Regions:** `MemoryRegion::InternalSram`, `MemoryRegion::OnboardPsram`, `MemoryRegion::ExternalPsram`.
- **Policies:** `PreferInternal`, `InternalDmaOnly`, `PreferPsram`, `PsramOnly`, `PreferExternalPsram`, `AutoLargeToPsram` (routes allocations `>= 4,096 B` to PSRAM automatically).
- **Telemetry & Debugging:** Live free/used/total bytes, largest contiguous free block, fragmentation percentage (`100 - largest * 100 / free`), fallback & failure counters, and `/api/memory` JSON diagnostics endpoint.
- **Allocation Rule:** Interrupt handlers, FreeRTOS task stacks, I2S DMA descriptors, and SPI/I2S bounce buffers **always** stay in Internal SRAM (`allocateInternal(..., dmaRequired = true)`). Large framebuffers, JSON ASTs, audio rings, SD caches, and screenshot RLE buffers live in PSRAM (`allocatePSRAM()`).

---

## 2. Calculated ESP32-S3 Memory Budget (`8 MB PSRAM` + Internal SRAM)

| Subsystem | Region | Exact Size Calculation | Purpose & Benefit Over Classic ESP32 |
|---|---|---|---|
| **Display Front Buffer** | Onboard PSRAM | `240 × 320 × 2 B` = **`153,600 B`** (`150.0 KiB`) | Offscreen `Adafruit_GFX` canvas (`S3PsramCanvas`); zero screen flicker during redraws |
| **Display Shadow Buffer** | Onboard PSRAM | `240 × 320 × 2 B` = **`153,600 B`** (`150.0 KiB`) | Scanline 32-bit dirty diff; skips clean frames and flushes only changed bounding bands |
| **TFT SPI DMA Bounce** | Internal DMA SRAM | `240 × 16 × 2 B` = **`7,680 B`** (`7.5 KiB`) | Fast DMA-safe transfer from PSRAM canvas to ST7789 without Octal EDMA bus contention |
| **1-Pass Screenshot RLE** | Onboard PSRAM (transient) | Up to **`163,840 B`** (`160.0 KiB`) | Replaces Classic's 8-pass `calloc` loop and eliminates disconnecting MQTT before HTTPS POST |
| **MQTT JSON Parser (`32 KB+`)** | Onboard PSRAM | **`32,768 B`** (`32.0 KiB`) | Moves large MQTT schedule/weather JSON trees off internal SRAM via `PsramJsonAllocator` |
| **Audio PCM Ring Buffer** | Onboard PSRAM *(when Audio=1)* | **`262,144 B`** (`256.0 KiB`) | Stages `~5.9 s` of `22,050 Hz` 16-bit mono PCM ahead of DMA (`AudioManager`) |
| **Audio I2S DMA + Bounce** | Internal DMA SRAM *(when Audio=1)* | `8×512×2 B` + `1,024 B` = **`9,216 B`** | `~185.8 ms` hardware DMA ring + PSRAM-to-DMA bounce copy immune to Wi-Fi/PSRAM stalls |
| **MicroSD Staging Cache** | Onboard PSRAM *(when SDCARD=1)* | **`65,536 B`** (`64.0 KiB`) | Buffers large FAT32 reads for future audio/offline/image assets (`StorageManager`) |
| **Baseline PSRAM Footprint** | Onboard PSRAM | **`~340 KB` active** (`~4.1%` of `8 MB`) | Leaves **`> 7.6 MB`** continuous PSRAM free for future sprites, fonts, WAV/MP3 & apps |

---

## 3. Shared SPI & I2S Subsystem Architecture

- **Display + MicroSD Shared `FSPI` (`SPI2`):**
  - Uses ESP32-S3 native `FSPI` IOMUX pins (`MOSI=GPIO11`, `SCLK=GPIO12`, `MISO=GPIO13`, `TFT_CS=GPIO10`), `TFT_DC=GPIO14`, `TFT_RST=GPIO15`, and non-strapping `SD_CS_PIN=GPIO16`.
  - Both `S3DisplayManager` and `SdCardDriver` accept a FreeRTOS mutex (`spiBusMutex`), preventing SPI collisions if SD background tasks run alongside display updates.
  - Periodic `StorageManager::update()` remains strictly non-blocking (never scans FAT clusters via `SD.usedBytes()` inside `loop()`).
- **I2S Audio (`I2S_NUM_0` + MAX98357A):**
  - Mapped via GPIO Matrix to non-JTAG, non-strapping pins (`AMP_EN=GPIO18`, `BCLK=GPIO21`, `LRCLK=GPIO40`, `DOUT=GPIO41`).
  - `ensureAmpPinSafeLow()` locks `GPIO18` `OUTPUT LOW` at boot; `100 kΩ` external pull-down holds MAX98357A in shutdown (`< 0.16 V`) across MCU reset. `WarmingUp` (`20 ms`) / `ShuttingDown` (`15 ms`) preserve pop-free sequencing.

---

## 4. Recommended Future Custom PCB Architecture

### Recommended SoC / Module Choice
- **Phase 1 PCB (Practical / Recommended): `ESP32-S3-WROOM-2-N32R16V`** (`32 MB` Octal Flash + `16 MB` 1.8V Octal PSRAM) OR **`ESP32-S3-WROOM-1-N16R8`** (`3.3V`, `16 MB` Flash + `8 MB` PSRAM). Both keep RF matching inside an FCC/CE-certified shield.
- **Phase 2 Maximum-RAM Custom PCB (~28–31 MB Mapped PSRAM):** Bare `ESP32-S3` QFN-56 SoC + `AP Memory APS25608N` (`256 Mbit` / `32 MB`, 24-ball BGA `1.8V` OPI DDR PSRAM on `SPICS1`) + `1.8V` Octal SPI Flash (`SPICS0`).
  - **Wiring & Layout Rules:** Set `VDD_SPI = 1.8V` (`GPIO45` / eFuse), leave `GPIO47` & `GPIO48` off 3.3V buses (they sit on `VDD_SPI` domain!), route `CLK/DQS/DQ0–DQ7` on a **4-layer impedance-controlled PCB** (~50 Ω single-ended) over an unbroken ground plane with length-matched short traces (`< 15 mm`), footprint optional `22 Ω–33 Ω` series damping resistors, and `0.1 µF` + `10 µF` decoupling close to `VDD_SPI`/PSRAM power balls.

### DeskFlow Carrier PCB Power & Peripherals
- **Power Input (`USB-C`, `GPIO19`/`20` native USB + 5V VBUS):** Dedicated synchronous buck or `Li-Ion` charger + `3.3V >= 1A` LDO/buck (ESP32-S3 + Wi-Fi TX + ST7789 + SD bursts) plus separate **5V power path** for MAX98357A `VIN` (`470 µF` + `100 nF` local decoupling) and WS2812B LED ring (`GPIO7`) with star-grounded return away from `GPIO1` (`PIN_BATTERY` ADC1 `2:1` divider).
- **Expansion Headers Already Reserved in [`s3_hardware_config.h`](../../firmware-esp32/deskflow_s3/s3_hardware_config.h):** `I2C` Touch/Sensor bus (`SDA=GPIO8`, `SCL=GPIO9`, `TOUCH_INT=GPIO42`), and `TFT_BLK` PWM (`GPIO2`). Both DevKit onboard RGB LED pins (`GPIO38` on `v1.1` and `GPIO48` on `v1.0`) are kept unassigned and guarded by `#error`, and `SD_CD_PIN` is disabled (`-1`) because SPI mode uses `SD.begin()`/`SD.cardType()`.

---

## 5. Build & Flash Configurations

| Setting | Classic (`firmware-esp32/khkt`) | ESP32-S3 (`firmware-esp32/deskflow_s3`) |
|---|---|---|
| **Build Script** | [`firmware-esp32/scripts/build_classic.sh`](../../firmware-esp32/scripts/build_classic.sh) | [`firmware-esp32/scripts/build_s3.sh`](../../firmware-esp32/scripts/build_s3.sh) |
| **Board / FQBN** | `esp32:esp32:esp32` | `esp32:esp32:esp32s3` |
| **CPU Frequency** | `240 MHz` | `240 MHz` (`CPUFreq=240`) |
| **Flash Size & Mode** | `4 MB` (`min_spiffs`) | `16 MB QIO` (`FlashSize=16M,FlashMode=qio`) |
| **PSRAM** | Disabled | **8 MB Octal SPI (`PSRAM=opi`)** |
| **Partition Scheme** | `PartitionScheme=min_spiffs` | `PartitionScheme=default_16MB` |
| **USB Configuration** | External UART0 (`GPIO1/3`) | `USBMode=hwcdc,CDCOnBoot=cdc` (Native USB-C `GPIO19/20` handles `Serial`/CDC; `UART0` on `GPIO43/44` stays free or selectable via `CDCOnBoot=default`) |

```bash
# Compile Classic ESP32 (untouched)
./firmware-esp32/scripts/build_classic.sh

# Compile ESP32-S3 N16R8 (default: PSRAM framebuffer on, optional external SD/Audio off)
./firmware-esp32/scripts/build_s3.sh

# Compile ESP32-S3 with MicroSD + I2S Speaker enabled
EXTRA_FLAGS="-DDESKFLOW_ENABLE_SDCARD=1 -DDESKFLOW_ENABLE_AUDIO=1 -DDESKFLOW_ENABLE_EXTERNAL_SPEAKER=1" \
  ./firmware-esp32/scripts/build_s3.sh

# Flash ESP32-S3 N16R8 via USB-C
arduino-cli upload -p /dev/ttyACM0 \
  --fqbn esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,FlashMode=qio,PartitionScheme=default_16MB,CPUFreq=240,USBMode=hwcdc,CDCOnBoot=cdc \
  firmware-esp32/deskflow_s3
```
