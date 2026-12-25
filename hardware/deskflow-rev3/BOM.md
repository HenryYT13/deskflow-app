# DeskFlow Rev 3.0 — Bill of Materials (`revision 37` Verified)

> **Source of Truth:** Extracted directly from Cuprio `3f88a833-6bbf-4639-8590-7c587f87fdb3` (`revision 37`, identical BOM to `revision 25–36`) and synchronized with `kicad/Cuprio.kicad_sch`.  
> **Machine-Readable Files:** [`manufacturing/DeskFlow_Rev3_BOM_JLCPCB.csv`](manufacturing/DeskFlow_Rev3_BOM_JLCPCB.csv) (`113` factory SMT parts), [`manufacturing/DeskFlow_Rev3_BOM_Full_115_Parts.csv`](manufacturing/DeskFlow_Rev3_BOM_Full_115_Parts.csv) (`115` total parts), [`manufacturing/DeskFlow_Rev3_DNP_List.csv`](manufacturing/DeskFlow_Rev3_DNP_List.csv) (`2` DNP local supercapacitors).

---

## 1. BOM SKU Summary (`revision 37`)

| JLCPCB Assembly Tier | Unique SKUs | Placements / Board | Feeder Fee |
| :--- | :---: | :---: | :---: |
| **Basic Parts** | `22` | `94` | `\$0.00` |
| **Preferred Extended Parts** (`SRV05-4`, `SMAJ5.0A` — verified live waiver) | `2` | `2` | `\$0.00` |
| **Paid Extended Parts** (`\$3.00` per unique SKU) | `15` | `17` | `\$45.00` |
| **DNP (Locally Sourced THT — Not Fitted by JLCPCB)** | `1` | `2` | `\$0.00` |
| **Total (`revision 37`)** | **`40`** | **`115`** (`113` SMT + `2` DNP) | **`\$45.00`** |

---

## 2. Paid Extended Parts (`15` Unique SKUs — `\$45.00` Total Feeder Fee)

| Ref(s) | MPN | LCSC | Value / Description | Package | Qty |
| :--- | :--- | :--- | :--- | :--- | :---: |
| `U1` | `ESP32-S3-WROOM-1U-N16R8` | `C3013946` | Mandatory MCU, 16 MB Flash, 8 MB OPI PSRAM, U.FL | `SMD-19.2x18mm` | 1 |
| `J1` | `TYPE-C-31-M-12` | `C165948` | USB-C 16-pin receptacle (with 2× Ø0.6 mm NPTH bosses) | `USB-C-16P-SMD` | 1 |
| `F1, F2` | `1812L300/16GR` | `C18198349` | `3 A / 16 V` resettable PTC fuse (shared USB + BAT) | `1812` | 2 |
| `J9` | `WAFER-PH2.0-2PWB` | `C3029440` | 1S Li-Ion JST-PH 2P SMD battery connector | `SMD-PH2.0-2P` | 1 |
| `U2` | `IP5306` | `C181692` | Standard (non-I2C) 1S charger + `5 V 2.1 A` boost PMIC | `ESOP-8` | 1 |
| `L1, L2, L3` | `SWPA4030S1R0NT` | `C42193` | `1.0 µH 4.15 A` shielded inductor (shared across U2/U3/U4) | `SMD-4x4mm` | 3 |
| `U3` | `TLV62569DBVR` | `C141836` | `3.3 V 2 A` synchronous step-down buck | `SOT-23-5` | 1 |
| `U8` | `TL431A-MS` | `C19272793` | `2.5 V` shunt ref (`2.75 V` supercap OVP clamp, retained) | `SOT-23` | 1 |
| `U4` | `TPS61023DRLR` | `C919459` | `3.39 V` supercapacitor backup boost converter | `SOT-563` | 1 |
| `U5` | `TPS2116DRLR` | `C3235557` | Priority 3.3 V power mux (`PWR_FAIL_N` → `GPIO38`) | `SOT-583` | 1 |
| `U6` | `SN74AHCT1G125DBVR` | `C7484` | 3.3 V → 5 V WS2812B data level shifter | `SOT-23-5` | 1 |
| `J2` | `HX PM2.54-1x8P TP H8.5-ZQ` | `C48641756` | ST7789 TFT `1×8` female SMT header (`H = 8.5 mm`) | `SMD-2.54mm-1x8P` | 1 |
| `J3` | `PM2.54-1x5PLT-H8.5-R` | `C55218896` | 3× TTP223 touch `1×5` female SMT header (preserved 1×5) | `SMD-2.54mm-1x5P` | 1 |
| `J4, J5, J8` | `PM2.54-1x6PLT-H8.5-R` | `C55218897` | Shared `1×6` female SMT header (MicroSD, I2S, UART/I2C) | `SMD-2.54mm-1x6P` | 3 |
| `J6, J7` | `PM2.54-1x3PLT-H8.5-R` | `C55218894` | Shared `1×3` female SMT header (WS2812B, Buzzer) | `SMD-2.54mm-1x3P` | 2 |

