# DeskFlow Custom Controller — Component List (BOM Extract)

- **Source of Truth:** Extracted directly from generated Stage 3 KiCad schematics ([deskflow-controller.kicad_sch](../deskflow-controller.kicad_sch))
- **Total Schematic Objects (`in_bom = yes` / Physical & Test Pads):** `139` items across `76` unique lines:
  - `77` SMT-Basic parts (`SMT-Basic`)
  - `41` SMT-Extended parts (`SMT-Extended`)
  - `10` Through-Hole modular connectors (`THT-Manual`)
  - `10` PCB Copper Test Pads (`TP_*`, zero placement part)
  - `1` Virtual PCB Solder Jumper (`JP_BLK`, copper bridge only)

> [!WARNING]
> **Pre-Order Verification Rule:** Every item marked **`UNVERIFIED`** in the `LCSC` column MUST be verified against live JLCPCB/LCSC SMT inventory (package, voltage/power rating, stock >= 100 pcs, Basic vs. Extended fee) before PCB layout / Stage 5 & Stage 10 BOM freeze. **No LCSC part numbers have been guessed or invented.**

---

## 1. Consolidated BOM Grouped by Part Type & Assembly Class

| # | Reference(s) | Qty | Symbol | Value | KiCad Footprint | MPN | LCSC | Assembly | Sheet(s) |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `U1` | 1 | `ESP32-S3-WROOM-1-N16R8` | `ESP32-S3-WROOM-1-N16R8` | `RF_Module:ESP32-S3-WROOM-1` | `ESP32-S3-WROOM-1-N16R8` | `C2913202` | SMT-Extended | 01 |
| 2 | `U2` | 1 | `BQ24072RGTR` | `BQ24072RGTR` | `Package_DFN_QFN:VQFN-16-1EP_3x3mm_P0.5mm_EP1.68x1.68mm` | `BQ24072RGTR` | `C140288` | SMT-Extended | 03 |
| 3 | `U3` | 1 | `TPS63020DSJR` | `TPS63020DSJR` | `Package_SON:VSON-14-1EP_3x4mm_P0.5mm_EP1.6x3.2mm` | `TPS63020DSJR` | `C15483` | SMT-Extended | 04 |
| 4 | `U4` | 1 | `TPS61088RHLR` | `TPS61088RHLR` | `Package_DFN_QFN:VQFN-20-1EP_3.5x4.5mm_P0.5mm_EP2.0x3.0mm` | `TPS61088RHLR` | `C132881` | SMT-Extended | 05 |
| 5 | `U5` | 1 | `LM393DR` | `LM393DR` | `Package_SO:SOIC-8_3.9x4.9mm_P1.27mm` | `LM393DR` | `C67470` | SMT-Extended | 02 |
| 6 | `U6` | 1 | `USBLC6-2SC6` | `USBLC6-2SC6` | `Package_TO_SOT_SMD:SOT-23-6` | `USBLC6-2SC6` | `C7519` | SMT-Extended | 02 |
| 7 | `U7` | 1 | `SN74AHCT1G125DBVR` | `SN74AHCT1G125DBVR` | `Package_TO_SOT_SMD:SOT-23-5` | `SN74AHCT1G125DBVR` | `C7484` | SMT-Extended | 06 |
| 8 | `U8, U9` | 2 | `TPS2553DBVR` | `TPS2553DBVR` | `Package_TO_SOT_SMD:SOT-23-6` | `TPS2553DBVR` | `C55266` | SMT-Extended | 06 |
| 9 | `Q2` | 1 | `AO3400A` | `AO3400A` | `Package_TO_SOT_SMD:SOT-23` | `AO3400A` | `C20917` | SMT-Basic | 07 |
| 10 | `Q_REV` | 1 | `AO3401A` | `AO3401A` | `Package_TO_SOT_SMD:SOT-23` | `AO3401A` | `C15127` | SMT-Basic | 03 |
| 11 | `Q_N1, Q_N2` | 2 | `MMBT3904` | `MMBT3904` | `Package_TO_SOT_SMD:SOT-23` | `MMBT3904` | `C20526` | SMT-Basic | 02, 03 |
| 12 | `D1, D_REV` | 2 | `D` | `1N4148WS` | `Diode_SMD:D_SOD-323` | `1N4148WS` | `C2128` | SMT-Basic | 03, 07 |
| 13 | `D2` | 1 | `D` | `SMAJ5.0A` | `Diode_SMD:D_SMA` | `SMAJ5.0A` | `UNVERIFIED` | SMT-Extended | 02 |
| 14 | `D_CHG` | 1 | `LED` | `LED_AMBER` | `LED_SMD:LED_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Extended | 03 |
| 15 | `D_PG` | 1 | `LED` | `LED_GREEN` | `LED_SMD:LED_0603_1608Metric` | `KT-0603G` | `UNVERIFIED` | SMT-Extended | 03 |
| 16 | `F_BAT` | 1 | `Fuse` | `4A 1206` | `Fuse:Fuse_1206_3216Metric` | `CFS1206-4A` | `UNVERIFIED` | SMT-Extended | 03 |
| 17 | `L1` | 1 | `L` | `1.5uH 7.7A` | `Inductor_SMD:L_4020` | `WPN4020H1R5MT` | `C98360` | SMT-Extended | 04 |
| 18 | `L2` | 1 | `L` | `1.5uH 12A` | `Inductor_SMD:L_6.3x6.3_H3` | `ZEMS0650-1R5M` | `C547844` | SMT-Extended | 05 |
| 19 | `SW1, SW2` | 2 | `SW_Push` | `RESET`, `BOOT` | `Button_Switch_SMD:SW_SPST_B3U-1000P` | `PTS820` | `UNVERIFIED` | SMT-Extended | 01 |
| 20 | `J_USB` | 1 | `TYPE-C-31-M-12` | `TYPE-C-31-M-12` | `Connector_USB:USB_C_Receptacle_HRO_TYPE-C-31-M-12` | `TYPE-C-31-M-12` | `C165948` | SMT-Extended | 02 |
| 21 | `C38` | 1 | `C_Pol` | `220uF 16V` | `Capacitor_SMD:CP_Elec_6.3x7.7` | `220uF 16V` | `C2887273` | SMT-Extended | 06 |
| 22 | `C1, C21, C22, C24, C25, C30, C31, C32, C39, C42` | 10 | `C` | `22uF 10V` | `Capacitor_SMD:C_1206_3216Metric` | `22uF 10V X5R/X7R` | `C105475` | SMT-Extended | 01, 04, 05, 06 |
| 23 | `C2, C6, C13, C14, C16, C18, C19, C36` | 8 | `C` | `10uF 16V` | `Capacitor_SMD:C_0805_2012Metric` | `CL21A106KOQNNNE` | `C1713` | SMT-Extended | 01, 02, 03, 04, 06 |
| 24 | `C15` | 1 | `C` | `4.7uF 16V` | `Capacitor_SMD:C_0805_2012Metric` | `4.7uF 16V` | `UNVERIFIED` | SMT-Extended | 03 |
| 25 | `C27` | 1 | `C` | `2.2uF 10V` | `Capacitor_SMD:C_0603_1608Metric` | `CL10A225KP8NNNC` | `UNVERIFIED` | SMT-Extended | 05 |
| 26 | `C4, C12` | 2 | `C` | `1uF 16V` | `Capacitor_SMD:C_0603_1608Metric` | `CL10B105KO8NNNC` | `UNVERIFIED` | SMT-Extended | 01, 03 |
| 27 | `C3, C5, C7, C8, C9, C10, C11, C17, C20, C23, C26, C28, C33, C37, C40, C41, C43, C44, C45` | 19 | `C` | `100nF 16V` | `Capacitor_SMD:C_0603_1608Metric` | `CL10B104KO8NNNC` | `C14663` | SMT-Basic | 01–07 |
| 28 | `C29` | 1 | `C` | `10nF 16V` | `Capacitor_SMD:C_0603_1608Metric` | `CL10B103KB8NNNC` | `UNVERIFIED` | SMT-Basic | 05 |
| 29 | `C34` | 1 | `C` | `6.8nF 16V` | `Capacitor_SMD:C_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic | 05 |
| 30 | `C35` | 1 | `C` | `68pF 50V` | `Capacitor_SMD:C_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic | 05 |
| 31 | `R5, R6` | 2 | `R` | `22R 1%` | `Resistor_SMD:R_0603_1608Metric` | `0603WAF220JT5E` | `C23345` | SMT-Basic | 02 |
| 32 | `R42, R48` | 2 | `R` | `100R 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic | 07 |
| 33 | `R41` | 1 | `R` | `330R 1%` | `Resistor_SMD:R_0603_1608Metric` | `0603WAF3300T5E` | `C23138` | SMT-Basic | 06 |
| 34 | `R22, R23` | 2 | `R` | `1k 1%` | `Resistor_SMD:R_0603_1608Metric` | `0603WAF1001T5E` | `UNVERIFIED` | SMT-Basic | 03 |
| 35 | `R20` | 1 | `R` | `1.1k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic | 03 |
| 36 | `R19` | 1 | `R` | `1.8k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic | 03 |
| 37 | `R50` | 1 | `R` | `3.3k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic | 07 |
| 38 | `R45, R46` | 2 | `R` | `4.7k 1%` | `Resistor_SMD:R_0603_1608Metric` | `0603WAF4701T5E` | `C23162` | SMT-Basic | 07 |
| 39 | `R3, R4` | 2 | `R` | `5.1k 1%` | `Resistor_SMD:R_0603_1608Metric` | `0603WAF5101T5E` | `C23186` | SMT-Basic | 02 |
| 40 | `R1, R2, R9, R10, R11, R12, R13, R15, R21, R26, R37, R39, R43, R44` | 14 | `R` | `10k 1%` | `Resistor_SMD:R_0603_1608Metric` | `0603WAF1002T5E` | `C25804` | SMT-Basic | 01, 02, 03, 04, 06, 07 |
| 41 | `R34` | 1 | `R` | `15k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic | 05 |
| 42 | `R8` | 1 | `R` | `20k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic | 02 |
| 43 | `R36` | 1 | `R` | `22.0k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic | 06 |
| 44 | `R30` | 1 | `R` | `43.2k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic | 05 |
| 45 | `R38` | 1 | `R` | `47.0k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic | 06 |
| 46 | `R16` | 1 | `R` | `47k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic | 03 |
| 47 | `R33` | 1 | `R` | `56k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic | 05 |
| 48 | `R7` | 1 | `R` | `82k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic | 02 |
| 49 | `R14, R17, R24, R25, R28, R29, R35, R40, R47, R49` | 10 | `R` | `100k 1%` | `Resistor_SMD:R_0603_1608Metric` | `0603WAF1003T5E` | `C25803` | SMT-Basic | 03, 04, 06, 07 |
| 50 | `R32` | 1 | `R` | `180k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic | 05 |
| 51 | `R31` | 1 | `R` | `200k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic | 05 |
| 52 | `R27` | 1 | `R` | `560k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic | 04 |
| 53 | `J_BATT` | 1 | `Conn_01x02` | `JST_XH_2P` | `Connector_JST:JST_XH_B2B-XH-A_1x02_P2.50mm_Vertical` | `B2B-XH-A(LF)(SN)` | `C158012` | THT-Manual | 03 |
| 54 | `J_BUZZER` | 1 | `Conn_01x02` | `Passive_Buzzer` | `Connector_PinHeader_2.54mm:PinHeader_1x02_P2.54mm_Vertical` | Generic 1x2 2.54mm | `UNVERIFIED` | THT-Manual | 07 |
| 55 | `J_LED` | 1 | `Conn_01x03` | `WS2812B_LED` | `Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical` | Generic 1x3 2.54mm | `UNVERIFIED` | THT-Manual | 06 |
| 56 | `J_UART` | 1 | `Conn_01x03` | `UART0_3V3_DEBUG` | `Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical` | Generic 1x3 2.54mm | `UNVERIFIED` | THT-Manual | 08 |
| 57 | `J_BTN` | 1 | `Conn_01x05` | `Buttons_3+1` | `Connector_PinHeader_2.54mm:PinHeader_1x05_P2.54mm_Vertical` | Generic 1x5 2.54mm | `UNVERIFIED` | THT-Manual | 07 |
| 58 | `J_I2C` | 1 | `Conn_01x05` | `I2C_Touch_Bus` | `Connector_PinHeader_2.54mm:PinHeader_1x05_P2.54mm_Vertical` | Generic 1x5 2.54mm | `UNVERIFIED` | THT-Manual | 07 |
| 59 | `J_I2S` | 1 | `Conn_01x06` | `MAX98357A_I2S` | `Connector_PinHeader_2.54mm:PinHeader_1x06_P2.54mm_Vertical` | Generic 1x6 2.54mm | `UNVERIFIED` | THT-Manual | 07 |
| 60 | `J_SD_SPI` | 1 | `Conn_01x06` | `MicroSD_SPI` | `Connector_PinHeader_2.54mm:PinHeader_1x06_P2.54mm_Vertical` | Generic 1x6 2.54mm | `UNVERIFIED` | THT-Manual | 07 |
| 61 | `J_TFT` | 1 | `Conn_01x08` | `ST7789_TFT` | `Connector_PinHeader_2.54mm:PinHeader_1x08_P2.54mm_Vertical` | Generic 1x8 2.54mm | `UNVERIFIED` | THT-Manual | 07 |
| 62 | `J_EXP` | 1 | `Conn_01x10` | `SAFE_EXP_3V3_5V_AUX` | `Connector_PinHeader_2.54mm:PinHeader_1x10_P2.54mm_Vertical` | Generic 1x10 2.54mm | `UNVERIFIED` | THT-Manual | 08 |
| 63 | `JP_BLK` | 1 | `SolderJumper_3_Bridged12` | `JP_BLK` | `Jumper:SolderJumper-3_P1.3mm_Bridged12_Pad1.0x1.5mm` | Copper bridge only | `VIRTUAL` | VIRTUAL | 07 |
| 64–73 | `TP_VBUS`, `TP_VSYS`, `TP_VBAT`, `TP_3V3`, `TP_5V`, `TP_5V_LED`, `TP_5V_AUX`, `TP_GND1`, `TP_ADC`, `TP_TX` | 10 | `TestPoint` | Net name | `TestPoint:TestPoint_Pad_D1.5mm` | Bare PCB test pads | `UNVERIFIED` (N/A) | SMT (Bare Pad) | 08 |

