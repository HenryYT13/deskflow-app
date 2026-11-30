# DeskFlow Custom Controller — Complete GPIO & Connector Pin Map

- **MCU Module:** `ESP32-S3-WROOM-1-N16R8` (`U1`, 41 pads)
- **Firmware Alignment:** Matches `firmware-esp32/deskflow_s3/s3_hardware_config.h` (`DeskFlow ESP32-S3-DevKitC-1 v1.1` pinout)

---

## 1. ESP32-S3-WROOM-1-N16R8 Module Pad Assignment (`U1`)

| Pad | Module Pin | Assigned Signal | Net Name (KiCad) | Direction / Type | Notes / Connected Subsystem |
|---|---|---|---|---|---|
| 1 | `GND` | Ground | `GND` | Power | Tied to solid ground plane |
| 2 | `3V3` | +3.3 V Supply | `+3V3` | Power Input | `TPS63020` (`U3`) + `C1 (22 µF), C2 (10 µF), C3 (100 nF)` |
| 3 | `EN` | Chip Reset / Enable | `EN` | Input | `R1 (10 kΩ)` PU to `+3V3`, `C4 (1 µF)` to `GND`, `SW1` RESET |
| 4 | `IO4` | Play / Pause Button | `BTN_PLAY` | Input | `J_BTN` Pin 1 (Active-LOW, internal pull-up) |
| 5 | `IO5` | Next Button | `BTN_NEXT` | Input | `J_BTN` Pin 2 (Active-LOW) |
| 6 | `IO6` | Previous Button | `BTN_PREV` | Input | `J_BTN` Pin 3 (Active-LOW) |
| 7 | `IO7` | LED Data (3.3 V side) | `LED_DATA_3V3` | Output | `U7` (`SN74AHCT1G125`) input `A` w/ `R40 (100 kΩ)` PD |
| 8 | `IO15` | Display Reset | `SPI_RST` | Output | `J_TFT` Pin 5 |
| 9 | `IO16` | MicroSD Chip Select | `SPI_CS_SD` | Output | `J_SD_SPI` Pin 6 w/ `R44 (10 kΩ)` PU to `+3V3` |
| 10 | `IO17` | Passive Buzzer PWM | `BUZZER_PWM` | Output | `R48 (100 Ω)` -> `Q2 (AO3400A)` Gate (`R49 100 kΩ` PD) |
| 11 | `IO18` | I2S Amp Enable (`SD`) | `I2S_AMP_EN` | Output | `J_I2S` Pin 6 w/ `R47 (100 kΩ)` PD to `GND` |
| 12 | `IO8` | I2C Data | `I2C_SDA` | Bidirectional | `J_I2C` Pin 3 + `J_EXP` Pin 9 (`R45 4.7 kΩ` PU) |
| 13 | `IO19` | Native USB D- | `USB_DM_MCU` | Bidirectional | `R6 (22 Ω)` -> `U6 (USBLC6-2SC6)` -> `J_USB` `A7/B7` |
| 14 | `IO20` | Native USB D+ | `USB_DP_MCU` | Bidirectional | `R5 (22 Ω)` -> `U6 (USBLC6-2SC6)` -> `J_USB` `A6/B6` |
| 15 | `IO3` | Strapping (`JTAG_SEL`) | *No Connect* | `NC` | Marked `X` (`no_connect`) |
| 16 | `IO46` | Strapping (`ROM LOG`) | *No Connect* | `NC` | Marked `X` (`no_connect`) |
| 17 | `IO9` | I2C Clock | `I2C_SCL` | Output | `J_I2C` Pin 4 + `J_EXP` Pin 10 (`R46 4.7 kΩ` PU) |
| 18 | `IO10` | TFT Chip Select | `SPI_CS_TFT` | Output | `J_TFT` Pin 7 |
| 19 | `IO11` | SPI MOSI (`SDA`) | `SPI_MOSI` | Output | Shared SPI bus: `J_TFT` Pin 4 + `J_SD_SPI` Pin 5 |
| 20 | `IO12` | SPI Clock (`SCK`) | `SPI_SCK` | Output | Shared SPI bus: `J_TFT` Pin 3 + `J_SD_SPI` Pin 3 |
| 21 | `IO13` | SPI MISO | `SPI_MISO` | Input | `J_SD_SPI` Pin 4 w/ `R43 (10 kΩ)` PU to `+3V3` |
| 22 | `IO14` | TFT Data / Command | `SPI_DC` | Output | `J_TFT` Pin 6 |
| 23 | `IO21` | I2S Bit Clock | `I2S_BCLK` | Output | `J_I2S` Pin 3 |
| 24 | `IO47` | WS2812B Rail Enable | `LED_PWR_EN` | Output | `U8 (TPS2553)` `EN` (`R35 100 kΩ` PD -> default OFF) |
| 25 | `IO48` | Expansion GPIO48 | `EXP_IO48` | Bidirectional | `J_EXP` Pin 7 |
| 26 | `IO45` | Strapping (`VSPI`) | *No Connect* | `NC` | Marked `X` (`no_connect`, guarantees `3.3 V` Flash/PSRAM) |
| 27 | `IO0` | Boot Mode Strapping | `IO0_BOOT` | Bidirectional | `R2 (10 kΩ)` PU to `+3V3`, `C5 (100 nF)`, `SW2` BOOT |
| 28 | `IO35` | **INTERNAL PSRAM** | *No Connect* | `NC` | **FORBIDDEN FOR EXTERNAL USE** — Octal OPI PSRAM |
| 29 | `IO36` | **INTERNAL PSRAM** | *No Connect* | `NC` | **FORBIDDEN FOR EXTERNAL USE** — Octal OPI PSRAM |
| 30 | `IO37` | **INTERNAL PSRAM** | *No Connect* | `NC` | **FORBIDDEN FOR EXTERNAL USE** — Octal OPI PSRAM |
| 31 | `IO38` | Expansion GPIO38 | `EXP_IO38` | Bidirectional | `J_EXP` Pin 6 (replaces onboard RGB LED pad safely) |
| 32 | `IO39` | Extra / Back Button | `BTN_EXTRA` | Input | `J_BTN` Pin 4 |
| 33 | `IO40` | I2S Word Select | `I2S_LRCLK` | Output | `J_I2S` Pin 4 |
| 34 | `IO41` | I2S Audio Data Out | `I2S_DOUT` | Output | `J_I2S` Pin 5 |
| 35 | `IO42` | Touch Interrupt | `TOUCH_INT` | Input | `J_I2C` Pin 5 + `J_EXP` Pin 8 (relocated from GPIO38) |
| 36 | `IO44` | UART0 RX (Recovery) | `UART0_RX` | Input | `J_UART` Pin 3 (`3.3 V` logic only) |
| 37 | `IO43` | UART0 TX (Recovery) | `UART0_TX` | Output | `J_UART` Pin 2 (`3.3 V` logic only) + `TP_TX` |
| 38 | `IO2` | TFT Backlight PWM | `TFT_BLK` | Output | `JP_BLK` Pin 3 via `R42 (100 Ω)` (optional) |
| 39 | `IO1` | Battery Voltage ADC | `VBAT_ADC` | Analog Input | `R24/R25 (100 kΩ/100 kΩ)` divider (`2.10 V @ 4.20 V`) + `TP_ADC` |
| 40 | `GND` | Ground | `GND` | Power | Ground Plane |
| 41 | `EPAD` | Exposed Thermal Pad | `GND` | Power | Solid ground plane with `>= 9` thermal vias |

