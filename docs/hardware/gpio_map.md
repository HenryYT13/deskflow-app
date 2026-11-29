# DeskFlow Station — ESP32-WROOM-32 GPIO Pin Map & Restrictions

**Target MCU:** Classic **ESP32-WROOM-32** (NodeMCU / ESP32 DevKit, **NOT ESP32-S3**)  
**Canonical Pin Header:** [`firmware-esp32/khkt/hardware_config.h`](../../firmware-esp32/khkt/hardware_config.h)

---

## 1. Active & Reserved GPIO Summary

| GPIO | Macro | Function / Subsystem | Direction | Boot / Hardware Notes |
|---|---|---|---|---|
| **GPIO2** | `LED_PIN` | 24× WS2812B LED Ring Data (`NEO_GRB`) | Output | **Existing hardware.** Strapping pin & DevKit onboard LED; must not be pulled HIGH externally at boot. *(Note: earlier planning notes mentioned GPIO12, while `khkt.ino` wires LEDs to GPIO2; preserved as GPIO2 for original hardware.)* |
| **GPIO4** | `TFT_RST` | ST7789 240×320 TFT Reset | Output | **Existing hardware.** |
| **GPIO5** | `SD_CS_PIN` | MicroSD SPI Chip Select (`CS`) | Output | **Reserved (`DESKFLOW_ENABLE_SDCARD`).** Hardware VSPI `CS0` strapping pin (internal pull-up). Requires external 10 kΩ pull-up to `3.3V` and no pull-down so boot levels remain HIGH and the card stays deselected. |
| **GPIO13** | `SD_MISO_PIN` | MicroSD SPI `MISO` (GPIO Matrix) | Input | **Reserved (`DESKFLOW_ENABLE_SDCARD`).** Replaces conflicting proposed `GPIO19` (`TFT_DC`). Non-strapping; supports internal pull-up. |
| **GPIO14** | `BTN_PLAY` | Tactile Button `PLAY` (`INPUT_PULLUP`) | Input | **Existing hardware.** Active LOW. |
| **GPIO17** | `I2S_AMP_EN_PIN` | MAX98357A `SD_MODE` Amplifier Enable | Output | **Reserved (`DESKFLOW_ENABLE_AUDIO` + `DESKFLOW_ENABLE_EXTERNAL_SPEAKER`).** Replaces conflicting proposed `GPIO21` (`TFT_CS`). Active HIGH; external 100 kΩ pull-down keeps amp muted during reset. |
| **GPIO18** | `TFT_SCLK` / `SD_SCK_PIN` | Shared VSPI Clock (`SCK`) | Output | **Existing hardware + Shared MicroSD SPI.** |
| **GPIO19** | `TFT_DC` | ST7789 Data / Command (`D/C`) | Output | **Existing hardware.** *(Conflict prevented assigning SD MISO here.)* |
| **GPIO21** | `TFT_CS` | ST7789 SPI Chip Select (`CS`) | Output | **Existing hardware.** *(Conflict prevented assigning I2S Amp Enable here.)* |
| **GPIO22** | `I2S_DOUT_PIN` | MAX98357A I2S `DIN` (`DATA OUT`) | Output | **Reserved (`DESKFLOW_ENABLE_AUDIO`).** Non-strapping, GPIO Matrix routed. |
| **GPIO23** | `TFT_MOSI` / `SD_MOSI_PIN` | Shared VSPI `MOSI` | Output | **Existing hardware + Shared MicroSD SPI.** |
| **GPIO25** | `I2S_LRCLK_PIN` | MAX98357A I2S `LRC` (`LRCLK / WS`) | Output | **Reserved (`DESKFLOW_ENABLE_AUDIO`).** Non-strapping, GPIO Matrix routed. |
| **GPIO26** | `BTN_PREV` | Tactile Button `PREV` (`INPUT_PULLUP`) | Input | **Existing hardware.** Active LOW. *(Conflict prevented assigning I2S BCLK here.)* |
| **GPIO27** | `BTN_NEXT` | Tactile Button `NEXT` (`INPUT_PULLUP`) | Input | **Existing hardware.** Active LOW. |
| **GPIO32** | `BUZZER_PIN` | Piezo / Active Buzzer | Output | **Existing hardware.** |
| **GPIO33** | `I2S_BCLK_PIN` | MAX98357A I2S `BCLK` | Output | **Reserved (`DESKFLOW_ENABLE_AUDIO`).** Replaces conflicting proposed `GPIO26` (`BTN_PREV`). Non-strapping, GPIO Matrix routed. |
| **GPIO34** | `PIN_BATTERY` | Battery Voltage Divider ADC (`ADC1_CH6`) | Input-only | **Existing hardware.** 12-bit ADC (`ADC_11db`), 2:1 resistor divider. |

---

## 2. Unassigned, Restricted & Forbidden Pins (ESP32-WROOM-32)

| GPIO | Restriction / Status | Reason |
|---|---|---|
| **GPIO0** | **Reserved / Avoid** | Boot-mode strapping pin (`LOW` = UART Download Mode) + DevKit `BOOT` button. |
| **GPIO1, GPIO3** | **In Use (`UART0`)** | USB-to-Serial `TX0` / `RX0` (`Serial` @ 115200 baud & flashing). |
| **GPIO6 – GPIO11** | **FORBIDDEN** | Connected internally on ESP32-WROOM-32 to QIO/DIO SPI Flash. Using any of these causes crashes or boot failure. |
| **GPIO12** | **Reserved / Avoid (`MTDI`)** | Strapping pin setting `VDD_SDIO` flash voltage (`HIGH` = 1.8V, `LOW` = 3.3V). Pulling HIGH at boot bricks flash boot on standard 3.3V WROOM-32 modules. Preserved unassigned per safety rules. |
| **GPIO15** | **Caution (`MTDO`)** | Strapping pin (ROM boot log silence when LOW). Avoided in expansion allocations. |
| **GPIO16** | **Free (Bidirectional)** | Safe non-strapping GPIO on ESP32-WROOM-32 (no PSRAM on WROOM-32). Available for future backlight PWM (`TFT_BLK`) or UART2. |
| **GPIO35, GPIO36, GPIO39** | **Free (Input-only)** | `ADC1` input-only pins **without internal pull-up or pull-down resistors**. Suitable only for future analog sensors or externally pulled-up switches (e.g., SD Card Detect `CD`). |

---

## 3. Audit of Proposed vs. Final Expansion Pins

Three proposed expansion pins conflicted directly with existing wired hardware in [`khkt.ino`](../../firmware-esp32/khkt/khkt.ino) and were reassigned cleanly:

1. **MicroSD `MISO`:** Proposed `GPIO19` → **Conflict with `TFT_DC` (`GPIO19`)** → Reassigned to **`GPIO13`** (non-strapping, internal pull-up capable, avoids floating input-only `GPIO35`).
2. **I2S `BCLK`:** Proposed `GPIO26` → **Conflict with `BTN_PREV` (`GPIO26`)** → Reassigned to **`GPIO33`** (non-strapping output-capable GPIO).
3. **I2S `AMP_EN`:** Proposed `GPIO21` → **Conflict with `TFT_CS` (`GPIO21`)** → Reassigned to **`GPIO17`** (non-strapping output-capable GPIO on WROOM-32).

Compile-time `#error` guards in [`hardware_config.h`](../../firmware-esp32/khkt/hardware_config.h) enforce all restrictions automatically on every build.
