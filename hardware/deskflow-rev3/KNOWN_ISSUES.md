# DeskFlow Rev 3.0 — Known Issues, Warnings & Engineering Risks

This log explicitly separates **already-fixed issues** from **open/pending engineering issues** so the next agent never wastes time redoing completed work or overlooking real risks.

---

## 1. Open Blockers (MUST Resolve Before Fabrication Approval)

### 1.1 Independent Electrical Safety Sign-Off (Kerem) — **PENDING**
Automated ERC/DRC cannot certify electrical safety, thermal margins, or power sequencing. Kerem must review and sign off on:
- **`R13/R14/R15` Supercapacitor Charge Resistance Topology (`66 Ω` Series vs. Parallel):**
  - *Observed in Cuprio `rev 29/37` netlist:* `R13` (`SC_CHG_IN ↔ SC_CHG_N1`), `R14` (`SC_CHG_N1 ↔ SC_CHG_N2`), `R15` (`SC_CHG_N2 ↔ V_SCAP`) are wired in **series** (`3 × 22 Ω = 66 Ω`), NOT parallel (`7.33 Ω`).
  - *Electrical impact:* From `U7` (`3.30 V`) minus `D2` (`~0.6 V` → `~2.7 V`), peak initial charge current into `0 V` supercaps is `~41 mA` (`P ≈ 37 mW`/resistor — very safe for `0603` & `XC6206 200 mA` max), with RC time constant $\tau = 66\text{ }\Omega \times 6.6\text{ F} = 436\text{ s}$ (`~7.3 min`, reaching `~95%` in `~20 min`). Confirm whether `~15–20 min` charge time is acceptable or if lower resistance is wanted.
- **`U8` (`TL431A-MS`, `2.75 V`) OVP Shunt Dissipation:** Confirm steady-state shunt current and SOT-23 thermal margin under `U7` (`3.30 V`) worst-case `+2%` tolerance (`3.37 V`) and hot `D2` (`0.45 V` drop).
- **`IP5306` (`U2`) + `F1`/`F2` (`3 A 16 V` PTCs) + `Q1` (`AO3401A`):** Verify charging/boost thermals, reverse-polarity behavior, and `1812L300/16GR` hold/trip currents (`3.0 A` hold / `5.0 A` trip) against real 1S cell BMS limits.
- **Pending `SW4` (BAT) & `SW5` (MASTER Mode B) Power Proposal (NOT YET IMPLEMENTED):**
  - Paralleled `Q1A//Q1B` + `Q4A//Q4B` (4× Basic `AO3401A`, `<0.24 W/FET` @ `3 A` hot / `0.441 W/FET` @ `4.1 A` abs. peak): evaluate current sharing during slow transitions & hot-plug inrush SOA vs. upgrading to a lower-$R_{\text{DS(on)}}$ dual P-MOSFET (`+\$3.00` Extended SKU).
  - `IP5306` + `D4` (`SS34` Schottky) USB-only bypass (`~4.5–4.6 V` when `SW4 = OFF`): verify no harmful back-powering into `IP5306 VOUT`/`SW` and verify `WS2812B` / `MAX98357A` logic/supply margins.
  - `Q6` (`AO3401A`) Mode B USB cutoff orientation & `D4` reverse blocking (ensure zero battery boost leakage onto unplugged USB-C `VBUS`).
  - `D5`/`D6` (`1N4148WS`) gate steering isolation and $|V_{\text{GS}}|$ margin at `4.5 V` minimum USB input.
  - `R8/R9` (`100 kΩ/100 kΩ`) VBAT ADC divider tap location (recommend `VBAT_PMIC` downstream of `Q1/Q4` for `<1 µA` shelf drain and zero `GPIO1` ESD phantom-powering when `SW4 = OFF`).
  - `SW5` Pole B pulling `U4` (`TPS61023 EN`, Pin 2) to `GND` when `OFF` (confirm instant shutdown with zero zombie supercap run-on).

### 1.2 Physical Peripheral Module Pinout Verification (`J2–J7`) — **PENDING**
- Current pinouts in `FIRMWARE_COMPATIBILITY.md` are verified against `s3_hardware_config.h` and Rev 2.1 docs, **but the physical breakout boards owned by the user have NOT been bench-measured yet** (especially `J2` ST7789 8-pin order, `J4` MicroSD 6-pin order, `J5` MAX98357A 6-pin order, `J6` WS2812B 3-pin order, and `J7` Buzzer 3-pin Active-LOW vs Active-HIGH order).

### 1.3 Enclosure Internal Z-Height & Switch Cutouts — **PENDING**
- `connect_case` baseline (`99 × 75 × 18.5 mm`) has only `9.5 mm` above the PCB (`1.0 mm` above the `8.5 mm` `J2–J8` female headers) and does NOT accommodate plugged jumper harnesses or upright `SC1`/`SC2` (`TV0820-3R0335-R`, `Ø8.0 × H20.5 mm`).
- **Required CAD adjustment:** Allow **`>= 22–24 mm`** internal Z headroom above PCB (upright `SC1/SC2` + harnesses), OR bend `SC1/SC2` leads `90°` flat (`~9 mm` high) with `>= 16 mm` internal ceiling for angled plugs. Also add top-wall switch cutouts if `SW4`/`SW5` Mode B is approved.