---

## 2. Modular 2.54 mm & System Connector Pinouts

### `J_USB` — USB-C Receptacle (`TYPE-C-31-M-12`, Sheet 02)
- `A4, B4, A9, B9` -> `VBUS` (`C6 10 µF`, `C7 100 nF`, `D2 SMAJ5.0A`)
- `A5` (`CC1`) -> `R3 5.1 kΩ` to `GND` + `R9 10 kΩ` to `U5.3`
- `B5` (`CC2`) -> `R4 5.1 kΩ` to `GND` + `R10 10 kΩ` to `U5.5`
- `A6/B6` (`DP`), `A7/B7` (`DN`) -> `U6 (USBLC6-2SC6)` -> `R5/R6 (22 Ω)` -> `IO20/IO19`
- `A8/B8` (`SBU1/2`) -> `no_connect`
- `A1, B1, A12, B12, S1` -> `GND`

### `J_BATT` — Battery (`JST XH 2.50 mm 2P`, Sheet 03)
- `Pin 1`: `VBAT_RAW` (+) -> `Q_REV (AO3401A)` Drain -> `F_BAT (4 A)` -> `VBAT`
- `Pin 2`: `GND` (-)

### `J_LED` — External WS2812B Strip (`2.54 mm 1x3`, Sheet 06)
| Pin | Net / Function | Limits & Notes |
|---|---|---|
| 1 | `+5V_LED` | Switched via `GPIO47`, hardware-limited at `1.09 A` nom (`TPS2553`) |
| 2 | `LED_DATA_5V` | `U7 (SN74AHCT1G125)` 5V output via `R41 (330 Ω)` |
| 3 | `GND` | Ground reference |

