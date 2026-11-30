# DeskFlow Custom Hardware — Dual-Board Component List (BOM)

- **Pricing & Live Availability Disclaimer:** No component pricing or live stock assertions are fabricated here. Items marked **`UNVERIFIED`** in `LCSC Part #` MUST be checked against live JLCPCB / LCSC inventory (exact package, voltage/tolerance rating, Basic vs. Extended feeder fee) prior to ordering.
- **Separate Manufacturing BOM & CPL CSVs:**
  - **Main Controller:** [deskflow-controller-main-JLCPCB-BOM.csv](../manufacturing/main/deskflow-controller-main-JLCPCB-BOM.csv) (`85` BOM rows, `156` CPL rows)
  - **Touch Panel:** [deskflow-touch-panel-JLCPCB-BOM.csv](../manufacturing/touch/deskflow-touch-panel-JLCPCB-BOM.csv) (`11` BOM rows, `19` CPL rows)

---

## Section 1 — Main Controller PCB BOM (`deskflow-controller-main`)

- **Schematic Scope:** `168` schematic entries (`93` `SMT-Basic`, `50` `SMT-Extended`, `11` `THT-Manual`, `13` bare `SMT` test pads, `1` virtual solder jumper `JP_BLK`; plus `4` NPTH M3 mounting holes `H1–H4` on the PCB = `172` footprints).

