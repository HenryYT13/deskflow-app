# DeskFlow Custom Controller — Complete GPIO & Connector Pin Map (Rev 2.0 Touch)

- **MCU Module:** `ESP32-S3-WROOM-1-N16R8` (`U1`, 41 pads)
- **Firmware Alignment:** `firmware-esp32/deskflow_s3/s3_hardware_config.h` (`DESKFLOW_TOUCH_PANEL_TTP223 = 1` for Custom PCB Active-HIGH TTP223 touch inputs; `0` default preserves DevKit Active-LOW tactile buttons)

---

## 1. ESP32-S3-WROOM-1-N16R8 Module Pad Assignment (`U1`)

| Pad | Module Pin | Assigned Signal | Net Name (KiCad) | Direction / Type | Notes / Connected Subsystem |
|---|---|---|---|---|---|
| 1 | `GND` | Ground | `GND` | Power | Tied to solid `B.Cu` ground plane |
| 2 | `3V3` | +3.3 V Supply | `+3V3` | Power Input | `TPS63020` (`U3`) + `C1 (22 µF), C2 (10 µF), C3 (100 nF)` |
| 3 | `EN` | Chip Reset / Enable | `EN` | Input | `R1 (10 kΩ)` PU to `+3V3`, `C4 (1 µF)` to `GND`, `SW1` RESET |
| 4 | `IO4` | Play / Pause Touch | `TOUCH_PLAY` | Input (Active-HIGH) | `J_TOUCH` Pin 4 (`R52 100 kΩ` PD to `GND` -> `JT1.4` `U_TOUCH2`) |
| 5 | `IO5` | Next Touch | `TOUCH_NEXT` | Input (Active-HIGH) | `J_TOUCH` Pin 5 (`R53 100 kΩ` PD to `GND` -> `JT1.5` `U_TOUCH3`) |
| 6 | `IO6` | Previous Touch | `TOUCH_PREV` | Input (Active-HIGH) | `J_TOUCH` Pin 3 (`R51 100 kΩ` PD to `GND` -> `JT1.3` `U_TOUCH1`) |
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
| 32 | `IO39` | Unused (Retired `BTN_EXTRA`) | *No Connect* | `NC` | Marked `X` (`no_connect`, retired mechanical extra button) |
| 33 | `IO40` | I2S Word Select | `I2S_LRCLK` | Output | `J_I2S` Pin 4 |
| 34 | `IO41` | I2S Audio Data Out | `I2S_DOUT` | Output | `J_I2S` Pin 5 |
| 35 | `IO42` | I2C/Aux Touch Interrupt | `TOUCH_INT` | Input | `J_I2C` Pin 5 + `J_EXP` Pin 8 (dedicated `GPIO42`, distinct from TTP223 `IO4/5/6`) |
| 36 | `IO44` | UART0 RX (Recovery) | `UART0_RX` | Input | `J_UART` Pin 3 (`3.3 V` logic only) |
| 37 | `IO43` | UART0 TX (Recovery) | `UART0_TX` | Output | `J_UART` Pin 2 (`3.3 V` logic only) + `TP_TX` |
| 38 | `IO2` | TFT Backlight PWM | `TFT_BLK` | Output | `JP_BLK` Pin 3 via `R42 (100 Ω)` (optional) |
| 39 | `IO1` | Battery Voltage ADC | `VBAT_ADC` | Analog Input | `R24/R25 (100 kΩ/100 kΩ)` divider (`2.10 V @ 4.20 V`) + `TP_ADC` |
| 40 | `GND` | Ground | `GND` | Power | Solid `B.Cu` ground plane |
| 41 | `EPAD` | Exposed Thermal Pad | `GND` | Power | Solid ground plane with `3 × 3 = 9` thermal vias |

---

## 2. Inter-Board Touch Cable Interface (`J_TOUCH` <-> `JT1` — 1:1 Pinout)