---

## 2. Explicit Action List of Unverified LCSC Part Numbers (Pre-Order Audit)

All active/key ICs and major passives (`U1–U9`, `L1`, `L2`, `Q_REV`, `Q_N1`, `Q_N2`, `Q2`, `D1`, `D_REV`, `J_USB`, `J_BATT`, `100 nF`, `10 µF`, `22 µF`, `220 µF`, `100 kΩ`, `10 kΩ`, `5.1 kΩ`, `4.7 kΩ`, `330 Ω`, `22 Ω`) carry verified LCSC IDs. Before final Stage 5/10 order generation, verify exact in-stock JLCPCB Basic/Extended LCSC numbers for:

1. **ESD / Fuse / LEDs / Switches:** `D2` (`SMAJ5.0A`), `F_BAT` (`4A 1206` fast-blow fuse), `D_PG` (0603 green LED), `D_CHG` (0603 amber/yellow LED), `SW1` & `SW2` (SMD tactile switch footprint match between `B3U-1000P` / `PTS820`).
2. **Remaining Passives (0603/0805):**
   - Capacitors: `C4, C12` (`1 µF 16V 0603`), `C15` (`4.7 µF 16V 0805`), `C27` (`2.2 µF 10V 0603`), `C29` (`10 nF 16V 0603`), `C34` (`6.8 nF 16V 0603`), `C35` (`68 pF 50V 0603`).
   - Resistors (all 0603 1%): `100 Ω` (`R42, R48`), `1 kΩ` (`R22, R23`), `1.1 kΩ` (`R20`), `1.8 kΩ` (`R19`), `3.3 kΩ` (`R50`), `15 kΩ` (`R34`), `20 kΩ` (`R8`), `22.0 kΩ` (`R36`), `43.2 kΩ` (`R30`), `47.0 kΩ` (`R38`), `47 kΩ` (`R16`), `56 kΩ` (`R33`), `82 kΩ` (`R7`), `180 kΩ` (`R32`), `200 kΩ` (`R31`), `560 kΩ` (`R27`).
3. **Through-Hole Headers (`THT-Manual`):** `J_LED` (1x3), `J_BUZZER` (1x2), `J_UART` (1x3), `J_BTN` (1x5), `J_I2C` (1x5), `J_I2S` (1x6), `J_SD_SPI` (1x6), `J_TFT` (1x8), `J_EXP` (1x10) — standard 2.54 mm vertical male/female pin headers soldered manually (or sourced as standard XH/Dupont shrouded headers).