| # | Reference(s) | Qty | Value | KiCad Footprint | MPN | LCSC Part # | Assembly Class |
|---|---|---|---|---|---|---|---|
| 1 | `U1` | 1 | `ESP32-S3-WROOM-1-N16R8` | `RF_Module:ESP32-S3-WROOM-1` | `ESP32-S3-WROOM-1-N16R8` | `C2913202` | SMT-Extended |
| 2 | `U2` | 1 | `BQ24072RGTR` | `Package_DFN_QFN:VQFN-16-1EP_3x3mm_P0.5mm_EP1.68x1.68mm` | `BQ24072RGTR` | `C140288` | SMT-Extended |
| 3 | `U3` | 1 | `TPS63020DSJR` | `Package_SON:VSON-14-1EP_3x4mm_P0.5mm_EP1.6x3.2mm` | `TPS63020DSJR` | `C15483` | SMT-Extended |
| 4 | `U4` | 1 | `TPS61088RHLR` | `Package_DFN_QFN:VQFN-20-1EP_3.5x4.5mm_P0.5mm_EP2.0x3.0mm` | `TPS61088RHLR` | `C132881` | SMT-Extended |
| 5 | `U5` | 1 | `LM393DR` | `Package_SO:SOIC-8_3.9x4.9mm_P1.27mm` | `LM393DR` | `C67470` | SMT-Extended |
| 6 | `U6` | 1 | `USBLC6-2SC6` | `Package_TO_SOT_SMD:SOT-23-6` | `USBLC6-2SC6` | `C7519` | SMT-Extended |
| 7 | `U7` | 1 | `SN74AHCT1G125DBVR` | `Package_TO_SOT_SMD:SOT-23-5` | `SN74AHCT1G125DBVR` | `C7484` | SMT-Extended |
| 8 | `U8, U9, U10` | 3 | `TPS2553DBVR` | `Package_TO_SOT_SMD:SOT-23-6` | `TPS2553DBVR` | `C55266` | SMT-Extended |
| 9 | `U11` | 1 | `TPS2116DRLR` | `Package_TO_SOT_SMD:Package_SOT-583_TPS2116` | `TPS2116DRLR` | `C3235557` | SMT-Extended |
| 10 | `Q2` | 1 | `AO3400A` | `Package_TO_SOT_SMD:SOT-23` | `AO3400A` | `C20917` | SMT-Basic |
| 11 | `Q_REV` | 1 | `AO3401A` | `Package_TO_SOT_SMD:SOT-23` | `AO3401A` | `C15127` | SMT-Basic |
| 12 | `Q_N1, Q_N2` | 2 | `MMBT3904` | `Package_TO_SOT_SMD:SOT-23` | `MMBT3904` | `C20526` | SMT-Basic |
| 13 | `D1, D_REV` | 2 | `1N4148WS` | `Diode_SMD:D_SOD-323` | `1N4148WS` | `C2128` | SMT-Basic |
| 14 | `DZ1, DZ2` | 2 | `BZT52C2V7 2.7V` | `Diode_SMD:D_SOD-323` | `BZT52C2V7WS` | `UNVERIFIED` | SMT-Extended |
| 15 | `D2` | 1 | `SMAJ5.0A` | `Diode_SMD:D_SMA` | `SMAJ5.0A` | `UNVERIFIED` | SMT-Extended |
| 16 | `D_CHG` | 1 | `LED_AMBER` | `LED_SMD:LED_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Extended |
| 17 | `D_PG` | 1 | `LED_GREEN` | `LED_SMD:LED_0603_1608Metric` | `KT-0603G` | `UNVERIFIED` | SMT-Extended |
| 18 | `F_BAT` | 1 | `4A 1206` | `Fuse:Fuse_1206_3216Metric` | `CFS1206-4A` | `UNVERIFIED` | SMT-Extended |
| 19 | `L1` | 1 | `1.5uH 7.7A` | `Inductor_SMD:L_4020` | `WPN4020H1R5MT` | `C98360` | SMT-Extended |
| 20 | `L2` | 1 | `1.5uH 12A` | `Inductor_SMD:L_6.3x6.3_H3` | `ZEMS0650-1R5M` | `C547844` | SMT-Extended |
| 21 | `SW1, SW2` | 2 | `RESET`, `BOOT` | `Button_Switch_SMD:SW_SPST_B3U-1000P` | `B3U-1000P` | `UNVERIFIED` | SMT-Extended |
| 22 | `J_USB` | 1 | `TYPE-C-31-M-12` | `Connector_USB:USB_C_Receptacle_HRO_TYPE-C-31-M-12` | `TYPE-C-31-M-12` | `C165948` | SMT-Extended |
| 23 | `J_TOUCH` | 1 | `JST_GH_5P_TOUCH` | `Connector_JST:JST_GH_SM05B-GHS-TB_1x05-1MP_P1.25mm_Horizontal` | `SM05B-GHS-TB(LF)(SN)` | `C189896` | SMT-Extended |
| 24 | `SC1, SC2` | 2 | `3.3F 3.0V` | `Capacitor_THT:CP_Radial_D8.0mm_P3.50mm_Horizontal` | `VEC3R0335QG` | `C132757` | THT-Manual |
| 25 | `C38, C51` | 2 | `220uF 16V` | `Capacitor_SMD:CP_Elec_6.3x7.7` | `220uF 16V` | `C2887273` | SMT-Extended |
| 26 | `C1, C21, C22, C24, C25, C30–C32, C39, C42, C50, C53` | 12 | `22uF 10V` | `Capacitor_SMD:C_1206_3216Metric` | `22uF 10V` | `C105475` | SMT-Extended |
| 27 | `C2, C6, C13, C14, C16, C18, C19, C36, C48` | 9 | `10uF 16V` | `Capacitor_SMD:C_0805_2012Metric` | `CL21A106KOQNNNE` | `C1713` | SMT-Extended |
| 28 | `C15` | 1 | `4.7uF 16V` | `Capacitor_SMD:C_0805_2012Metric` | `4.7uF 16V` | `UNVERIFIED` | SMT-Extended |
| 29 | `C27` | 1 | `2.2uF 10V` | `Capacitor_SMD:C_0603_1608Metric` | `CL10A225KP8NNNC` | `UNVERIFIED` | SMT-Extended |
| 30 | `C4, C12` | 2 | `1uF 16V` | `Capacitor_SMD:C_0603_1608Metric` | `CL10B105KO8NNNC` | `UNVERIFIED` | SMT-Extended |
| 31 | `C3, C5, C7–C11, C17, C20, C23, C26, C28, C33, C37, C40, C41, C43–C47, C49, C52` | 23 | `100nF 16V` | `Capacitor_SMD:C_0603_1608Metric` | `CL10B104KO8NNNC` | `C14663` | SMT-Basic |
| 29 | `C29` | 1 | `10nF 16V` | `Capacitor_SMD:C_0603_1608Metric` | `CL10B103KB8NNNC` | `UNVERIFIED` | SMT-Basic |
| 30 | `C34` | 1 | `6.8nF 16V` | `Capacitor_SMD:C_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 31 | `C35` | 1 | `68pF 50V` | `Capacitor_SMD:C_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 32 | `R5, R6` | 2 | `22R 1%` | `Resistor_SMD:R_0603_1608Metric` | `0603WAF220JT5E` | `C23345` | SMT-Basic |
| 33 | `R42, R48` | 2 | `100R 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 34 | `R41` | 1 | `330R 1%` | `Resistor_SMD:R_0603_1608Metric` | `0603WAF3300T5E` | `C23138` | SMT-Basic |
| 35 | `R22, R23` | 2 | `1k` | `Resistor_SMD:R_0603_1608Metric` | `0603WAF1001T5E` | `UNVERIFIED` | SMT-Basic |
| 36 | `R20` | 1 | `1.1k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 37 | `R19` | 1 | `1.8k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 38 | `R50` | 1 | `3.3k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 39 | `R45, R46` | 2 | `4.7k 1%` | `Resistor_SMD:R_0603_1608Metric` | `0603WAF4701T5E` | `C23162` | SMT-Basic |
| 40 | `R3, R4` | 2 | `5.1k 1%` | `Resistor_SMD:R_0603_1608Metric` | `0603WAF5101T5E` | `C23186` | SMT-Basic |
| 41 | `R1, R2, R9–R13, R15, R21, R26, R37, R39, R43, R44, R56, R57, R59` | 17 | `10k 1%` | `Resistor_SMD:R_0603_1608Metric` | `0603WAF1002T5E` | `C25804` | SMT-Basic |
| 42 | `R34` | 1 | `15k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 43 | `R8` | 1 | `20k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 44 | `R36, R60, R61` | 3 | `22.0k / 22k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 45 | `R55` | 1 | `39.0k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 46 | `R30` | 1 | `43.2k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 47 | `R38` | 1 | `47.0k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 48 | `R16` | 1 | `47k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 49 | `R33` | 1 | `56k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 50 | `R7` | 1 | `82k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 51 | `R14, R17, R24, R25, R28, R29, R35, R40, R47, R49, R51–R53, R58` | 14 | `100k 1%` | `Resistor_SMD:R_0603_1608Metric` | `0603WAF1003T5E` | `C25803` | SMT-Basic |
| 52 | `R54` | 1 | `150k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 53 | `R32` | 1 | `180k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 54 | `R31` | 1 | `200k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 55 | `R62` | 1 | `470k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 56 | `R27` | 1 | `560k 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 57 | `J_BATT` | 1 | `JST_XH_2P` | `Connector_JST:JST_XH_B2B-XH-A_1x02_P2.50mm_Vertical` | `B2B-XH-A(LF)(SN)` | `C158012` | THT-Manual |
| 58–65 | `J_LED` (1x3), `J_TFT` (1x8), `J_SD_SPI` (1x6), `J_I2C` (1x5), `J_I2S` (1x6), `J_BUZZER` (1x2), `J_UART` (1x3), `J_EXP` (1x10) | 8 | Modular `2.54 mm` Headers | `Connector_PinHeader_2.54mm:PinHeader_1xNN_P2.54mm_Vertical` | Generic 2.54 mm | `UNVERIFIED` | THT-Manual |
| 66 | `JP_BLK` | 1 | `JP_BLK` | `Jumper:SolderJumper-3_P1.3mm_Bridged12_Pad1.0x1.5mm` | Copper bridge only | `N/A` | VIRTUAL |
| 67–79 | `TP_VBUS, TP_VSYS, TP_VBAT, TP_3V3, TP_5V_BST, TP_5V, TP_SCAP, TP_SC_MID, TP_5V_LED, TP_5V_AUX, TP_GND1, TP_ADC, TP_TX` | 13 | Net Name | `TestPoint:TestPoint_Pad_D1.5mm` | Bare PCB test pads | `UNVERIFIED` | SMT (Bare Pad) |

---

## Section 2 — Touch Panel PCB BOM (`deskflow-touch-panel`)

- **Schematic Scope:** `25` schematic entries (`9` `SMT-Basic`, `5` `SMT-Extended`, `3` `DNP` tuning pads `CT4–CT6`, `3` `PCB_FEATURE` electrodes `E1–E3`, `5` `SMT` test pads; plus `4` NPTH M3 mounting holes `H1–H4` on the PCB = `29` footprints). JLCPCB BOM/CPL CSV excludes `DNP` & `PCB_FEATURE` automatically (`11` BOM rows / `19` CPL rows).

| # | Reference(s) | Qty | Value | KiCad Footprint | MPN | LCSC Part # | Assembly Class |
|---|---|---|---|---|---|---|---|
| 1 | `U_TOUCH1, U_TOUCH2, U_TOUCH3` | 3 | `TTP223-BA6` | `Package_TO_SOT_SMD:SOT-23-6` | `TTP223-BA6` | `C80757` | SMT-Extended |
| 2 | `JT1` | 1 | `JST_GH_5P_TOUCH` | `Connector_JST:JST_GH_SM05B-GHS-TB_1x05-1MP_P1.25mm_Horizontal` | `SM05B-GHS-TB(LF)(SN)` | `C189896` | SMT-Extended |
| 3 | `CT7` | 1 | `10uF 16V` | `Capacitor_SMD:C_0805_2012Metric` | `CL21A106KOQNNNE` | `C1713` | SMT-Extended |
| 4 | `CT1, CT2, CT3` | 3 | `100nF 16V` | `Capacitor_SMD:C_0603_1608Metric` | `CL10B104KO8NNNC` | `C14663` | SMT-Basic |
| 5 | `RT1, RT2, RT3` | 3 | `220R 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 6 | `RT4, RT5, RT6` | 3 | `100R 1%` | `Resistor_SMD:R_0603_1608Metric` | `UNVERIFIED` | `UNVERIFIED` | SMT-Basic |
| 7 | `TP_PREV, TP_PLAY, TP_NEXT, TP_3V3, TP_GND` | 5 | Net Name | `TestPoint:TestPoint_Pad_D1.5mm` | Generic bare pad | `UNVERIFIED` | SMT (Bare Pad) |
| 8 | `CT4, CT5, CT6` | 3 | `DNP (0-50pF)` | `Capacitor_SMD:C_0603_1608Metric` | `DNP` | `UNVERIFIED` | **DNP** (Do Not Populate) |
| 9 | `E1, E2, E3` | 3 | `PAD_PREV / PLAY / NEXT` | `DeskFlowTouch:TouchElectrode_14x14mm_R2` | `PCB_COPPER_PAD` | `N/A` | PCB_FEATURE |

---

## Section 3 — Cable Harness (Off-Board Ordering Requirement)
- **Inter-board Cable:** `1×` 5-pin JST GH `1.25 mm` 1:1 (straight-through) cable harness (`GHR-05V-S` housings crimped to `28 AWG` PVC wires, `150–250 mm` length depending on enclosure depth).

> [!IMPORTANT]
> **Pre-Order Action List:** Before uploading the BOM CSVs to JLCPCB SMT, verify live JLCPCB stock/LCSC IDs for every `UNVERIFIED` secondary resistor/capacitor value (`220R`, `100R`, `1k`, `1.1k`, `1.8k`, `3.3k`, `15k`, `20k`, `22.0k`/`22k`, `39.0k`, `43.2k`, `47.0k`, `47k`, `56k`, `82k`, `150k`, `180k`, `200k`, `470k`, `560k`, `6.8nF`, `68pF`, `10nF`, `1uF`, `2.2uF`, `4.7uF`), `DZ1`/`DZ2` (`BZT52C2V7WS`), `D2` (`SMAJ5.0A`), `F_BAT` (`4A 1206`), `D_PG`/`D_CHG`, `SW1`/`SW2` (`B3U-1000P`), and `2.54 mm` headers.
