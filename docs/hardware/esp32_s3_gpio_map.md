# DeskFlow ESP32-S3 N16R8 Dedicated GPIO Map

**Target Board:** `ESP32-S3-WROOM-1-N16R8` (`16 MB` Flash, `8 MB` Octal PSRAM)  
**Canonical Header:** [`firmware-esp32/deskflow_s3/s3_hardware_config.h`](../../firmware-esp32/deskflow_s3/s3_hardware_config.h)

---

## 1. Active & Expansion GPIO Assignments

| GPIO | Macro | Function / Subsystem | Direction | ESP32-S3 Hardware Notes |
|---|---|---|---|---|
| **GPIO1** | `PIN_BATTERY` | Battery Voltage Divider (`ADC1_CH0`) | Input (Analog) | On `ADC1` (`GPIO1–GPIO10`) — **never blocked by Wi-Fi** (unlike `ADC2`). |
| **GPIO2** | `TFT_BLK` | ST7789 Backlight PWM (`LEDC`) | Output | Optional LEDC dimming (`HIGH` at boot; set `-1` if tied to 3.3V). |
| **GPIO4** | `BTN_PLAY` | Tactile Button `PLAY` (`INPUT_PULLUP`) | Input | Safe `RTC/GPIO` (active LOW). |
| **GPIO5** | `BTN_NEXT` | Tactile Button `NEXT` (`INPUT_PULLUP`) | Input | Safe `RTC/GPIO` (active LOW). |
| **GPIO6** | `BTN_PREV` | Tactile Button `PREV` (`INPUT_PULLUP`) | Input | Safe `RTC/GPIO` (active LOW). |
| **GPIO7** | `LED_PIN` | 24× WS2812B LED Ring (`RMT`) | Output | Avoids DevKitC-1 onboard RGB LED contention (`GPIO38`/`GPIO48`). |
| **GPIO8** | `I2C_SDA_PIN` | Reserved I2C `SDA` (Touch / Sensors) | Bidirectional | Standard Wire `SDA` for future capacitive touch / sensors. |
| **GPIO9** | `I2C_SCL_PIN` | Reserved I2C `SCL` (Touch / Sensors) | Output / Bidir | Standard Wire `SCL`. |
| **GPIO10** | `TFT_CS` | ST7789 SPI Chip Select | Output | Native `FSPI` (`SPI2`) IOMUX `FSPICS0`. |
| **GPIO11** | `TFT_MOSI` / `SD_MOSI_PIN` | Shared `FSPI` `MOSI` | Output | Native `FSPI` IOMUX `FSPID` (`80 MHz`-capable routing). |
| **GPIO12** | `TFT_SCLK` / `SD_SCK_PIN` | Shared `FSPI` `SCK` | Output | Native `FSPI` IOMUX `FSPICLK`. **Safe on ESP32-S3** (not a flash strap). |
| **GPIO13** | `SD_MISO_PIN` | MicroSD `MISO` | Input | Native `FSPI` IOMUX `FSPIQ`. Recommend external `10 kΩ` pull-up to 3.3V. |
| **GPIO14** | `TFT_DC` | ST7789 Data / Command | Output | Non-strapping GPIO. |
| **GPIO15** | `TFT_RST` | ST7789 Reset | Output | Non-strapping GPIO. |
| **GPIO16** | `SD_CS_PIN` | MicroSD SPI Chip Select | Output | Dedicated **non-strapping** CS (eliminates Classic `GPIO5` boot-strap risk). |
| **GPIO17** | `BUZZER_PIN` | Piezo / Active Buzzer | Output | PWM/tone capable, non-strapping. |
| **GPIO18** | `I2S_AMP_EN_PIN` | MAX98357A `SD_MODE` Enable | Output | Active HIGH; add `100 kΩ` pull-down to GND for pop-free reset hold-off. |
| **GPIO21** | `I2S_BCLK_PIN` | MAX98357A I2S `BCLK` | Output | GPIO Matrix routed (`I2S_NUM_0`), zero reset glitch. |
| **GPIO38** | — *(DevKit Reserved)* / `PWR_FAIL_PIN` *(Rev 2.1 PCB)* | DevKitC-1 v1.1 Onboard RGB / Power-Loss Flag (`~ST`) | Input (Rev 2.1) | Guarded unused (`DF_S3_IS_DEVKIT_RGB_V1_1`) on stock DevKitC-1 v1.1; when `DESKFLOW_CUSTOM_PCB_REV2_1=1`, assigned to `PWR_FAIL_PIN` (`TPS2116 ST` active-LOW open-drain w/ `10 kΩ` pull-up to `+3V3_MCU`). |
| **GPIO40** | `I2S_LRCLK_PIN` | MAX98357A I2S `LRC` (`WS`) | Output | GPIO Matrix routed (`I2S_NUM_0`). |
| **GPIO41** | `I2S_DOUT_PIN` | MAX98357A I2S `DIN` (`DATA`) | Output | GPIO Matrix routed (`I2S_NUM_0`). |
| **GPIO42** | `TOUCH_INT_PIN` | Reserved Touch Interrupt (`MTMS`) | Input | Safe header `J3` pin (`SD_CD_PIN = -1` disables optional card-detect switch; touch polling over `GPIO8/9` also works if set `-1`). |

