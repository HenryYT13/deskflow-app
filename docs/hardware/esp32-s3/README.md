# DeskFlow ESP32-S3 (`ESP32-S3-WROOM-1-N16R8`) Hardware Guide

> **VALIDATION STATUS: PROPOSED / NOT PHYSICAL HARDWARE-VALIDATED**  
> Firmware compiles under host C++17 stubs, but has **not** yet been compiled with `arduino-cli` (`esp32:esp32:esp32s3`) or tested on physical ESP32-S3 silicon. **No board photograph was provided during design;** N16R8 DevKit clones differ across vendors (e.g., onboard RGB LED on `GPIO48` vs `GPIO38`, single vs. dual USB-C ports, VBUS diode presence), so verify your exact board schematic/silkscreen before wiring.

**Firmware Target:** [`firmware-esp32/deskflow_s3/deskflow_s3.ino`](../../../firmware-esp32/deskflow_s3/deskflow_s3.ino)  
**Hardware Header:** [`firmware-esp32/deskflow_s3/s3_hardware_config.h`](../../../firmware-esp32/deskflow_s3/s3_hardware_config.h)  
**RAM Expansion Analysis:** [`../esp32_s3_ram_expansion.md`](../esp32_s3_ram_expansion.md) · **Full Architecture:** [`../esp32_s3_architecture.md`](../esp32_s3_architecture.md)

---

## 1. Specifications (`ESP32-S3 N16R8` Reference Board)

| Parameter | Value |
|---|---|
| **MCU** | `ESP32-S3` Dual-Core Xtensa LX7 (`240 MHz`, ESP32-S3-WROOM-1-N16R8 / `ESP32-S3R8` SoC) |
| **Flash Storage** | `16 MB` Quad-SPI Flash (`FlashSize=16M,FlashMode=qio,PartitionScheme=default_16MB`) |
| **RAM** | **`512 KB` Internal SRAM** + **`8 MB` In-Package Octal SPI (`OPI`) PSRAM** (`PSRAM=opi`) |
| **USB & Serial** | Native Full-Speed USB-C PHY (`GPIO19` D-, `GPIO20` D+; `USBMode=hwcdc,CDCOnBoot=cdc`) + Hardware `UART0` (`GPIO43`/`GPIO44`) |
| **Display Engine** | `ST7789` `240×320` on native `FSPI` (`SPI2`) IOMUX pins (`80 MHz` TFT-only, `40 MHz` shared w/ SD) + optional `LEDC` PWM backlight (`GPIO2`) + **PSRAM offscreen/differential double buffer** |
| **Connectivity** | Wi-Fi `802.11 b/g/n` + BLE 5 (`WIFI_AP_STA`, MQTT, HTTP portal + `/api/memory`) |

---

## 2. Visual Diagrams

- **Full Wiring Walkthrough:** [wiring.md](wiring.md)

### Hardware Overview *(PROPOSED / NOT HARDWARE-VALIDATED)*
![DeskFlow ESP32-S3 N16R8 Hardware Overview](overview.png)

*(Vector source: [overview.svg](overview.svg))*

---

## 3. Dedicated GPIO Pin Map *(PROPOSED / NOT HARDWARE-VALIDATED)*

This pinout intentionally avoids reusing Classic ESP32 pins and accounts for ESP32-S3 OPI PSRAM lockouts, `ADC2`/Wi-Fi conflicts, native USB, and future `1.8 V VDD_SPI` module upgrades:

| Peripheral | Signal | GPIO | Notes |
|---|---|---|---|
| **Battery ADC** | `PIN_BATTERY` | `GPIO1` | **`ADC1_CH0` (`GPIO1–10`)** — completely immune to Wi-Fi `ADC2` lockouts. `2:1` divider (`* 2.0f`). |
| **ST7789 TFT** | `TFT_BLK` | `GPIO2` | Optional `LEDC` PWM backlight control (driven `HIGH` at boot; set `-1` if fixed `3.3 V`). |
| **Tactile Buttons** | `BTN_PLAY` | `GPIO4` | `INPUT_PULLUP`, active `LOW` to `GND`. |
| **Tactile Buttons** | `BTN_NEXT` | `GPIO5` | `INPUT_PULLUP`, active `LOW` to `GND`. |
| **Tactile Buttons** | `BTN_PREV` | `GPIO6` | `INPUT_PULLUP`, active `LOW` to `GND`. |
| **LED Ring** | `LED_PIN` | `GPIO7` | `24× WS2812B` (`RMT`). Avoids DevKitC-1 onboard RGB LEDs (`GPIO38`/`GPIO48`). |
| **I2C *(Reserved)*** | `I2C_SDA_PIN` | `GPIO8` | Reserved for future capacitive touch or environmental sensors. |
| **I2C *(Reserved)*** | `I2C_SCL_PIN` | `GPIO9` | Reserved I2C clock. |
| **ST7789 TFT** | `TFT_CS` | `GPIO10` | Native `FSPI` (`SPI2`) IOMUX `FSPICS0`. |
| **Shared SPI** | `TFT_MOSI` / `SD_MOSI_PIN` | `GPIO11` | Native `FSPI` IOMUX `FSPID`. |
| **Shared SPI** | `TFT_SCLK` / `SD_SCK_PIN` | `GPIO12` | Native `FSPI` IOMUX `FSPICLK`. **Safe on ESP32-S3** (not a flash strap). |
| **MicroSD *(Opt.)*** | `SD_MISO_PIN` | `GPIO13` | Native `FSPI` IOMUX `FSPIQ`. External `10 kΩ` pull-up to `3.3 V` recommended. |
| **ST7789 TFT** | `TFT_DC` | `GPIO14` | Non-strapping Data / Command. |
| **ST7789 TFT** | `TFT_RST` | `GPIO15` | Non-strapping Reset. |
| **MicroSD *(Opt.)*** | `SD_CS_PIN` | `GPIO16` | Non-strapping Chip Select (avoids Classic `GPIO5` boot-strap caveats). |
| **Buzzer** | `BUZZER_PIN` | `GPIO17` | Idles `HIGH`, pulsed via `tone()` / `noTone()`. |
| **Speaker Amp *(Opt.)*** | `I2S_AMP_EN_PIN` | `GPIO18` | `MAX98357A SD_MODE` enable (active `HIGH`); external `100 kΩ` pull-down to `GND` required. |
| **I2S Audio *(Opt.)*** | `I2S_BCLK_PIN` | `GPIO21` | `I2S_NUM_0` GPIO Matrix `BCLK`. |
| **I2S Audio *(Opt.)*** | `I2S_LRCLK_PIN` | `GPIO40` | `I2S_NUM_0` GPIO Matrix Word Select (`LRC` / `WS`). |
| **I2S Audio *(Opt.)*** | `I2S_DOUT_PIN` | `GPIO41` | `I2S_NUM_0` GPIO Matrix Data Out (`DIN`). |
| **Touch *(Reserved)*** | `TOUCH_INT_PIN` | `GPIO42` | Reserved capacitive touch interrupt (`MTMS`, header `J3` pin 6). Keeps `GPIO38` free for `DevKitC-1 v1.1` onboard RGB LED. Setting `-1` + I2C polling over `GPIO8`/`GPIO9` is also supported for touch chips without an interrupt line. |
| **MicroSD Card Detect** | `SD_CD_PIN` | `-1` *(Disabled)* | Disabled by default: SPI MicroSD detects cards via `SD.begin()` / `SD.cardType()`, and standard hobby SPI SD modules omit a `CD` pin, freeing `GPIO42` for `TOUCH_INT_PIN`. |

