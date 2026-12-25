# DeskFlow Rev 3.0 — Engineering Design Decisions & Corrections Log

This document records **why** every major design choice was made, which alternatives were rejected, and which earlier errors were discovered and corrected.

---

## 1. Architecture & Component Decisions

### 1.1 4-Layer Single-Sided Top SMT vs. 2-Layer / Double-Sided
- **Decision:** 4-layer (`Top`, `In1 GND`, `In2 3V3_MCU`, `Bottom`), single-sided Top SMT (`113` Top SMT + `2` DNP THT, zero bottom SMD).
- **Why:** Eliminates second-side stencil/assembly setup fees, provides an unbroken `GND` reference plane directly under `USB_DP_MCU / USB_DM_MCU` (`Z_diff = 93 Ω`, `1.34 mm` skew) and switching converters (`IP5306`, `TLV62569`, `TPS61023`), and keeps 4-layer JLCPCB Economic bare PCB cost at only `\$7.00` for 5 pcs (`94 × 70 mm < 100 × 100 mm`).

### 1.2 Standard `IP5306` (`C181692`) vs. `IP5306-I2C`
- **Decision:** Standard non-I2C `IP5306` (`C181692`).
- **Why:** Source audit of `firmware-esp32/deskflow_s3/deskflow_s3.ino` proved zero `Wire.begin()` or `IP5306` I2C register code exists (`I2C_SDA=8`, `I2C_SCL=9` are reserved expansion macros only). Standard `IP5306` preserves `SW3` (`KEY`) wake/standby behavior and works out of the box with existing firmware.

### 1.3 Preferred Extended Waivers & Out-of-Stock Replacements
- **Earlier Assumption (Corrected):** Early planning speculated `C165948`/`C2827654`/`C7484` might carry Preferred Extended fee waivers. Live JLCPCB SMT API (`selectSmtComponentList`) audit proved **0 of 16** initial Extended SKUs were Preferred.
- **Verified Live Adoption:** Replaced TVS/ESD SKUs with verified live **Preferred Extended (`\$0` fee)** parts: **`SRV05-4` (`C7420376`)** for `D1` and **`SMAJ5.0A` (`C2925443`)** for `D3` (saving `\$6.00`).
- **Out-of-Stock Replacements:** Replaced zero/low-stock Rev 2.1 parts (`C72043` green LED, `C10682` `BZT52C2V7`) with Basic **`KT-0805G` (`C2297`)** and **`TL431A-MS` (`C19272793`)** precision `2.75 V` shunt reference.

### 1.4 Green vs. Matte Black Solder Mask
- **Decision:** Retain **Green** solder mask on Cuprio `rev 37` and in `kicad/`.
- **Why:** JLCPCB restricts **4-layer Economic PCBA (`\$8.00` setup)** to **Green** solder mask. Selecting Black/Matte Black on a 4-layer board forces **Standard PCBA (`\$25.50` setup = `+\$17.50` extra)** and requires wider `>= 0.13 mm` solder mask dams (vs `0.10 mm` for Green) around `0.5 mm` pitch `USB-C` and `SOT-563`/`SOT-583` pins. Matte Black should only be selected if a live JLCPCB checkout quote confirms `\$0` Standard PCBA surcharge.

---

## 2. Critical Errors Caught & Corrected During Development

### 2.1 MOSFET Power Dissipation Arithmetic Error (Mode B `SW4` Proposal — CORRECTED)
- **Error:** An earlier draft of the `SW4` switch proposal claimed two series `AO3401A` FETs (`2 × 60 mΩ = 120 mΩ`) at `3.0 A` would dissipate "`~0.54 W` total (`~0.27 W` per FET)".
- **Correction:** True dissipation was off by `2×`: $(3.0\text{ A})^2 \times 0.120\text{ }\Omega = \mathbf{1.08\text{ W total}}$ (`0.54 W/FET` at `25°C`), escalating to **`0.945 W/FET` (`1.89 W` total, `ΔT_J ≈ 113°C`)** at `3.0 V` low battery + `100°C` hot (`R_DS(on),hot ≈ 105 mΩ`) — thermally unsafe for SOT-23!
- **Design Fix (in Pending Mode B Proposal):** Paralleled `Q1A//Q1B` + `Q4A//Q4B` (4× Basic `AO3401A` `C15127`, `+\$0.32` parts, `\$0` Extended fee), cutting per-FET dissipation by `4×` to **`0.153 W/FET`** (`3 A, 25°C`) and **`0.236 W/FET`** (`3 A, 3.0 V` hot, `ΔT_J ≈ 28°C`), with `4.1 A` abs. peak at `0.441 W/FET` (`ΔT_J ≈ 53°C`). Still requires Kerem's SOA/current-sharing sign-off.

