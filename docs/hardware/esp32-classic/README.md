# DeskFlow ESP32 Classic (`ESP32-WROOM-32`) Hardware Guide

**Firmware Target:** [`firmware-esp32/khkt/khkt.ino`](../../../firmware-esp32/khkt/khkt.ino)  
**Hardware Header:** [`firmware-esp32/khkt/hardware_config.h`](../../../firmware-esp32/khkt/hardware_config.h)  
**Validation Status:** Core hardware (`ST7789`, `24× WS2812B`, `3× buttons`, `buzzer`, `GPIO34` battery ADC) is verified in existing station firmware. MicroSD and I2S audio/speaker are reservation-ready (`DESKFLOW_ENABLE_* = 0` by default; host-stub tested, physical bench verification pending).

---

## 1. Specifications

| Parameter | Value |
|---|---|
| **MCU** | Classic `ESP32-WROOM-32` (Dual-Core Xtensa LX6, `240 MHz`) — **NOT ESP32-S3** |
| **Flash** | `4 MB` SPI Flash (`PartitionScheme=min_spiffs` required) |
| **RAM** | `~520 KB` internal SRAM (`~160–220 KB` typical free heap after Wi-Fi/SoftAP/MQTT init; **no PSRAM**) |
| **Display** | `ST7789` `240×320` portrait IPS TFT (`SPI` @ `80 MHz`, or `40 MHz` when sharing VSPI with MicroSD; backlight fixed at `3.3 V`) |
| **Lighting & Audio** | `24× WS2812B` RGB LED ring (`NEO_GRB + NEO_KHZ800`), passive/active buzzer, optional `MAX98357A` mono I2S + `4 Ω` speaker |
| **Connectivity** | Wi-Fi `802.11 b/g/n` (`WIFI_AP_STA`: SoftAP `DeskFlow-Station` + multi-SSID STA), plain MQTT (`PubSubClient`), local HTTP portal (`WebServer :80`), HTTPS OTA/pair-code/screenshot |

---

## 2. Visual Diagrams

- **Full Wiring Walkthrough:** [wiring.md](wiring.md)

### Hardware Overview
![DeskFlow ESP32 Classic Hardware Overview](overview.png)

*(Vector source: [overview.svg](overview.svg))*

---

## 3. Verified GPIO Pin Map

| Peripheral | Signal | GPIO | Notes |
|---|---|---|---|
| **ST7789 TFT** | `SCK` (`TFT_SCLK`) | `GPIO18` | Shared `VSPI` clock (`80 MHz` default; `40 MHz` when `DESKFLOW_ENABLE_SDCARD=1`). |
| **ST7789 TFT** | `MOSI` (`TFT_MOSI`) | `GPIO23` | Shared `VSPI` data out. |
| **ST7789 TFT** | `CS` (`TFT_CS`) | `GPIO21` | Dedicated TFT chip select (`ACTIVE LOW`). |
| **ST7789 TFT** | `DC` (`TFT_DC`) | `GPIO19` | Data / Command line. |
| **ST7789 TFT** | `RST` (`TFT_RST`) | `GPIO4` | Hardware reset pin. |
| **Tactile Buttons** | `BTN_PLAY` | `GPIO14` | `INPUT_PULLUP`, active `LOW` to `GND`. |
| **Tactile Buttons** | `BTN_NEXT` | `GPIO27` | `INPUT_PULLUP`, active `LOW` to `GND`. |
| **Tactile Buttons** | `BTN_PREV` | `GPIO26` | `INPUT_PULLUP`, active `LOW` to `GND`. |
| **LED Ring** | `LED_PIN` | `GPIO2` | `24× WS2812B` data (`5 V` ring rail). Strapping pin (`BOOT` LED); do not pull `HIGH` at boot. |
| **Buzzer** | `BUZZER_PIN` | `GPIO32` | Idles `HIGH` in `initBuzzer()`/`stopBuzzer()`, pulsed via `tone()`/`noTone()`. |
| **Battery ADC** | `PIN_BATTERY` | `GPIO34` | `ADC1_CH6` input-only (`ADC_11db`, 12-bit) across `2:1` equal-value divider (`* 2.0f`). |
| **MicroSD *(Opt.)*** | `SD_CS_PIN` | `GPIO5` | Strapping pin (`VSPI CS0`). Requires external `10 kΩ` pull-up to `3.3 V` and NO pull-down. |
| **MicroSD *(Opt.)*** | `SD_SCK_PIN` | `GPIO18` | Shared with `TFT_SCLK` (`VSPI`). |
| **MicroSD *(Opt.)*** | `SD_MOSI_PIN` | `GPIO23` | Shared with `TFT_MOSI` (`VSPI`). |
| **MicroSD *(Opt.)*** | `SD_MISO_PIN` | `GPIO13` | Reassigned from `GPIO19` (`TFT_DC`). External `10 kΩ` pull-up to `3.3 V` recommended. |
| **I2S Audio *(Opt.)*** | `I2S_BCLK_PIN` | `GPIO33` | Reassigned from `GPIO26` (`BTN_PREV`). `I2S_NUM_0` GPIO Matrix. |
| **I2S Audio *(Opt.)*** | `I2S_LRCLK_PIN` | `GPIO25` | `I2S_NUM_0` Word Select (`WS`/`LRC`). |
| **I2S Audio *(Opt.)*** | `I2S_DOUT_PIN` | `GPIO22` | `I2S_NUM_0` Serial Data Out (`DIN` on `MAX98357A`). |
| **Speaker Amp *(Opt.)*** | `I2S_AMP_EN_PIN` | `GPIO17` | Reassigned from `GPIO21` (`TFT_CS`). Active `HIGH` (`SD_MODE`); add `100 kΩ` pull-down to `GND`. |