### `J_TFT` — External ST7789 SPI TFT (`2.54 mm 1x8`, Sheet 07)
| Pin | Label | Net | Pin | Label | Net |
|---|---|---|---|---|---|
| 1 | `GND` | `GND` | 5 | `RES` | `SPI_RST` (`GPIO15`) |
| 2 | `VCC` | `+3V3` | 6 | `DC` | `SPI_DC` (`GPIO14`) |
| 3 | `SCL` | `SPI_SCK` (`GPIO12`) | 7 | `CS` | `SPI_CS_TFT` (`GPIO10`) |
| 4 | `SDA` | `SPI_MOSI` (`GPIO11`) | 8 | `BLK` | `JP_BLK` (`+3V3` default / `TFT_BLK` `GPIO2`) |

### `J_SD_SPI` — External MicroSD Card (`2.54 mm 1x6`, Sheet 07)
| Pin | Signal | Pin | Signal |
|---|---|---|---|
| 1 | `+3V3` (`C45 100 nF`) | 4 | `SPI_MISO` (`GPIO13` + `R43 10 kΩ` PU) |
| 2 | `GND` | 5 | `SPI_MOSI` (`GPIO11`) |
| 3 | `SPI_SCK` (`GPIO12`) | 6 | `SPI_CS_SD` (`GPIO16` + `R44 10 kΩ` PU) |

### `J_BTN` — Tactile Buttons (`2.54 mm 1x5`, Sheet 07)
`1: BTN_PLAY (GPIO4)` | `2: BTN_NEXT (GPIO5)` | `3: BTN_PREV (GPIO6)` | `4: BTN_EXTRA (GPIO39)` | `5: GND`

### `J_I2C` — Touch & Sensor Bus (`2.54 mm 1x5`, Sheet 07)
`1: +3V3` | `2: GND` | `3: I2C_SDA (GPIO8, R45 4.7k PU)` | `4: I2C_SCL (GPIO9, R46 4.7k PU)` | `5: TOUCH_INT (GPIO42)`

### `J_I2S` — MAX98357A Class-D Amp (`2.54 mm 1x6`, Sheet 07)
`1: +5V_AUX (0.51 A limit)` | `2: GND` | `3: I2S_BCLK (GPIO21)` | `4: I2S_LRCLK (GPIO40)` | `5: I2S_DOUT (GPIO41)` | `6: I2S_AMP_EN (GPIO18, R47 100k PD)`

### `J_BUZZER` — Passive Buzzer (`2.54 mm 1x2`, Sheet 07)
`1: +5V_AUX` | `2: Q2 AO3400A Drain` (`BUZZER_PWM GPIO17`, `D1 1N4148WS` flyback + `R50 3.3 kΩ` piezo bleed)

### `J_UART` — UART0 Recovery (`2.54 mm 1x3`, Sheet 08)
`1: GND` | `2: UART0_TX (GPIO43)` | `3: UART0_RX (GPIO44)` — **3.3 V logic ONLY**

### `J_EXP` — Safe Expansion Port (`2.54 mm 1x10`, Sheet 08)
| Pin | Signal | Pin | Signal |
|---|---|---|---|
| 1 | `+3V3` | 6 | `EXP_IO38` (`GPIO38`) |
| 2 | `+3V3` | 7 | `EXP_IO48` (`GPIO48`) |
| 3 | `+5V_AUX` (`0.51 A` limited) | 8 | `TOUCH_INT` (`GPIO42`) |
| 4 | `GND` | 9 | `I2C_SDA` (`GPIO8`) |
| 5 | `GND` | 10 | `I2C_SCL` (`GPIO9`) |