### 2.2 `U7` Component Documentation Inconsistency (RESOLVED)
- **Error:** One intermediate proposal document mistakenly referred to `U7` as `MCP73831` (a `4.2 V` Li-Ion charger — incompatible with `3.0 V` supercapacitors).
- **Resolution:** Verified directly against Cuprio `revision 25/29/37`: **`U7` is `XC6206P332MR-G` (`C5446`, Basic `3.30 V 200 mA` LDO, `SOT-23-3L`)**, feeding `D2` (`1N4148WS`) + `R13/R14/R15` (`3 × 22 Ω`) into `SC1/SC2` clamped at `2.75 V` by `U8` (`TL431A-MS`). Removed all erroneous `MCP73831` references everywhere.

### 2.3 Mode B Gate Cross-Leakage Sneak Path (PREVENTED PROACTIVELY)
- **Trap:** Tying `Q5.G` (`5V_PRE_MASTER` load switch) and `Q6.G` (`VBUS_5V` USB cutoff) directly to `SW5` Pole A would let `Q5.G` pull down to `GND` through `R43` (`Q6` pull-up) whenever USB is unplugged (`VBUS_5V = 0 V`) while `SW5 = OFF` and battery is ON!
- **Fix (in Pending Mode B Proposal):** Added steering diodes `D5`, `D6` (2× Basic `1N4148WS` `C2128`, already in BOM) isolating `Q5.G` and `Q6.G` when `SW5 = OFF`, while still achieving `|V_GS| ≈ 4.4 V` when `SW5 = ON`.

### 2.4 KiCad 10 Schematic-to-Footprint Parity & Ignored Courtyard Rules (FIXED AT ROOT CAUSE)
- **Baseline Issues Found in Raw Cuprio KiCad Export (`rev 35`):**
  1. `J1` (`TYPE-C-31-M-12`) had electrical pins `NP1`/`NP2` in schematic while the PCB footprint properly had unnumbered `np_thru_hole` locating bosses → 2× `net_conflict` parity warnings.
  2. `SC1`/`SC2` had `(in_bom yes)` in schematic vs. `exclude_from_bom` on PCB → 2× `footprint_symbol_mismatch` parity warnings.
  3. All 5 courtyard DRC checks were set to `"ignore"` in `Cuprio.kicad_pro`.
- **Root-Cause Fix Applied in `hardware/deskflow-rev3/kicad/` (Zero Suppression):**
  1. Removed non-electrical `NP1`/`NP2` pins & orphaned `no_connect` markers from `cuprio.kicad_sym` & `Cuprio.kicad_sch` while preserving both physical `Ø0.6 mm` NPTH holes `(at ±2.9 -1.206)` in `.kicad_pcb` & `.kicad_mod`.
  2. Updated `SC1`/`SC2` schematic symbols to `(in_bom no) (on_board yes) (dnp yes)`.
  3. Enabled all 5 courtyard checks (`courtyards_overlap: error`, `malformed_courtyard: error`, `missing_courtyard: warning`, `npth_inside_courtyard: warning`, `pth_inside_courtyard: warning`) and synced `cuprio.pretty/*.kicad_mod` strokes.
  4. Re-verified via `kicad-cli 10.0.8`: **`ERC = 0`, `DRC = 0`, `Unconnected = 0`, `Parity = 0`**.
