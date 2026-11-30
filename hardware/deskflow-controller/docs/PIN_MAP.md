# DeskFlow Controller Rev 2.1 — ESP32-S3-N16R8 Pin Map

**Canonical Firmware Header:** [`firmware-esp32/deskflow_s3/s3_hardware_config.h`](../../../firmware-esp32/deskflow_s3/s3_hardware_config.h) (`DESKFLOW_CUSTOM_PCB_REV2_1=1`)  
All Stage 2/2.0 firmware peripheral pin assignments are preserved identically, with **`GPIO38`** added cleanly as `PWR_FAIL_PIN` on Rev 2.1 custom PCBs.

| Module Pad | GPIO | Hierarchical Net | Subsystem & Signal | Notes & Hardware Conditioning |
|---|---|---|---|---|
| **39** | `GPIO1` | `VBAT_ADC` | Battery Voltage Sense (`ADC1_CH0`) | `100k / 100k` divider (`VBAT_IP5306 / 2`) + `100nF`. Immune to Wi-Fi ADC2 blocking. |
| **38** | `GPIO2` | `TFT_BLK` | ST7789 PWM Backlight | Active-HIGH via `Q_BLK_N (AO3400A)` + `Q_BLK_P (AO3401A)` + `100k PD`. |
| **4** | `GPIO4` | `TOUCH_PLAY` | `MOD_TTP_PLAY` I/O | `A=0, B=0` Active-HIGH momentary + `100k PD` (`R_T1`). |
| **5** | `GPIO5` | `TOUCH_NEXT` | `MOD_TTP_NEXT` I/O | `A=0, B=0` Active-HIGH momentary + `100k PD` (`R_T2`). |
| **6** | `GPIO6` | `TOUCH_PREV` | `MOD_TTP_PREV` I/O | `A=0, B=0` Active-HIGH momentary + `100k PD` (`R_T3`). |
| **7** | `GPIO7` | `LED_DATA_3V3` | WS2812B RMT Data | Shifted to `5 V` via `U7 SN74AHCT1G125DBVR` + `330R` + `100k PD`. |
| **12** | `GPIO8` | `I2C_SDA` | Reserved I2C `SDA` | Routed to `J_EXP` (`2.54 mm`). |
| **17** | `GPIO9` | `I2C_SCL` | Reserved I2C `SCL` | Routed to `J_EXP` (`2.54 mm`). |
| **18** | `GPIO10` | `TFT_CS` | ST7789 SPI Chip Select | Native `FSPI` IOMUX `FSPICS0`. |
| **19** | `GPIO11` | `SPI_MOSI` | Shared FSPI `MOSI` | Shared cleanly between `J_TFT` and `MOD_SD`. |
| **20** | `GPIO12` | `SPI_SCK` | Shared FSPI `SCK` | Shared cleanly between `J_TFT` and `MOD_SD` (safe on S3). |
| **21** | `GPIO13` | `SPI_MISO` | MicroSD FSPI `MISO` | `10k` pull-up (`R_SD_MISO_PU`) to `+3V3_PERIPH`. |
| **22** | `GPIO14` | `TFT_DC` | ST7789 Data / Command | Non-strapping GPIO. |
| **8** | `GPIO15` | `TFT_RST` | ST7789 Reset | Non-strapping GPIO. |
| **9** | `GPIO16` | `SD_CS` | MicroSD Chip Select | Dedicated `10k` pull-up (`R_SD_CS_PU`) keeps SD deselected at boot. |
| **10** | `GPIO17` | `BUZZER_PWM` | Active-LOW Buzzer Drive | **Powered at `+3V3_MCU` + `10k PU` (`R_BUZ_PU`) + `100R`!** `HIGH` idle = silent, `LOW` = beep. |
| **11** | `GPIO18` | `I2S_AMP_EN` | MAX98357A `SD_MODE` | Active-HIGH + `100k PD` (`R_AMP_PD`) for pop-free reset. |
| **13** | `GPIO19` | `USB_DM_MCU` | Native USB `D-` | Through `D_ESD` (`USBLC6-2SC6`) + `22R` (`R6`). |
| **14** | `GPIO20` | `USB_DP_MCU` | Native USB `D+` | Through `D_ESD` (`USBLC6-2SC6`) + `22R` (`R5`). |
| **23** | `GPIO21` | `I2S_BCLK` | MAX98357A `BCLK` | `I2S_NUM_0`. |
| **31** | `GPIO38` | `PWR_FAIL_N` | **`TPS2116 ~ST` Power-Fail** | Open-drain `~ST` w/ `10k PU` (`R_ST_PU`) to **`+3V3_MCU`**. `LOW` = running on supercap! *(Free on custom PCB; DevKitC-1 v1.1 keeps GPIO38 RGB LED guard active by default).* |
| **33** | `GPIO40` | `I2S_LRCLK` | MAX98357A `LRC` | `I2S_NUM_0`. |
| **34** | `GPIO41` | `I2S_DOUT` | MAX98357A `DIN` | `I2S_NUM_0`. |
| **35** | `GPIO42` | `TOUCH_INT` | Expansion Interrupt | Routed to `J_EXP` (`2.54 mm`). |
| **37, 36** | `GPIO43, 44` | `UART0_TX, RX` | Hardware Debug UART | Routed to `J_UART` (`2.54 mm`). |
| **27, EN(3)** | `GPIO0, EN` | `BOOT, EN` | Boot / Reset Switches | `SW2 (BOOT)` w/ `10k PU + 100nF`; `SW1 (RESET)` w/ `10k PU + 1uF`. |
| **28–30** | `GPIO35–37` | `no_connect (X)` | **FORBIDDEN Octal PSRAM** | Internal 8 MB Octal PSRAM (`N16R8`). Unconnected. |
| **15, 16, 24, 25, 26, 32** | `IO3, 46, 47, 48, 45, 39` | `no_connect (X)` | Unused Strapping / JTAG / `VDD_SPI` | Intentionally left unloaded/unconnected for reliable USB boot. |