### 1.4 Official Cuprio Web CPL Rotation Calibration — **PENDING MANUAL EXPORT**
- Cuprio Connect MCP cannot download export files. `manufacturing/DeskFlow_Rev3_CPL_KiCad.csv` uses KiCad footprint rotations (which can differ by `90°`/`180°` from JLCPCB's feeder orientation!).
- **Action at release:** Manually download `DeskFlow-Rev-3-0-CPL.csv` directly from the Cuprio web UI AND visually verify every IC/diode/connector orientation in JLCPCB's live 3D SMT placement viewer before ordering.

---

## 2. Known Advisory Warnings (Non-Blocking on JLCPCB)

| Source | Warning | Affected Nets / Coords | Assessment |
| :--- | :--- | :--- | :--- |
| Cuprio `rev 37` DRC | `26` bends `>= 90°` | `5V_SYS` at `(34.7, 42.0)`, `(28.3, 59.0)`, `(13.1, 48.0)`; `SC_BST_FB` at `(60.3, 54.6)`; 22 others | Advisory cosmetic/acid-trap note only; acceptable for JLCPCB modern fab, can be mitered to `45°` if rerouting for Mode B. |
| Cuprio `rev 37` DRC | `VBUS_RAW` narrowed below preferred `0.5 mm` | `VBUS_RAW`: `0.3 mm` width for `3.154 mm` length (at `J1` USB-C breakout) | Acceptable (`0.3 mm` 1 oz outer copper carries `~1.8–2.1 A` with modest rise over `3.15 mm` stub), confirm during Mode B reroute. |
| Cuprio `rev 37` ERC | `7` EasyEDA vs. assistant pin-name aliases | `U1` Pad 41 (`GND`/`EP_GND`), `J1` Pads 1–4 (`EH`/`SHIELD1..4`), `U2` Pad 9 (`EP`/`EP_GND`), `U7` Pads 2–3, `U8` Pads 2–3, `U5` Pads 2 & 7, `U6` Pad 1 | Verified benign string-alias notes; pin numbers and nets match datasheets. |
| Cuprio `rev 37` PCBWay DFM | Via annular ring `0.125 mm` vs PCBWay `0.15 mm` | Standard signal vias (`0.55 mm` pad / `0.30 mm` drill) | **JLCPCB passes with `0` findings** (JLCPCB min annular ring is `0.125 mm` / `0.10 mm`). Only relevant if switching fab to PCBWay. |
| Cuprio `rev 37` Electrical | `USB_DP_CONN / USB_DM_CONN` `Z_diff = 118 Ω` | Short `15.0 mm` stub between `J1` → `D1` → `R5/R6` | Benign for USB Full-Speed (`12 Mbps`, rise time `>4 ns`); main `33.9 mm` `USB_DP_MCU / USB_DM_MCU` pair is **`93 Ω`**, `1.34 mm` skew. |

---

## 3. Previously Open Issues — NOW FIXED & VERIFIED

| Issue | Resolution | Verification |
| :--- | :--- | :--- |
| `J1` `NP1`/`NP2` KiCad schematic-to-footprint parity warnings | Removed non-electrical `NP1`/`NP2` pins & orphaned `no_connect` markers from `kicad/cuprio.kicad_sym` & `kicad/Cuprio.kicad_sch`; preserved both physical `Ø0.6 mm` NPTH holes `(at ±2.9 -1.206)` | `kicad-cli 10.0.8`: `Parity = 0` |
| `SC1`/`SC2` KiCad DNP vs. BOM exclusion mismatch | Synced `SC1`/`SC2` in `kicad/Cuprio.kicad_sch` to `(in_bom no) (on_board yes) (dnp yes)` | `kicad-cli 10.0.8`: `Parity = 0` |
| Ignored KiCad courtyard DRC checks | Enabled all 5 courtyard rules in `kicad/Cuprio.kicad_pro` (zero suppression) | `kicad-cli 10.0.8`: `DRC = 0` |
| `lib_footprint_mismatch` warnings on `Q1/Q2/Q3/L1/L2/L3/D2` | Synced `kicad/cuprio.pretty/*.kicad_mod` strokes with `Cuprio.kicad_pcb` | `kicad-cli 10.0.8`: `DRC = 0` |
| `U7` documentation typo (`MCP73831` vs `XC6206P332MR-G`) | Reconciled everywhere to Cuprio `rev 25/37` reality: `XC6206P332MR-G` (`C5446`) | Verified across all 115 parts |
| MOSFET `SW4` `2×` power-loss arithmetic error | Corrected $P = I^2 R$ math & upgraded Mode B proposal to 4× paralleled `AO3401A` | Documented in `DESIGN_DECISIONS.md` & `ENGINEERING_REVIEW_KEREM.md` |
| Cluttered top silkscreen & misaligned `REV 3.0` | Hidden 87 nonessential discrete top refs (preserved in CAD/BOM/assembly); centered `DeskFlow` + `REV 3.0`; added zones, corner frame, bottom branding & `SC1/SC2` `+`/`-` | Cuprio `rev 37`: `Silkscreen-checks: clear`, `0` conflicts |
