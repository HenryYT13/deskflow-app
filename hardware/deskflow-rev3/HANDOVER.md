# DeskFlow Rev 3.0 — Master Engineering Handover

> **Read this document completely before taking any action on DeskFlow Rev 3.0.**  
> **DO NOT create a new/replacement Cuprio board.** Always continue on existing Cuprio Connect board **`3f88a833-6bbf-4639-8590-7c587f87fdb3`** (short ID: `3F88A8`).  
> **DO NOT approve fabrication, click Sign off, or submit any manufacturing orders/payments** until qualified electrical engineering sign-off (Kerem) and explicit owner approval are received.

---

## 1. Project Overview

### 1.1 What DeskFlow Is
DeskFlow (`HenryYT13/deskflow-app`) is a multi-device study/productivity ecosystem combining a physical **ESP32 desk hardware station** with native clients on **Android** (Kotlin/Compose), **Windows** (C#/WinUI 3), **Linux** (Python/GTK4+Libadwaita), and **macOS** (SwiftUI), coordinated by an external backend (`https://df.api.thetechdude.io.vn`) and MQTT broker (`10th012013.duckdns.org:1883`).

### 1.2 Purpose of the DeskFlow Rev 3.0 Mainboard PCB
DeskFlow Rev 3.0 replaces breadboard/module-jumper wiring and the earlier `108 × 86 mm` Rev 2.0/2.1 designs (`hardware/deskflow-controller/`) with a compact, single-sided Top SMT, 4-layer production-ready mainboard (`94.0 × 70.0 mm`) engineered for:
- **JLCPCB Economic PCBA** assembly (`5` bare PCBs, `2` assembled boards).
- Full compatibility with the existing ESP32-S3 firmware (`firmware-esp32/deskflow_s3/s3_hardware_config.h` and `deskflow_s3.ino`).
- Mandatory supercapacitor brownout hold-up with early-warning interrupt (`PWR_FAIL_N` on `GPIO38`) for safe state preservation on power loss.
- Science-fair commercial-product presentation quality (minimalist silkscreen, clear branding, organized zones, readable pinout legends).

### 1.3 Current Revision & Development Stage
- **Live Cuprio Board (`3f88a833-6bbf-4639-8590-7c587f87fdb3`):** **`revision 37`** — 100% routed (`270/270` connections), `115` parts (`113` factory Top SMT + `2` DNP radial supercapacitors), `0` blocking ERC/DRC errors, `0` JLCPCB DFM findings, `0` Case Studio enclosure errors.
- **Synchronized KiCad 10 Project (`hardware/deskflow-rev3/kicad/`):** Root-cause fixed from the Cuprio export (`J1` `NP1/NP2` schematic parity resolved while preserving physical NPTH holes, `SC1/SC2` DNP/BOM synchronized, all 5 courtyard DRC checks enabled with zero suppression, `cuprio.pretty` synced) — verified with **`kicad-cli 10.0.8`**: **`ERC = 0`, `DRC = 0`, `Unconnected = 0`, `Schematic Parity = 0`**.
- **Development Stage:** **Design-complete baseline awaiting independent electrical engineering review (Kerem)**. A proposed power-switch upgrade (**`SW4` BAT ON/OFF + `SW5` MASTER ON/OFF Mode B**) is fully specified and costed, but **intentionally NOT implemented on the PCB yet** pending Kerem's engineering sign-off.

### 1.4 System Relationship (Hardware ↔ Firmware ↔ Apps ↔ Backend)
- **Hardware (`hardware/deskflow-rev3/`) ↔ Firmware (`firmware-esp32/deskflow_s3/`):** Uses `ESP32-S3-WROOM-1U-N16R8` (`16 MB` QSPI Flash, `8 MB` Octal PSRAM, external U.FL antenna) compiled with `DESKFLOW_CUSTOM_PCB_REV2_1=1` (enables `DESKFLOW_TOUCH_PANEL_TTP223=1` Active-HIGH on `GPIO4/5/6` and `PWR_FAIL_PIN=38`).
- **Firmware ↔ Backend/MQTT:** Connects over Wi-Fi (external U.FL antenna) to MQTT broker + HTTPS backend endpoints; exposes native USB-C (`GPIO19/20`, `USBMode=hwcdc`) for programming/debug and `J8` UART0 (`GPIO43/44`) + reserved I2C (`GPIO8/9`).
- **Companion Touch Board:** Pairs via `J3` (`1×5` female header, preserved 1×5) with `hardware/deskflow-touch-panel/` (`3× TTP223-BA6`).

---

## 2. Current Verified Design (`revision 37` + `kicad/`)

### 2.1 Board Stackup & Mechanical Envelope (VERIFIED)
- **Dimensions:** `94.0 × 70.0 × 1.6 mm`, `2.0 mm` rounded corners, FR-4, Lead-Free/Standard HASL, **Green** solder mask, White silkscreen.
- **4-Layer Stackup:** `Top` (components + signal/power routing + `GND` pour), `In1` (solid `GND` plane), `In2` (solid `3V3_MCU` plane), `Bottom` (signal/power routing + `GND` pour, **zero bottom SMD components**).
- **Mounting Holes:** 4× M3 (`Ø3.2 mm` drill) at `(4.5, 4.5)`, `(89.5, 4.5)`, `(4.5, 65.5)`, `(89.5, 65.5)` mm.

### 2.2 MCU & RF Architecture (VERIFIED)
- **Module (`U1`):** `ESP32-S3-WROOM-1U-N16R8` (`C3013946`, Extended) — `16 MB` QSPI Flash, `8 MB` OPI PSRAM (`GPIO26–37` reserved internally), external **U.FL** coax connector positioned cleanly at top-right of the module in the `CORE` zone (requires external 2.4 GHz U.FL antenna pigtail; keep `~8 mm` coax bend clearance above socket).
- **Controls:** `SW1` (`RESET` → `MCU_EN` with `R1 10 kΩ` + `C1 1 µF` RC delay), `SW2` (`BOOT` → `GPIO0` with `R2 10 kΩ` + `C2 100 nF`).
- **Native USB-C (`J1`):** `TYPE-C-31-M-12` (`C165948`, 16-pin SMD) with `R3/R4` `5.1 kΩ` CC1/CC2 UFP pull-downs, `D1` `SRV05-4` (`C7420376`, Preferred Extended `\$0`) ESD array, `D3` `SMAJ5.0A` (`C2925443`, Preferred Extended `\$0`) 400 W VBUS TVS, `F2` `1812L300/16GR` (`C18198349`, `3 A / 16 V` PTC), and `R5/R6` `22 Ω` series resistors. `USB_DP_MCU / USB_DM_MCU` routed on Top layer at **`Z_diff = 93 Ω`**, `33.9 mm` length, `1.34 mm` skew (`0` unmatched vias).

### 2.3 Power, Battery & Brownout Backup Architecture (VERIFIED — PENDING ELECTRICAL SAFETY SIGN-OFF)
- **Battery Input (`J9`):** `WAFER-PH2.0-2PWB` (`C3029440`, SMD JST-PH 2P) for protected 1S Li-Ion cell → `F1` (`1812L300/16GR`, `3 A / 16 V` PTC) → `Q1` (`AO3401A` `C15127`, Basic reverse-polarity P-MOSFET with `R7 100 kΩ` pull-down) → `VBAT_PMIC`.
- **Battery Telemetry:** `R8/R9` (`100 kΩ / 100 kΩ` 2:1 divider + `C7 100 nF`) feeds `GPIO1` (`ADC1_CH0`, Wi-Fi-safe ADC1).
- **5 V PMIC & Charger (`U2`):** Standard (non-I2C) **`IP5306`** (`C181692`, ESOP-8, `5 V / 2.1 A` boost + `2.1 A` charger) + shared `L1` `SWPA4030S1R0NT` (`C42193`, `1 µH 4.15 A`), `SW3` (`IP5306 KEY` tactile switch), `LED2` (`CHG` green), `LED3` (`5V` red). *(Verified: `deskflow_s3.ino` has NO `IP5306` I2C driver.)*
- **Primary 3.3 V Rail (`U3`):** `TLV62569DBVR` (`C141836`, SOT-23-5, `2 A` sync buck, `R11 100 kΩ / R12 22 kΩ` → `3.327 V`) + shared `L2` `1 µH 4.15 A` → `3V3_BUCK`.
- **Mandatory Supercapacitor Brownout Backup (1S2P, DNP Local Supercaps):**
  - **Charger (`U7` — RESOLVED):** **`XC6206P332MR-G`** (`C5446`, Basic `3.30 V 200 mA` LDO, SOT-23-3L) fed by `5V_SYS` → `D2` (`1N4148WS` reverse-blocking) → `R13//R14//R15` (`3 × 22 Ω` series/current limit = `7.33 Ω` eq. — note: check schematic connectivity in `KNOWN_ISSUES.md`, they are wired in series `SC_CHG_IN→R13→SC_CHG_N1→R14→SC_CHG_N2→R15→V_SCAP` = **`66 Ω`** total! Verify this carefully during Kerem's review!) → `V_SCAP`.
  - **Hold-Up Storage (`SC1`, `SC2`, DNP):** Two `TV0820-3R0335-R` (`3.0 V 3.3 F`, `Ø8.0 × H20.5 mm`, `3.5 mm` pitch THT, marked `dnp: true` & `in_bom: no`, sourced locally & installed by a qualified technician) in **1S2P** (`6.6 F @ 2.75 V`).
  - **Overvoltage Clamp (`U8`, Retained Pending Review):** `TL431A-MS` (`C19272793`, SOT-23) with `R18 = 1 kΩ` / `R19 = 10 kΩ` → precision **`2.75 V`** clamp ($2.5 \times (1 + 1/10)$) + `R16/R17` (`10 kΩ` bleed resistors).
  - **Backup Boost (`U4`):** `TPS61023DRLR` (`C919459`, SOT-563, `R20 470 kΩ / R21 100 kΩ` → `3.39 V`) + shared `L3` `1 µH 4.15 A` → `3V3_SCAP`.
  - **Priority Power Mux (`U5`):** `TPS2116DRLR` (`C3235557`, SOT-583) arbitrates `3V3_BUCK` (`VIN1`) vs `3V3_SCAP` (`VIN2`) onto `3V3_MCU` (`4 × 22 µF` switchover hold-up `C26–C29`), driving open-drain `PWR_FAIL_N` (`GPIO38`, `R25 10 kΩ` pull-up) LOW on main-rail drop.

> [!WARNING]
> **Critical Detail Flagged for Kerem's Review (`R13/R14/R15` Topology):** Inspecting `revision 29/37` `design` netlist shows `R13` (`SC_CHG_IN ↔ SC_CHG_N1`), `R14` (`SC_CHG_N1 ↔ SC_CHG_N2`), and `R15` (`SC_CHG_N2 ↔ V_SCAP`) are wired in **series** (`22 + 22 + 22 = 66 Ω`, limiting peak initial charge current from `~2.7 V` to `~41 mA`, `τ ≈ 66 × 6.6 = 436 s ≈ 7.3 min`, `~20 min` full charge), NOT parallel (`7.33 Ω`). This is thermally very safe for `0603` resistors and `XC6206` (`200 mA` max) while giving ~`40 mA` trickle charging; Kerem should verify whether `66 Ω` charge time (~15–20 min to 95%) is acceptable or if lower series resistance (e.g., `3 × 10 Ω` or `22 Ω` parallel) is preferred!

### 2.4 Peripheral Connectors & Firmware GPIO Assignments (100% VERIFIED)
All peripheral headers are `2.54 mm` pitch `H = 8.5 mm` Top SMT female headers (consolidated SKUs, `J3` preserved as `1×5`):

| Ref | Peripheral | Header / SKU | Pinout (Pin 1 → N) | Verified `s3_hardware_config.h` GPIOs |
| :--- | :--- | :--- | :--- | :--- |
| **`J2`** | ST7789 240×320 TFT | 1×8 (`C48641756`) | `1:GND, 2:3V3, 3:SCK, 4:MOSI, 5:RST, 6:DC, 7:CS, 8:BLK` | `SCK=12, MOSI=11, RST=15, DC=14, CS=10, BLK=2 (via Q2/Q3)` |
| **`J3`** | 3× TTP223 Touch Panel | **1×5 (`C55218896`)** | `1:3V3, 2:GND, 3:PLAY, 4:NEXT, 5:PREV` | `PLAY=4, NEXT=5, PREV=6` (`100 kΩ` PD, Active-HIGH) |
| **`J4`** | MicroSD SPI Module | 1×6 (`C55218897`) | `1:CS, 2:SCK, 3:MOSI, 4:MISO, 5:3V3, 6:GND` | `CS=16 (+10k PU), SCK=12, MOSI=11, MISO=13 (+10k PU)` |
| **`J5`** | MAX98357A I2S Amp | 1×6 (`C55218897`) | `1:5V, 2:GND, 3:SD_MODE, 4:DIN, 5:BCLK, 6:LRC` | `SD_MODE=18 (+100k PD), DIN=41, BCLK=21, LRC=40` |
| **`J6`** | 24× WS2812B LED Ring | 1×3 (`C55218894`) | `1:5V, 2:DIN(5V), 3:GND` | `LED_DATA=7` → `U6 SN74AHCT1G125` + `R36 330 Ω` |
| **`J7`** | Piezo Buzzer Module | 1×3 (`C55218894`) | `1:3V3, 2:IO, 3:GND` | `BUZZER=17` (`R38 10k PU`, `R39 100 Ω` series) |
| **`J8`** | UART0 Debug + I2C | 1×6 (`C55218897`) | `1:3V3, 2:GND, 3:TX0, 4:RX0, 5:SDA, 6:SCL` | `TX0=43, RX0=44, SDA=8, SCL=9` |
| **`J9`** | 1S Li-Ion Battery | PH2.0 2P (`C3029440`) | `1:VBAT(+), 2:GND(-)` | `PIN_BATTERY=1` (`ADC1_CH0`, 2:1 divider) |

---

## 3. Manufacturing Requirements (Original Baseline vs. Latest Confirmed Decisions)

To prevent any drift or silent substitution, both the original baseline goals and the latest owner-approved decisions are recorded explicitly (full history in [`REQUIREMENTS.md`](REQUIREMENTS.md) and [`COST_ANALYSIS.md`](COST_ANALYSIS.md)):

| Requirement | Original Baseline Target | **Latest Confirmed & Approved Direction (GOVERNING)** |
| :--- | :--- | :--- |
| **Assembly Tier & Quantity** | JLCPCB Economic PCBA, `5` PCBs (`2` assembled) | **Preserved:** JLCPCB Economic PCBA, `5` bare 4L PCBs + `2` assembled boards. |
| **Layers & SMT Sides** | 2L vs 4L comparison; double-sided allowed | **Approved 4-layer, single-sided Top SMT** (`Top / In1 GND / In2 3V3_MCU / Bottom`), zero bottom SMD parts. |
| **Mandatory MCU** | `ESP32-S3-WROOM-1U-N16R8` | **Mandatory & preserved** (`C3013946`). |
| **Brownout Backup** | Mandatory; local supercaps allowed | **Mandatory & preserved** (`SC1/SC2` DNP `1S2P 3.0 V 3.3 F`, installed by qualified technician; `U8 TL431A-MS` retained pending review). |
| **Peripheral Headers** | SKU consolidation; keep `J3` as 1×5 | **Approved factory-assembled Top SMT headers** (`J4/J5/J8` shared 1×6, `J6/J7` shared 1×3, `J3` preserved 1×5). |
| **Solder Mask** | Not initially specified | **Green retained** because JLCPCB restricts 4L Economic PCBA to Green without the `+\$17.50` Standard PCBA fee. *(Matte Black preferred ONLY if live JLCPCB cart allows 4L Economic without extra fees.)* |
| **Cost Target** | Initial target USD 50–60 | **Accepted `\$80.99` → `\$84.01` verified `rev 37` baseline** (incl. 15 Paid Extended SKUs = `\$45.00`, 2 Preferred waivers `\$0`); **target near USD 90 (`\$88.47` est.)** after optional post-approval `SW4`/`SW5` Mode B addition. |
| **Power Switches (`SW4`/`SW5`)** | Not in original rev 25/37 | **Proposed Mode B (`SW4` BAT isolation + `SW5` MASTER cuts system & charging), HELD pending Kerem's independent engineering sign-off.** |
| **Manufacturing Gate** | Do not approve/order yet | **STRICT HOLD:** No fabrication approval, sign-off, or payment until Kerem approves electrical safety and owner authorizes release. |

---

## 4. Current Verification Status (Verified Facts Only)

| Check | Scope | Result | Status |
| :--- | :--- | :--- | :--- |
| **KiCad 10 ERC** (`reports/KiCad10_ERC_Report.json`) | `kicad/Cuprio.kicad_sch` (115 symbols) | **`0` errors, `0` warnings** | **FIXED & VERIFIED** |
| **KiCad 10 DRC + Parity + Courtyards** (`reports/KiCad10_DRC_Parity_Report.json`) | `kicad/Cuprio.kicad_pcb` (all 5 courtyard rules enabled, zero suppression) | **`0` DRC, `0` unconnected, `0` parity** | **FIXED & VERIFIED** |
| **Cuprio `rev 37` ERC/DRC** (`reports/ERC_DRC_Report_Rev37.txt`) | Live board `3F88A8` `rev 37` | **`0` blockers**, `270/270` routed, `9` advisory notes | **VERIFIED** |
| **Cuprio `rev 37` Electrical** (`reports/Electrical_Impedance_Report_Rev37.txt`) | USB differential pairs | **`USB_DP_MCU/DM_MCU`: `93 Ω`, `1.34 mm` skew** | **VERIFIED** |
| **Cuprio `rev 37` JLCPCB DFM** (`reports/DFM_JLCPCB_PCBWay_Report_Rev37.txt`) | JLCPCB manufacturing preset | **`0` findings (PASS)** *(PCBWay notes 0.125 vs 0.15 mm via annular ring)* | **VERIFIED** |
| **Cuprio `rev 37` Enclosure** (`reports/Enclosure_Clearance_Report_Rev37.txt`) | Case Studio 3D solids (`99×75×18.5 mm` baseline) | **`0` errors, `0` warnings** *(see Z-height note below)* | **VERIFIED** |
| **Silkscreen Checks** (`kicad/Silkscreen-checks.json` + visual inspection) | Minimalist commercial top + bottom silkscreen | **`0` conflicts, `0` undersized** | **VERIFIED** |
| **Electrical Safety & `SW4`/`SW5` Mode B** | Independent qualified engineer (Kerem) | **PENDING SIGN-OFF** | **OPEN BLOCKER** |
| **Physical Module Pinout Measurement (`J2–J7`)** | Physical bench hardware modules | **PENDING USER MEASUREMENT** | **OPEN BLOCKER** |
| **Official Cuprio Web JLCPCB CPL Rotation Calibration** | Manual download from Cuprio web UI | **PENDING MANUAL EXPORT AT RELEASE** | **OPEN** |

---

## 5. Prioritized Remaining Work

1. **P0 — Qualified Electrical Engineering Review (Kerem):** Review `reports/ENGINEERING_REVIEW_KEREM.md` and `KNOWN_ISSUES.md` (verify `IP5306`, `U7 XC6206 + R13/R14/R15 66 Ω series + U8 TL431 2.75 V`, `U4/U5` brownout hold-up, AND decide approve/modify/reject for `SW4`/`SW5` Mode B including paralleled `Q1A/B + Q4A/B` SOA, `D4 SS34` USB-only bypass, `Q6` back-feed, `D5/D6`, and `R8/R9` ADC tap).
2. **P0 — Physical Peripheral Module Pinout Audit (`J2–J7`):** Measure actual ST7789, TTP223, MicroSD, MAX98357A, WS2812B, and buzzer breakout modules with a multimeter/datasheet to confirm 1:1 pin order match with `FIRMWARE_COMPATIBILITY.md`.
3. **P1 — Implement Approved Power Changes on Cuprio `3F88A8` (ONLY after P0 sign-off):** If Kerem approves `SW4`/`SW5` Mode B (or requests modifications), apply the approved schematic/BOM delta to Cuprio `3F88A8`, relocate `J7` to lower-left `(5.0, 56.0)`, align `J1 + SW4 + SW5` along the top edge (`11.5 mm` pitch), re-route, and re-run Cuprio ERC/DRC/Electrical/JLCPCB DFM/Case checks.
4. **P1 — Enclosure Mechanical Z-Height Check:** Update DeskFlow's 3D enclosure CAD (`hardware/enclosure/` or external SCAD) to provide **`>= 22–24 mm`** internal Z headroom above PCB for plugged `J2–J8` harnesses + upright `Ø8 × 20.5 mm` `SC1/SC2` (or `>= 16 mm` if `SC1/SC2` leads are bent 90° flat), plus top-wall switch cutouts if Mode B is implemented.
5. **P2 — Final Manual Cuprio Web Export & Live JLCPCB Quote Check:** Once the final revision is locked, manually download the official Cuprio web export (`Gerbers`, `KiCad ZIP`, `BOM.csv`, and JLCPCB-rotation-calibrated `CPL.csv`), apply `scripts/verify_kicad.py` if needed, upload to JLCPCB's live quote tool to verify 3D component orientation and whether Green (`\$84–\$88.50`) or Matte Black remains on Economic PCBA, and obtain explicit owner authorization before ordering.

---

## 6. Resume Instructions for the Next AI Agent (Debian Linux / Antigravity CLI)

1. Read `hardware/deskflow-rev3/HANDOVER.md`, `CURRENT_STATUS.md`, `KNOWN_ISSUES.md`, and `CUPRIO_MCP_GUIDE.md`.
2. Call `connect_read(board_id="3f88a833-6bbf-4639-8590-7c587f87fdb3", include_design=false)` via Cuprio Connect MCP to confirm the board is still at `revision 37` (`115` parts, `270/270` routed, `0` blockers).
3. Run `python3 hardware/deskflow-rev3/scripts/verify_kicad.py` on Debian (if `kicad-cli` is installed) to confirm `ERC=0, DRC=0, Unconnected=0, Parity=0`.
4. **Do NOT repeat** the completed silkscreen cleanup, `U7` reconciliation, KiCad `J1 NP1/NP2` / `SC1/SC2` / courtyard fixes, or cost baseline recalculations.
5. Wait for the user to provide Kerem's engineering review feedback and physical `J2–J7` pinout confirmation before modifying any copper, schematic, or BOM, and NEVER approve fabrication or place orders without explicit user approval.