### Forbidden & Reserved ESP32-S3 System Pins
- **`GPIO26–GPIO32`:** Internal SPI Flash / MSPI bus (**not broken out / forbidden**).
- **`GPIO33–GPIO37`:** Internal **8 MB Octal SPI PSRAM** (`SPIIO4–SPIIO7`, `SPIDQS`) on `N16R8` (**strictly forbidden** — note that `GPIO35`, `GPIO36`, and `GPIO37` appear on `ESP32-S3-DevKitC-1 v1.1` header `J3` but must NEVER be wired to peripherals).
- **`GPIO19`, `GPIO20`:** Native USB Full-Speed PHY (`D-` / `D+`) for USB-C CDC/JTAG (`build_s3.sh` sets `USBMode=hwcdc,CDCOnBoot=cdc`, routing `Serial` over this USB port).
- **`GPIO43`, `GPIO44`:** Hardware `UART0` (`TX0` / `RX0` bridged to `CP2102N`/`CH343` on the `UART` USB-C port). Pass `CDCOnBoot=default` in `DESKFLOW_S3_FQBN` if you prefer `Serial` over `UART`.
- **`GPIO0`, `GPIO3`, `GPIO45`, `GPIO46`:** Boot / JTAG / `VDD_SPI` / ROM log strapping pins (kept free).
- **`GPIO38`:** Onboard WS2812 RGB LED on **`ESP32-S3-DevKitC-1 v1.1`** (kept unassigned and guarded by compile-time `#error`).
- **`GPIO39`:** External JTAG `MTCK` (pulses `HIGH` briefly after reset unless `DIS_PAD_JTAG` eFuse is blown).
- **`GPIO47`, `GPIO48`:** Left unassigned because both sit in the `VDD_SPI` power domain (`1.8 V` on future `N32R16V` modules) and `GPIO48` hosts **`ESP32-S3-DevKitC-1 v1.0`**'s onboard RGB LED.
- **`GPIO11–GPIO20` (Analog):** `ADC2` shares radio hardware with Wi-Fi and cannot perform analog reads reliably during Wi-Fi activity (`GPIO1` on `ADC1` is used instead; digital I/O on `GPIO11–18` works normally).
- **DevKit Revision & Clone Compatibility Note:** Official `ESP32-S3-DevKitC-1 v1.1` maps the onboard RGB LED to `GPIO38`, `v1.0` maps it to `GPIO48`, and third-party `N16R8` clones vary in USB-UART bridge (`CH343` vs `CP2102N`), VBUS protection diodes, and silkscreen markings — inspect your specific PCB before soldering.

---

## 4. Memory Architecture & RAM Expansion Summary

- **Scalable Allocation:** [`MemoryManager`](../../../firmware-esp32/deskflow_s3/memory_manager.h) separates DMA/ISR-critical **Internal SRAM** (`MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA`) from large buffers in **Onboard PSRAM** (`MALLOC_CAP_SPIRAM`) and includes `allocateExternal()` for future `> 8 MB` boards.
- **Immediate N16R8 Utilization:** `300 KiB` PSRAM double/differential display canvas (`S3DisplayManager` + `7,680 B` internal DMA bounce buffer), single-pass `160 KiB` PSRAM screenshot encoder, `32 KiB+` PSRAM MQTT JSON parser, optional `256 KiB` PSRAM audio ring buffer, and optional `64 KiB` PSRAM SD cache.
- **Can You Add More PSRAM to N16R8?** **No** — the 8 MB PSRAM die is co-packaged inside `ESP32-S3R8` on the sole `SPICS1` bus. Future PCBs requiring more RAM must move to **`ESP32-S3-WROOM-2-N32R16V` (`16 MB` PSRAM)** or a bare **`ESP32-S3` SoC + `APS25608N` (`~28–31 MB` mapped PSRAM)**. See [`esp32_s3_ram_expansion.md`](../esp32_s3_ram_expansion.md).

---

## 5. Build & Flash Commands

```bash
# Default ESP32-S3 N16R8 build (PSRAM framebuffer enabled; optional SD/Audio off)
./firmware-esp32/scripts/build_s3.sh

# Enable MicroSD + I2S Audio + External Speaker
EXTRA_FLAGS="-DDESKFLOW_ENABLE_SDCARD=1 -DDESKFLOW_ENABLE_AUDIO=1 -DDESKFLOW_ENABLE_EXTERNAL_SPEAKER=1" \
  ./firmware-esp32/scripts/build_s3.sh

# Flash via USB-C
arduino-cli upload -p /dev/ttyACM0 \
  --fqbn esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,FlashMode=qio,PartitionScheme=default_16MB,CPUFreq=240,USBMode=hwcdc,CDCOnBoot=cdc \
  firmware-esp32/deskflow_s3
```
