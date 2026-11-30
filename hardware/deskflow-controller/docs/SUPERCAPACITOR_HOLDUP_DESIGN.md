# DeskFlow Controller Rev 2.1 — 1S2P Supercapacitor Hold-Up Design

**Topology:** **1S2P Parallel Bank** — Two `3.3 F / 3.0 V` Eaton `TV0820-3R0335-R` supercapacitors connected strictly in **parallel** (`SC1 // SC2`)  
**Nominal Bank Specs:** `C_nom = 6.6 F`, `C_tol(-10%) = 5.94 F`, conservative End-of-Life (`0.8× C_nom`) = `5.28 F` | `ESR_nom ~ 42.5 mΩ`, EOL (`2×`) = `85.0 mΩ`  
**Mandatory Rule:** **ZERO** series cell-balancing resistors or series balancing Zeners (both cells share the exact same `V_SCAP` node).

---

## 1. Stage-by-Stage Hold-Up Circuit (`04_SUPERCAP_BACKUP.kicad_sch`)

1. **Current- & Voltage-Limited Charger:**
   - `U_SC_LDO` (`XC6206P332MR`, `C5446` Basic, `3.30 V ± 2%` = `3.234–3.366 V`) powered from `+5V_IP5306` (`C_SCL1`/`C_SCL2` `1 µF`).
   - `D_SC_CHG` (`1N4148WS`, `C2128` Basic): prevents `V_SCAP` from back-feeding into `U_SC_LDO` (`I_rev <= 0.1 µA` typ @ `25°C`, higher at elevated temp).
   - `R_SC_CHG1 + R_SC_CHG2 + R_SC_CHG3` (`3 × 22 Ω 1% 0603` = `66.0 Ω` series, `C23345` Basic).
   - `R_SC_BLEED1 // R_SC_BLEED2` (`2 × 10 kΩ 1%` = `5.0 kΩ`, `C25804` Basic): draws `~540 µA` continuous bleed so `D_SC_CHG` carries forward bias `Vf ~ 0.48–0.57 V` (`25–70°C`), pinning steady-state bank voltage to **`~2.69 V` (`25°C`) / `<= 2.88 V` (`70°C` +2% LDO)**. Note: If enclosure ambient exceeds **`65°C`**, Eaton `TV0820-3R0335-R` requires derating to **`2.5 V`** max; keep internal enclosure thermal rise controlled (`< 65°C`)!
   - `DZ_OVP` (`BZT52C2V7`, `C10682` Basic): secondary OVP clamp (tolerance note: `BZT52C2V7` Zener knee `2.5–2.9 V` at `5 mA` conducts `µA` near `2.75–2.85 V`, providing mild soft-clamping margin without blowing `66 Ω` resistors).

2. **Calculated Charge Characteristics [CALCULATED]:**
   - **0 V Shorted-Bank Inrush Peak:** `(3.366 V - 0.62 V) / 65.34 Ω = 42.03 mA` (`39.09 mA` nominal @ `25°C`).
   - **Peak Resistor Dissipation:** `I² × 22 Ω = 38.47 mW` worst case per `0603` resistor (`38.5%` of `100 mW @ 70°C` rating — well within continuous thermal margin).
   - **Charge Time Constant (`τ = R × C`):** `τ_nom = 66 Ω × 6.6 F = 435.6 s` (`7.26 min`). Time to `~95%` (`3τ`): **`21.8 min`** nominal (`19.4–28.6 min` over tolerances).

