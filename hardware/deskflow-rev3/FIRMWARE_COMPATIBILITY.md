# DeskFlow Rev 3.0 — Firmware GPIO Compatibility Verification

> **Verified Against:** `firmware-esp32/deskflow_s3/s3_hardware_config.h` (both `origin/main` `ee06bad` and local branch; zero GPIO pin differences) and `firmware-esp32/deskflow_s3/deskflow_s3.ino`.  
> **Target Module:** `ESP32-S3-WROOM-1U-N16R8` (`C3013946`, 16 MB QSPI Flash, 8 MB 3.3 V OPI PSRAM, external U.FL antenna).  
> **Required Build Flag:** Compile with `-DDESKFLOW_CUSTOM_PCB_REV2_1=1` (enables `DESKFLOW_TOUCH_PANEL_TTP223=1` Active-HIGH touch inputs on `GPIO4/5/6` and `PWR_FAIL_PIN=38`).

---

## 1. Complete Pin-to-Net Verification Matrix

| Subsystem | Firmware Macro (`s3_hardware_config.h`) | ESP32-S3 GPIO | `U1` Module Pad | PCB Net (`rev 37`) | Connector & Pin | External Conditioning Verified |
| :--- | :--- | :---: | :---: | :--- | :--- | :--- |
| **TFT ST7789** | `TFT_CS` | `GPIO10` | 18 | `TFT_CS` | `J2` Pin 7 | Native FSPI CS0 |
| | `TFT_MOSI` | `GPIO11` | 19 | `SPI_MOSI` | `J2` Pin 4 | Shared FSPI MOSI (`80 MHz` / `40 MHz` w/ SD) |
| | `TFT_SCLK` | `GPIO12` | 20 | `SPI_SCK` | `J2` Pin 3 | Shared FSPI SCK (non-strap on S3) |
| | `TFT_DC` | `GPIO14` | 22 | `TFT_DC` | `J2` Pin 6 | Direct 3.3 V |
| | `TFT_RST` | `GPIO15` | 8 | `TFT_RST` | `J2` Pin 5 | Direct 3.3 V |
| | `TFT_BLK` | `GPIO2` | 38 | `TFT_BLK` | `J2` Pin 8 (`TFT_BLK_OUT`) | `Q3` (`AO3400A`) + `Q2` (`AO3401A`) high-side PWM switch (`R27 100 Ω`, `R28 100 kΩ` PD, `R29 10 kΩ` PU) |
| **3× TTP223 Touch** | `BTN_PLAY` / `TOUCH_PLAY` | `GPIO4` | 4 | `TOUCH_PLAY` | `J3` Pin 3 (`1×5`) | `R30 100 kΩ` PD (Active-HIGH `AHLB=0, TOG=0`) |
| | `BTN_NEXT` / `TOUCH_NEXT` | `GPIO5` | 5 | `TOUCH_NEXT` | `J3` Pin 4 (`1×5`) | `R31 100 kΩ` PD |
| | `BTN_PREV` / `TOUCH_PREV` | `GPIO6` | 6 | `TOUCH_PREV` | `J3` Pin 5 (`1×5`) | `R32 100 kΩ` PD |
| **MicroSD SPI** | `SD_CS_PIN` | `GPIO16` | 9 | `SD_CS` | `J4` Pin 1 | `R33 10 kΩ` PU to `3V3_MCU` |
| | `SD_SCK_PIN` | `GPIO12` | 20 | `SPI_SCK` | `J4` Pin 2 | Shared FSPI SCK (`25 MHz`) |
| | `SD_MOSI_PIN` | `GPIO11` | 19 | `SPI_MOSI` | `J4` Pin 3 | Shared FSPI MOSI |
| | `SD_MISO_PIN` | `GPIO13` | 21 | `SPI_MISO` | `J4` Pin 4 | `R34 10 kΩ` PU to `3V3_MCU` |
| **MAX98357A I2S** | `I2S_AMP_EN_PIN` | `GPIO18` | 11 | `I2S_AMP_EN` | `J5` Pin 3 (`SD_MODE`) | `R35 100 kΩ` PD (pop-free boot mute, Active-HIGH) |
| | `I2S_DOUT_PIN` | `GPIO41` | 34 | `I2S_DOUT` | `J5` Pin 4 (`DIN`) | Direct 3.3 V |
| | `I2S_BCLK_PIN` | `GPIO21` | 23 | `I2S_BCLK` | `J5` Pin 5 (`BCLK`) | Direct 3.3 V |
| | `I2S_LRCLK_PIN` | `GPIO40` | 33 | `I2S_LRCLK` | `J5` Pin 6 (`LRC`) | Direct 3.3 V |
| **24× WS2812B** | `LED_PIN` | `GPIO7` | 7 | `LED_DATA_3V3` | `J6` Pin 2 (`LED_DATA_5V`) | `R37 100 kΩ` PD → `U6` (`SN74AHCT1G125`) 5 V level shifter → `R36 330 Ω` |
| **Piezo Buzzer** | `BUZZER_PIN` | `GPIO17` | 10 | `BUZZER_PWM` | `J7` Pin 2 (`BUZZER_IO`) | `R38 10 kΩ` PU (Active-LOW safe boot) + `R39 100 Ω` series |
| **UART0 + I2C** | `UART0_TX` / `UART0_RX` | `GPIO43` / `44` | 37 / 36 | `UART0_TX` / `RX` | `J8` Pins 3, 4 | Console / external USB-UART header |
| | `I2C_SDA_PIN` / `I2C_SCL_PIN` | `GPIO8` / `9` | 12 / 17 | `I2C_SDA` / `SCL` | `J8` Pins 5, 6 | Reserved expansion bus (no IP5306 I2C driver in firmware) |
| **Battery ADC** | `PIN_BATTERY` | `GPIO1` | 39 | `VBAT_ADC` | From `VBAT_PMIC` | `R8/R9` `100 kΩ/100 kΩ` 2:1 divider + `C7 100 nF` (ADC1_CH0, Wi-Fi-safe) |
| **Brownout IRQ** | `PWR_FAIL_PIN` | `GPIO38` | 31 | `PWR_FAIL_N` | From `U5` (`TPS2116 ST`) | Open-drain LOW on main-rail loss + `R25 10 kΩ` PU to `3V3_MCU` |
| **Native USB** | `USBMode=hwcdc` | `GPIO19` / `20` | 13 / 14 | `USB_DM_MCU` / `DP` | `J1` USB-C (via `R5/R6 22 Ω`) | `Z_diff = 93 Ω`, `1.34 mm` skew; `D1 SRV05-4` ESD |
| **Reset / Boot** | `EN` / `GPIO0` | `EN` / `GPIO0` | 3 / 27 | `MCU_EN` / `MCU_BOOT` | `SW1` / `SW2` | `R1/R2 10 kΩ` PU, `C1 1 µF`, `C2 100 nF` |

---

## 2. Restricted ESP32-S3 System Pins — Verified 100% Clear
- **MSPI Flash (`GPIO26–32`) & Octal PSRAM (`GPIO33–37`):** Completely unconnected to peripherals (`NC`).
- **Strapping Pins (`GPIO0`, `GPIO3`, `GPIO45`, `GPIO46`):** `GPIO0` used strictly for `SW2 BOOT` with `10 kΩ` pull-up; `GPIO3/45/46` left `NC`.
- **1.8 V / High-Glitch Risk Pins (`GPIO39`, `GPIO47`, `GPIO48`):** Left `NC`.
- **Note on `TOUCH_INT_PIN` (`GPIO42`):** Left `NC` on Rev 3.0 because `J3` uses 3× discrete `TTP223` channels (`GPIO4/5/6`), not an I2C touch controller.
- **Note on `IP5306`:** Verified `deskflow_s3.ino` has **no** `Wire.begin()` or `IP5306` I2C telemetry driver; standard non-I2C `IP5306` (`C181692`) is 100% firmware-compatible.
