# DeskFlow Controller Rev 2.1 — Exploratory PCB Mechanical Conflict & Placement Review Report

**Board Revision:** `rev2.1-module-first` (Exploratory Unrouted Preview — **NOT Manufacturing-Ready**)  
**Generated PCB File:** [`hardware/deskflow-controller/deskflow-controller.kicad_pcb`](../deskflow-controller.kicad_pcb)  
**Preview Renders Directory:** [`hardware/deskflow-controller/docs/renders_rev21_preview/`](renders_rev21_preview/)

---

## 1. Synchronization & Unrouted Integrity Check

| Check | Result | Verification Method |
|---|---|---|
| **Schematic-to-PCB Component Sync** | **`113` / `113`** schematic components + `4` proposed M3 holes (`117` total footprints) | Parsed directly from `00..07 .kicad_sch` |
| **Net Assignments** | **`67`** named nets (`36` power/signal nets + `31` anonymous 2+-pin nets) | Verified 1-to-1 pad net mapping |
| **Copper Traces / Vias / Pours** | **`0` segments, `0` vias** (`UNROUTED` per instructions) | Inspected `.kicad_pcb` output |
| **Pairwise Courtyard Overlaps (`F.CrtYd`)** | **`0` overlaps** across all `117` placed footprints | Automated AABB collision checker |
| **ESP32-S3 RF Antenna Keepout Violations** | **`0` violations** (`>= 15 mm` lateral/internal keepout `X=73.5..124.0, Y=-5.5..3.5`) | Automated keepout checker |

---

## 2. Board Dimensions & Option A vs Option B Comparison

- **Selected Preview Dimensions (Option B — Practical):** **`125.0 × 92.0 mm`** (`115.0 cm²`, `R3.0 mm` rounded corners, 4-layer exploratory stackup `F.Cu / In1.Cu / In2.Cu / B.Cu`).
  - *Cost Note:* Because `125 × 92 mm` exceeds JLCPCB's `100 × 100 mm` \$2 promotional bracket, 2-layer vs 4-layer pricing increases accordingly; however, `8` external plug-in modules alone consume `34.1 cm²` (`54.0 cm²` combined component courtyards + `~12.5 cm²` RF/touch keepouts).
- **Evaluated Compact Alternative (Option A — Compact `100.0 × 80.0 mm` = `80.0 cm²`):**
  - Excluding `~4.5 cm²` ESP32 RF keepout and `~8.0 cm²` TTP223 keepouts leaves only `~67.5 cm²` usable copper area (`80.0%` over-packed fill).
  - Causes direct edge collisions between `MOD_SD` (`42 × 24 mm` worst-case Catalex carrier) and `MOD_BUCK2`, squeezes `RXEF250` (`Ø 20.8 mm`) toward `ESP32` RF keepout, and leaves `< 1 mm` hand-soldering/module-replacement clearance.
  - **Preference:** **Option B (`125.0 × 92.0 mm`)** is strongly preferable unless provisional modules (`MOD_SD`, `MOD_BUCK2`) shrink significantly after physical purchase/measurement.
- **Proposed M3 Mounting Holes (`MountingHole_3.2mm_M3` — `PROPOSED`, no enclosure finalized):**
  - `H1`: `(4.5, 4.5) mm` | `H2`: `(120.5, 25.5) mm` *(offset downward cleanly outside Top-Right ESP32 RF keepout!)* | `H3`: `(4.5, 87.5) mm` | `H4`: `(120.5, 87.5) mm`.

---

## 3. Identified Mechanical, Footprint & Access Conflicts

1. **[CRITICAL — FOOTPRINT MISMATCH] `PTC_BAT` (`RXEF250`) Lead Pitch & Tall Disc Height (`~22.5 mm`):**
   - Schematic [`03_BATT_IP5306_PMIC.kicad_sch`](../03_BATT_IP5306_PMIC.kicad_sch) currently assigns `Capacitor_THT:C_Disc_D7.5mm_W4.4mm_P5.00mm` (`5.0 mm` lead pitch).
   - Independent datasheet check shows real Littelfuse/TE **`RXEF250`** is **`20.80 mm` wide × `3.00 mm` thick × `~21–26 mm` tall with `10.15 mm` (`~10.2 mm`) lead spacing**.
   - Exploratory PCB reserves the full `20.8 mm` disc envelope (`0` overlap with neighbors), but the **schematic footprint MUST be updated to `P10.15mm` before PCB routing**.