Both `deskflow-controller-main` (`J_TOUCH`) and `deskflow-touch-panel` (`JT1`) use the locking JST GH `1.25 mm` 5-pin horizontal SMT receptacle **`SM05B-GHS-TB(LF)(SN)`** (LCSC `C189896`), wired **pin-for-pin straight (`1:1`)**:

| Pin | Signal | Logic / Level | Main PCB (`J_TOUCH`) Connections | Touch Panel (`JT1`) Connections |
|---|---|---|---|---|
| **1** | `+3V3` | `3.30 V` regulated power (`< 0.1 mA` typ) | `C46 (100 nF)` local bypass -> `+3V3` | `CT7 (10 µF)` bulk + `CT1–CT3 (100 nF)` decoupling |
| **2** | `GND` | Ground reference | Main `B.Cu` GND plane (`MP1/MP2` grounded) | Touch control-section `B.Cu` GND (`MP1/MP2` grounded) |
| **3** | `TOUCH_PREV` | `0 V` idle / `3.3 V` pressed (`Active-HIGH`) | `U1.6 (IO6)` + `R51 (100 kΩ)` fail-safe PD | `RT4 (100 Ω)` -> `U_TOUCH1.1 (Q)` <- `E1` |
| **4** | `TOUCH_PLAY` | `0 V` idle / `3.3 V` pressed (`Active-HIGH`) | `U1.4 (IO4)` + `R52 (100 kΩ)` fail-safe PD | `RT5 (100 Ω)` -> `U_TOUCH2.1 (Q)` <- `E2` |
| **5** | `TOUCH_NEXT` | `0 V` idle / `3.3 V` pressed (`Active-HIGH`) | `U1.5 (IO5)` + `R53 (100 kΩ)` fail-safe PD | `RT6 (100 Ω)` -> `U_TOUCH3.1 (Q)` <- `E3` |

---

## 3. Touch Panel `TTP223-BA6` Channel Pin Mapping (`U_TOUCH1..3`)

| Ref | Touch Function | Electrode | Pin 1 (`Q`) | Pin 2 (`VSS`) | Pin 3 (`I`) | Pin 4 (`AHLB`) | Pin 5 (`VDD`) | Pin 6 (`TOG`) |
|---|---|---|---|---|---|---|---|---|
| `U_TOUCH1` | Previous | `E1` (`14×14 mm`) | `RT4 (100 Ω)` -> `JT1.3` | `GND` | `RT1 (220 Ω)` -> `E1` (+ DNP `CT4`) | `GND` (Active-HIGH) | `+3V3` (`CT1 100 nF`) | `GND` (Momentary) |
| `U_TOUCH2` | Play / Pause | `E2` (`14×14 mm`) | `RT5 (100 Ω)` -> `JT1.4` | `GND` | `RT2 (220 Ω)` -> `E2` (+ DNP `CT5`) | `GND` (Active-HIGH) | `+3V3` (`CT2 100 nF`) | `GND` (Momentary) |
| `U_TOUCH3` | Next | `E3` (`14×14 mm`) | `RT6 (100 Ω)` -> `JT1.5` | `GND` | `RT3 (220 Ω)` -> `E3` (+ DNP `CT6`) | `GND` (Active-HIGH) | `+3V3` (`CT3 100 nF`) | `GND` (Momentary) |

---

## 4. Main PCB Modular 2.54 mm & System Connector Pinouts

### `J_USB` — USB-C Receptacle (`TYPE-C-31-M-12`, Sheet 02)
- `A4, B4, A9, B9` -> `VBUS` (`C6 10 µF`, `C7 100 nF`, `D2 SMAJ5.0A`)
- `A5` (`CC1`) -> `R3 5.1 kΩ` to `GND` + `R9 10 kΩ` to `U5.3`
- `B5` (`CC2`) -> `R4 5.1 kΩ` to `GND` + `R10 10 kΩ` to `U5.5`
- `A6/B6` (`DP`), `A7/B7` (`DN`) -> `U6 (USBLC6-2SC6)` -> `R5/R6 (22 Ω)` -> `IO20/IO19`
- `A8/B8` (`SBU1/2`) -> `no_connect`; `A1, B1, A12, B12, S1` -> `GND`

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