---

## 3. Preferred Extended Parts (`2` SKUs — `\$0.00` Feeder Fee Waiver)

| Ref | MPN | LCSC | Value / Description | Package | Qty |
| :--- | :--- | :--- | :--- | :--- | :---: |
| `D1` | `SRV05-4` | `C7420376` | `5 V` 4-channel USB ESD array (`DP/DM/CC1/CC2/VBUS`) | `SOT-23-6L` | 1 |
| `D3` | `SMAJ5.0A` | `C2925443` | `5 V 400 W` USB VBUS surge TVS diode | `SMA` | 1 |

---

## 4. Basic Parts (`22` Unique SKUs — `\$0.00` Feeder Fee)

Includes `U7` (`XC6206P332MR-G` `C5446` `3.3 V 200 mA` LDO), `Q1/Q2` (`AO3401A` `C15127`), `Q3` (`AO3400A` `C20917`), `D2` (`1N4148WS` `C2128`), `SW1/SW2/SW3` (`TS-1187A-B-A-B` `C318884`), `LED1/LED2` (`KT-0805G` `C2297`), `LED3` (`KT-0603R` `C2286`), capacitors (`100 nF` `C14663` ×14, `1 µF` `C15849` ×3, `10 µF` `C15850` ×7, `22 µF` `C45783` ×16), and 0603 resistors (`22 Ω` `C23345` ×5, `100 Ω` `C22775` ×2, `330 Ω` `C23138` ×1, `1 kΩ` `C21190` ×3, `5.1 kΩ` `C23186` ×2, `10 kΩ` `C25804` ×10, `22 kΩ` `C31850` ×1, `33 kΩ` `C4216` ×1, `100 kΩ` `C25803` ×11, `330 kΩ` `C23137` ×1, `470 kΩ` `C23178` ×1). Full line-by-line list in [`manufacturing/DeskFlow_Rev3_BOM_Full_115_Parts.csv`](manufacturing/DeskFlow_Rev3_BOM_Full_115_Parts.csv).

---

## 5. DNP Parts (Locally Sourced — Installed by Qualified Technician)

| Ref(s) | MPN | Value | Package | Qty | Notes |
| :--- | :--- | :--- | :--- | :---: | :--- |
| `SC1, SC2` | `TV0820-3R0335-R` | `3.3 F 3.0 V` | `THT-D8.0mm-P3.5mm` | 2 | 1S2P brownout hold-up bank (`dnp: true`, `in_bom: no`). |

---

## 6. Pending Post-Approval BOM Delta (`SW4` + `SW5` Mode B — NOT on `rev 37`)

If Kerem approves the Mode B power-switch proposal (`+13` net SMT placements → `128` total parts, `+1` unique Extended SKU → `16` Paid Extended):
- `SW4, SW5`: `SS-3235S-L1` (`C500055`, DPDT R/A SMT slide switch, `50 mA @ 12 V`, **1 shared Extended SKU = `+\$3.00`**) × 2
- `Q1B, Q4A, Q4B, Q5, Q6`: `AO3401A` (`C15127`, **Basic**, already in BOM) × 5
- `D4`: `SS34` (`C8678`, `3 A / 40 V` Schottky SMA, **Basic**) × 1
- `D5, D6`: `1N4148WS` (`C2128`, **Basic**, already in BOM) × 2
- `R41, R42, R43`: `100 kΩ` (`C25803`, **Basic**, already in BOM; existing `R7` reused) × 3