2. **[HIGH — UNVERIFIED PROVISIONAL FOOTPRINTS (`8` Modules)]:**
   - `MOD_IP5306` (`~25 × 18 mm`), `MOD_BUCK1/2` (`~22.5 × 17.5 mm`), `MOD_AUDIO` (`~19.5 × 18.5 mm`), `MOD_SD` (`~42 × 24 mm` worst-case Catalex vs `~20 × 18 mm` bare `3.3 V`), and `MOD_TTP_PREV/PLAY/NEXT` (`~15 × 11 mm`) use **unverified dashed `PROVISIONAL` envelopes** until physical hardware is caliper-measured.
3. **[MODERATE — VERTICAL HEIGHT PROFILE (`21.0–22.5 mm` Envelope)]:**
   - **`SC1`, `SC2`** (`Eaton TV0820-3R0335-R`): **`21.0 mm`** max standing vertical height (`8.5 mm` dia). Combined with `PTC_BAT` (`~22.5 mm`), enclosure minimum internal cavity height above top PCB copper is **`>= 25 mm`** unless bent/laid horizontally in a future revision.
4. **[MODERATE — BOTTOM EDGE `MOD_TTP` vs `ESP32` / `H2` SYMMETRY]:**
   - **`H2` Asymmetry (`Y = 25.5` vs `H1 Y = 4.5`):** Moving `H2` downward avoids placing an M3 screw inside the Top-Right `ESP32-S3` `15 mm` RF keepout, requiring asymmetric top-right standoff positioning in the eventual enclosure.
   - **`MOD_TTP_PREV/PLAY/NEXT`:** Aligned cleanly on a uniform `22.0 mm` center pitch (`X = 21, 43, 65 mm; Y = 88 mm`) with 4-layer copper keepouts (`TTP_*_CU_KEEPOUT`); final front bezel plastic thickness (`<= 3 mm`) must be tested against `TTP223` sensitivity.
5. **[LOW — `C_AUD1` & `J_BUZZER` Cable Access]:**
   - `C_AUD1` (`Ø 6.3 mm × H 7.7 mm`), `C_LED1`, `J_BUZZER`, and `J_LED` sit compactly in `X = 87..104, Y = 71..82`. All have `>= 1.5 mm` courtyard margin, though vertical `DuPont` housings (`J_BUZZER`, `J_LED`, `J_EXP`, `J_UART`) will require neat upward cable dress clear of `SC1/SC2`.

---

## 4. Recommendations Before Routing Stage

1. **Measure purchased modules with calipers** (`MOD_IP5306`, `MOD_BUCK1`, `MOD_AUDIO`, `MOD_SD`, `MOD_TTP`) — if a compact bare `3.3 V` MicroSD module (`~20 × 18 mm`) is chosen and `MOD_BUCK2` is omitted cleanly from the PCB rather than kept as a populated DNP slot, board size can plausibly shrink closer to **`100 × 85 mm`** or even **`100 × 80 mm`**.
2. **Fix `PTC_BAT` schematic footprint** from `P5.00mm` to `P10.15mm` (`RXEF250` real lead pitch), and consider changing `J_BATT` (`JST-PH 2A`) -> `JST-XH` (`3A`) if battery surge requirements exceed `2.0 A`.
3. **Evaluate horizontal laying of `SC1/SC2`** (`CP_Radial_D8.0mm_P3.50mm_Horizontal`) if a sleeker `< 15 mm`-tall enclosure profile is desired (`8.5 mm` tall lying flat vs `21.0 mm` upright).
4. **Add 4× corner silkscreen ruler fiducials + slight nudge** (`+1 mm`) on `J_LED` / `C_AUD1` during trace planning.

---

## 5. Final Placement Verdict

### **`PLACEMENT NEEDS REVISION`**
> **Scope Note:** Architectural partitioning, edge access (`USB-C`, `J_BATT`, `ESP32` overhang, `MicroSD`, `ST7789`, `3× TTP223`), `1S2P` parallel supercap layout, `TPS61023` tight loop clustering, and **`0` courtyard/antenna violations** confirm the **architecture DOES fit cleanly on one `125 × 92 mm` PCB**. However, exploratory placement strictly earns **`PLACEMENT NEEDS REVISION`** until (a) the `PTC_BAT` `RXEF250` `P5.00mm -> P10.15mm` footprint mismatch is corrected in schematic & PCB, and (b) `[PROVISIONAL]` breakout dimensions are replaced with caliper-verified footprints prior to routing.