### `J_I2C` — Auxiliary I2C Bus (`2.54 mm 1x5`, Sheet 07)
`1: +3V3` | `2: GND` | `3: I2C_SDA (GPIO8, R45 4.7k PU)` | `4: I2C_SCL (GPIO9, R46 4.7k PU)` | `5: TOUCH_INT (GPIO42)`

### `J_I2S` — MAX98357A Class-D Amp (`2.54 mm 1x6`, Sheet 07)
`1: +5V_AUX (0.51 A limit)` | `2: GND` | `3: I2S_BCLK (GPIO21)` | `4: I2S_LRCLK (GPIO40)` | `5: I2S_DOUT (GPIO41)` | `6: I2S_AMP_EN (GPIO18, R47 100k PD)`

### `J_BUZZER` — Passive Buzzer (`2.54 mm 1x2`, Sheet 07)
`1: +5V_AUX` (`+`) | `2: BUZZER_SW` (`Q2 AO3400A` low-side switched drain w/ `D1` flyback + `R50 3.3k`)

### `J_UART` & `J_EXP` — Recovery UART & Expansion (`Sheet 08`)
- `J_UART` (`1x3`): `1: GND`, `2: UART0_TX (IO43)`, `3: UART0_RX (IO44)`
- `J_EXP` (`1x10`): `1: +3V3`, `2: +3V3`, `3: +5V_AUX`, `4: GND`, `5: GND`, `6: EXP_IO38`, `7: EXP_IO48`, `8: TOUCH_INT (IO42)`, `9: I2C_SDA (IO8)`, `10: I2C_SCL (IO9)`

---

## 5. 5V Supercapacitor Hold-Up, Charger & Priority Power Mux (`Sheet 05`)

### `U10` — `TPS2553DBVR` Supercapacitor Charger (`SOT-23-6`, `160 mA` nom CC)
`1: IN (+5V_BOOST)` | `2: GND` | `3: EN (PWR_3V3_PG w/ R58 100k PD)` | `4: FAULT# (R59 10k PU to +3V3)` | `5: ILIM (R54 150k to GND)` | `6: OUT (V_SCAP)`

### `U11` — `TPS2116DRLR` Priority Power Mux (`SOT-583`, `LCSC C3235557`)
`1: GND` | `2: VOUT (+5V)` | `3: VIN1 (+5V_BOOST)` | `4: PR1 (R55 39k / R56 10k + R62 470k to ST)` | `5: MODE (GND -> priority/VREF comparator)` | `6: VIN2 (V_SCAP)` | `7: VOUT (+5V)` | `8: ST (open-drain status, R57 10k PU to +3V3)`

### `SC1, SC2` — `2S` Balanced Supercapacitor Bank (`2× VINATech VEC3R0335QG`)
- `SC1` (`1: V_SCAP`, `2: V_SC_MID`) + `R60 (22k 1%) // DZ1 (BZT52C2V7WS)`
- `SC2` (`1: V_SC_MID`, `2: GND`) + `R61 (22k 1%) // DZ2 (BZT52C2V7WS)`

### Test Points (`13 × TestPoint_Pad_D1.5mm`, `Sheet 08 & 05`)
`TP_VBUS`, `TP_VSYS`, `TP_VBAT`, `TP_3V3`, `TP_5V_BST` (`+5V_BOOST`), `TP_5V` (`+5V` mux output), `TP_SCAP` (`V_SCAP`), `TP_SC_MID` (`V_SC_MID`), `TP_5V_LED`, `TP_5V_AUX`, `TP_GND1`, `TP_ADC`, `TP_TX`.
