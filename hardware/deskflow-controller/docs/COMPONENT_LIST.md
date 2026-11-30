# DeskFlow Controller Rev 2.1 — Complete Component & BOM Summary (1S2P Audited)

**Source Files:**  
- JLCPCB SMT BOM: [`REV21_JLCPCB_SMT_BOM.csv`](REV21_JLCPCB_SMT_BOM.csv) (**`32` rows, `87` SMT parts**: **`21` unique Basic SKUs (`79` parts) + `8` unique Extended SKUs (`8` parts)**)
- External / Manual BOM: [`REV21_EXTERNAL_MODULE_BOM.csv`](REV21_EXTERNAL_MODULE_BOM.csv) (**`20` line items**; note `MOD_BUCK2` is **OPTIONAL / UNPOPULATED** in Single-Buck backed-up default!)
- Excluded Copper-Only Solder Jumpers (`6` items): `JP_SINGLE_BUCK`, `JP_AUD_GAIN`, `JP_TFT_VCC`, `JP_SD_VCC`, `JP_I2C_PU1`, `JP_I2C_PU2`.

---

## 1. JLCPCB SMT Extended SKUs (`8` Unique Extended Parts — $3.00/SKU Setup Fee Tier)

| Designator | Part / Function | LCSC Part # | Package / Footprint | Verified Basis |
|---|---|---|---|---|
| `U1` | `ESP32-S3-WROOM-1-N16R8` | `C2913202` | `RF_Module:ESP32-S3-WROOM-1` | Verified SKU & datasheet |
| `J_USB` | `TYPE-C-31-M-12` (16-pin USB-C) | `C165948` | `USB_C_Receptacle_HRO_TYPE-C-31-M-12` | Verified SKU (check 4 oval+2 NPTH pads in PCB!) |
| `D_ESD` | `USBLC6-2SC6` (USB ESD + VBUS) | `C2827654` | `SOT-23-6` | Verified SKU & datasheet (`V_RM=5.25V`) |
| `D_TVS` | `SMAJ6.0A/TR13` (`VBUS` Surge) | `C118308` | `D_SMA` | Verified SKU (`V_RWM=6.0V, V_C=10.3V`) |
| `U7` | `SN74AHCT1G125DBVR` (`3V3->5V`) | `C7484` | `SOT-23-5` | Verified SKU |
| `U_SC_BST` | `TPS61023DRLR` (`1S2P -> 3.39V`) | `C919459` | `SOT-563` | Verified SKU & datasheet (`3.7A` valley SW) |
| `L_SCAP` | `SWPA4030S1R0NT` (`1.0 µH 4.15 A`) | `C42193` | `L_Sunlord_SWPA4030S` | Verified SKU & datasheet (`5.7 A` I_sat) |
| `U_MUX` | `TPS2116DRLR` (`3.3V` Priority Mux) | `C3235557` | `Package_SOT-583_TPS2116` | Verified SKU & datasheet (`0.92–1.08V` VREF) |

---

## 2. Notable JLCPCB SMT Basic SKUs (`21` Unique Basic SKUs, `79` Parts)

Includes `XC6206P332MR` (`U_SC_LDO`, `C5446`), `1N4148WS` (`D_SC_CHG`, `C2128`), `BZT52C2V7` (`DZ_OVP`, `C10682`), `AO3401A` (`Q_REV`, `Q_BLK_P`, `C15127`), `AO3400A` (`Q_BLK_N`, `C20917`), `TS-1187A` switches (`SW1–3`, `C318884`), `22 µF 25 V` `0805` (`C45783`), `10 µF 16 V` `0805` (`C15850`), `1 µF 16 V` (`C15849`), `100 nF 16 V` (`C14663`), `470 kΩ` (`C2907171`), `330 kΩ` (`C23137`), `100 kΩ` (`C25803`), `33 kΩ` (`C17633`), `10 kΩ` (`C25804`), `5.1 kΩ` (`C23186`), `1 kΩ` (`C21190`), `330 Ω` (`C23138`), `100 Ω` (`C22775`), `22 Ω` (`C23345`), and Green `0603` LEDs (`C72043`).

---

## 3. External Modules & Manual THT Parts (`20` Line Items)

- **Owner Already Owns (`2`):** `J_TFT` (`ST7789 240×320` 8-pin female socket), `J_BUZZER` (Active-LOW 3-pin buzzer module on `+3V3_MCU`).
- **Confirmed Manual THT Hardware (`9`):** `SC1, SC2` (`2× Eaton TV0820-3R0335-R` `3.3 F / 3.0 V` in **1S2P parallel**), `J_BATT` (`JST-PH B2B-PH-K` + protected 18650 w/ BMS+NTC), `PTC_BAT` (`RXEF250`), `C_BK1, C_LED1, C_AUD1` (`3× 220 µF 16 V` THT), `J_LED`, `J_EXP`, `J_UART`.
- **Provisional Modules Requiring Physical Measurement Before PCB Layout (`8` + `1` Optional DNP):**
  - `MOD_IP5306` (`MH-CD42 / IP5306` 5 V boost+charger board)
  - `MOD_BUCK1` (`Mini-360` or `MP1584EN` `3.30 V` buck — leave **`MOD_BUCK2` UNPOPULATED/DNP** under default Single-Buck `JP_SINGLE_BUCK 1-2`!)
  - `MOD_AUDIO` (`MAX98357A` I2S amp breakout)
  - `MOD_SD` (`3.3 V` bare MicroSD SPI or `5 V` Catalex — set `JP_SD_VCC` `1-2` default for `3.3 V`)
  - `MOD_TTP_PLAY`, `MOD_TTP_NEXT`, `MOD_TTP_PREV` (`3× TTP223`, `A=0, B=0` Active-HIGH momentary)

> **Provisional Cost Impact:** Removing `2S` balancing circuitry (`4× 22 Ω`->`3× 22 Ω`, `1× MOD_BUCK` active by default) and adding `XC6206P332MR` (Basic) + `TPS61023DRLR` + `SWPA4030S1R0NT` + `1N4148WS` + `BZT52C2V7` shifts Extended SKU count to **`8` SKUs** (`+$6.00` setup fees for `U_SC_BST` + `L_SCAP`, `~$1.20–2.00` incremental BOM cost on 5 pcs) while achieving a genuine, non-destructive `3.0 V`-compliant `1S2P` backup subsystem. *(Exact vendor checkout pricing not queried live; verify at JLCPCB checkout.)*