> **DevKit Revision & Clone Note:** Official `ESP32-S3-DevKitC-1 v1.1` puts the onboard addressable RGB LED on **`GPIO38`** (`v1.0` uses **`GPIO48`**). Both `GPIO38` and `GPIO48` are kept unassigned and guarded by compile-time `#error` checks. Third-party N16R8 clone boards may vary in RGB LED wiring, USB-UART chip (`CH343` vs `CP2102N`), or header labels — verify your physical board before wiring.

---

## 2. Reserved, Restricted & Forbidden ESP32-S3 Pins

| GPIO | Restriction / Role | Technical Reason |
|---|---|---|
| **GPIO0, GPIO3, GPIO45, GPIO46** | **Strapping Pins (Avoid Driving)** | `GPIO0` (Boot mode), `GPIO3` (JTAG source), `GPIO45` (`VDD_SPI` voltage `LOW=3.3V`), `GPIO46` (ROM log/boot). Guarded by compile-time `#error`. |
| **GPIO11–GPIO20 (Analog)** | **`ADC2` Wi-Fi Contention** | Never assign analog sensors (`PIN_BATTERY`) to `ADC2` while Wi-Fi is active; digital I/O on `11–18` is unaffected. |
| **GPIO19, GPIO20** | **Reserved Native USB-C** | Internal Full-Speed USB PHY `D-` (`GPIO19`) / `D+` (`GPIO20`) for USB CDC/JTAG (`USBMode=hwcdc,CDCOnBoot=cdc`). Guarded against peripheral reuse. |
| **GPIO26 – GPIO32** | **FORBIDDEN (`MSPI Flash`)** | Internal SPI Flash/MSPI bus; not exposed on `WROOM-1-N16R8`. Guarded by `#error`. |
| **GPIO33 – GPIO37** | **FORBIDDEN (`Octal PSRAM`)** | Internal Octal SPI PSRAM (`SPIIO4–SPIIO7`, `SPIDQS`) on `N16R8` (`GPIO35–37` are physically present on header `J3` of DevKitC-1 v1.1 but strictly reserved for internal memory). Using these crashes memory/boot. Guarded by `#error`. |
| **GPIO38** | **Reserved (`DevKitC-1 v1.1 RGB LED`)** | Onboard addressable WS2812 RGB LED on official `ESP32-S3-DevKitC-1 v1.1`. Guarded by `#error` (`DF_S3_IS_DEVKIT_RGB_V1_1`). |
| **GPIO39** | **Avoided (`MTCK`)** | Pulses `HIGH` briefly after reset when JTAG pad gating is active. |
| **GPIO43, GPIO44** | **Reserved (`UART0`)** | Hardware `TX0`/`RX0` console & USB-UART bridge (`CP2102N`/`CH343`). Guarded by `#error`. |
| **GPIO47, GPIO48** | **Avoided (`VDD_SPI` Domain & `v1.0` RGB)** | Tied to `VDD_SPI` power domain (`1.8 V` on future `-R16V` modules) and `DevKitC-1 v1.0` onboard WS2812 (`GPIO48`). Leaving them unused preserves `3.3 V`/`1.8 V` migration and `v1.0`/`v1.1` compatibility. |