3. **Step-Up Boost Stage (`U_SC_BST`):**
   - `TPS61023DRLR` (`C919459` Extended, `SOT-563`) + `L_SCAP` (`SWPA4030S1R0NT` `1.0 µH / 4.15 A / 5.7 A I_sat`, `C42193` Extended) + `2× 22 µF 25 V` (`C45783` Basic).
   - Feedback (`V_REF = 0.595 V ± 2%`): `R_BST_TOP = 470 kΩ 1%` (`C2907171`), `R_BST_BOT = 100 kΩ 1%` (`C25803`) -> **`+3V3_SCAP = 3.391 V` nom** (`3.269–3.517 V`).
   - Boost remains enabled (`EN = V_SCAP >= 1.8 V` startup; once running, operates down to `~0.7–1.2 V` depending on load current). Idle `I_Q ~ 20 µA` (`+ ~6 µA` feedback divider = `< 30 µA`, easily covered by charger).
   - **Inductor Ripple (`1.8 V -> 3.39 V @ 1 MHz, 1.0 µH`):** `ΔI_L = 0.84 A_pp` (peak switch current stays well inside `3.7 A` typ valley limit for `<= 600 mA` `3.3 V` loads while `V_SCAP >= 1.3 V`).

4. **Priority Mux & Early-Warning Switchover (`U_MUX`):**
   - `TPS2116DRLR` (`C3235557` Extended): `VIN1 = +3V3_BUCK` (`3.30 V`), `VIN2 = +3V3_SCAP` (`3.39 V`), `MODE = +5V_IP5306`.
   - `PR1` (`33 kΩ / 10 kΩ // 330 kΩ` to `~ST`):
     - **Falling switchover (`+3V3_BUCK -> +3V3_SCAP`):** `4.08 V` typ (`3.73–4.43 V` across `V_REF` `0.92–1.08 V`). Occurs **before** `MOD_BUCK1` drops out, asserting **`~ST = LOW` (`PWR_FAIL_N` on `GPIO38`)**.
     - **Rising recovery:** `4.40 V` typ (`~323 mV` hysteresis).
   - **Switchover Droop (`t_SW ~ 8 µs`):** Over `C_BK1 (220 µF) + C_BK2 (22 µF)` (`>= 186 µF` worst case w/ tolerances & DC bias) at `595 mA` max load: **`ΔV = 25.6 mV`**.

---

## 2. Theoretical Hold-Up Performance (`1S2P`, `TPS61023 -> 3.39 V`) [CALCULATED]

Total stored energy: **`24.06 J`** nominal (`2.70 V, 6.6 F`) | **`17.17 J`** worst-case EOL (`2.55 V, 5.28 F`).

| Scenario | `+3V3_MCU/PERIPH` Load (`3.39 V`) | Nominal (`6.6 F, 2.70 V, 42.5 mΩ`) | Worst-Case EOL (`5.28 F, 2.55 V, 85 mΩ`) | Limiting Factor |
|---|---|---|---|---|
| **A: Full Burst** | `595 mA` (`2.02 W`: Wi-Fi TX + TFT + SD) | **`7.64 s`** (`I_in<=2.1A`) / `8.27 s` (`0.97 V`) | **`4.82 s`** (`V_end=1.23 V`) / `5.37 s` (`0.92 V`) | TPS61023 low-`V_IN` current limit (`1.0–1.25 V`) |
| **B: Ultra-Low Idle** | `65 mA` (`0.22 W`: Wi-Fi/TFT/SD OFF) | **`82.70 s`** (`V_end = 0.70 V`) | **`57.41 s`** (`V_end = 0.70 V`) | TPS61023 UVLO (`~0.7 V`) |
| **C: Planned Shed** | `120 mA` (`0.41 W`: GPIO38 shed + NVS/SD close) | **`45.67 s`** (`V_end = 0.70 V`) | **`31.45 s`** (`V_end = 0.70 V`) | TPS61023 UVLO (`~0.7 V`) |
| **D: Current FW Avg** | `230 mA` (`0.78 W`: unmodified sketch avg) | **`23.53 s`** (`V_end = 0.70 V`) | **`15.94 s`** (`V_end = 0.70 V`) | TPS61023 UVLO (`~0.7 V`) |

> **Warning:** Unmodified `deskflow_s3.ino` still does **not** monitor `PWR_FAIL_PIN` (`GPIO38`). Implementing ISR/polling shed to `< 120 mA` expands worst-case EOL survival from `~4.8 s` burst to `~31.4 s`, providing massive margin for `SD.end()` flush and `Preferences` (`NVS`) state save plus `IP5306` plug/unplug (`1–50 ms`) and light-load (`32 s`) riding.