### Restricted / Forbidden Classic Pins
- **`GPIO6–GPIO11`:** Connected internally to ESP32-WROOM-32 SPI Flash (**forbidden**; enforced by `#error`).
- **`GPIO12` (`MTDI`):** Flash voltage strapping pin (`3.3 V` vs `1.8 V`); intentionally kept unassigned.
- **`GPIO1`, `GPIO3` (`UART0`):** Reserved for USB-Serial console and flashing.
- **`GPIO0`, `GPIO15`:** Boot / ROM-log strapping pins (avoided for peripherals).
- **`GPIO34–GPIO39`:** Input-only GPIOs without internal pull-up or pull-down resistors.

---

## 4. Power, Peripherals & Known Limitations

- **Power Supply:** Never power `24× WS2812B` LEDs or `MAX98357A` `VIN` from the DevKit's onboard `3.3 V` regulator. Supply `5 V` (`>= 2 A` recommended with speaker + LEDs active), `100 µF–470 µF + 100 nF` decoupling at `MAX98357A VIN`, and `10 µF + 100 nF` at MicroSD `3.3 V`.
- **Memory Constraints:** No PSRAM means screenshots render in **8 passes** of a `40`-line (`19.2 KB`) strip (`captureAndUploadScreenshot()` in [`extra_views.h`](../../../firmware-esp32/khkt/extra_views.h)) while disconnecting MQTT before HTTPS upload, and continuous audio streaming must account for `loop()` blocking Wi-Fi scans (`autoConnectMultiWiFi()`), MQTT connects, and full-screen SPI redraws.
- **No Touchscreen / No DHT Sensor:** Neither capacitive touch nor `DHT11`/`DHT22` exists in [`khkt.ino`](../../../firmware-esp32/khkt/khkt.ino).

---

## 5. Build & Flash Commands

```bash
# Build via helper script
./firmware-esp32/scripts/build_classic.sh

# Or direct arduino-cli command
arduino-cli compile \
  --fqbn esp32:esp32:esp32:PartitionScheme=min_spiffs \
  firmware-esp32/khkt --output-dir artifacts/firmware-classic

# Enable optional MicroSD + I2S Speaker hardware flags
arduino-cli compile \
  --fqbn esp32:esp32:esp32:PartitionScheme=min_spiffs \
  --build-property "compiler.cpp.extra_flags=-DDESKFLOW_ENABLE_SDCARD=1 -DDESKFLOW_ENABLE_AUDIO=1 -DDESKFLOW_ENABLE_EXTERNAL_SPEAKER=1" \
  --build-property "compiler.c.extra_flags=-DDESKFLOW_ENABLE_SDCARD=1 -DDESKFLOW_ENABLE_AUDIO=1 -DDESKFLOW_ENABLE_EXTERNAL_SPEAKER=1" \
  firmware-esp32/khkt
```
