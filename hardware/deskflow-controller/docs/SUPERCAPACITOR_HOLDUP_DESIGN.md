# DeskFlow Rev 2.0 — 5V Supercapacitor Hold-Up & Power Mux Architecture

- **Affected Schematic:** [05_POWER_5V.kicad_sch](../05_POWER_5V.kicad_sch), [06_LED_POWER_DATA.kicad_sch](../06_LED_POWER_DATA.kicad_sch), [08_DEBUG_EXPANSION.kicad_sch](../08_DEBUG_EXPANSION.kicad_sch)
- **Affected Board:** [deskflow-controller-main.kicad_pcb](../deskflow-controller-main.kicad_pcb) (`108.0 × 86.0 mm`)

---

## 1. Honest Engineering Scope: Why 5 V Hold-Up Matters (3.3 V vs 5 V Distinction)

Before adding capacitance, we audited which DeskFlow subsystems actually run on `+3V3` versus `+5V`:
- **`+3V3` (`U3 TPS63020DSJR`, buffered directly by `VSYS` / `BQ24072`):** Powers `ESP32-S3-WROOM-1` (`U1`), `ST7789` TFT (`J_TFT`), MicroSD (`J_SD_SPI`), and `deskflow-touch-panel` (`J_TOUCH`). A single-cell Li-Ion (`3.0–4.2 V`) already holds `VSYS` & `+3V3` alive seamlessly when USB-C is unplugged or sags.
- **`+5V` (`U4 TPS61088RHLR` -> `U11` -> `U8`/`U9`):** Powers **24× WS2812B LEDs** (`+5V_LED` via `U8`), **`MAX98357A` I2S Class-D audio** (`+5V_AUX` via `U9`), **passive buzzer** (`J_BUZZER`), and **`J_EXP` Pin 3** (`+5V_AUX`). Without a hold-up buffer, sudden `TPS61088` shutoff, `VSYS` deep sag, or `MAX98357A` + `24× WS2812B` dynamic peaks collapse `+5V`, causing brownout audio distortion, LED glitching, and abrupt shutdown before graceful power-down signaling completes.

---

## 2. Circuit Architecture & Loop-Compensation Isolation

Connecting a multi-farad supercapacitor directly across the `TPS61088` boost output would severely degrade phase margin, overload startup soft-start, and trigger boost short-circuit foldback. Therefore, the revised architecture inserts three strict stages:

```text
U4 TPS61088 (5.074V) ──► +5V_BOOST (C30-C33 low-ESR ceramics only; loop stability preserved)
                              │
              ┌───────────────┴───────────────┐
              ▼                               ▼
     U11 TPS2116DRLR VIN1            U10 TPS2553DBVR IN
     (PR1: R55=39k, R56=10k,         (EN = PWR_3V3_PG, R54=150k -> 160mA nom CC charge,
      R62=470k, R57=10k pullup)       true reverse-current blocking)
              │                               │
              │                               ▼
              │                            V_SCAP (5.059V max)
              │                      ┌────────┴────────┐
              │                      ▼                 ▼
              │                 SC1 (3.3F/3V)    R60 (22k) // DZ1 (BZT52C2V7WS)
              │                      │                 │
              │                 V_SC_MID ◄──── TP_SC_MID
              │                      │                 │
              │                 SC2 (3.3F/3V)    R61 (22k) // DZ2 (BZT52C2V7WS)
              │                      ▼                 ▼
              │                     GND               GND
              │                               │
              └──────────► U11 VIN2 ◄─────────┘
                              │
                              ▼
                            +5V (C53 22µF) ──► U8 (+5V_LED 1.09A) & U9 (+5V_AUX 0.51A + C51 220µF)
```

1. **Isolated Boost Output (`+5V_BOOST`):** Sees **only** `C30–C33` (`3× 22 µF + 100 nF`), plus high-impedance mux sense (`R55`) and `U10` input (`C47 100 nF`). `TPS61088` compensation (`R34 = 15 kΩ`, `C34 = 6.8 nF`, `C35 = 68 pF`) remains unmodified and fast.
2. **Current-Limited Reverse-Blocking Charger (`U10 TPS2553DBVR`):**
   - `R54 = 150 kΩ` (`ILIM`) limits charging current into the discharged supercapacitor bank to **`~160 mA` nominal**, well within `BQ24072` `VSYS` USB-C headroom (`~18 s/V` controlled linear precharge; full `0 -> 5.059 V` charge in `~52 s`, or fast top-up during normal use).
   - `EN` is gated by `PWR_3V3_PG` (`R58 = 100 kΩ` pull-down) so supercaps never draw current before `3.3 V` finishes sequencing; `FAULT#` pulls up via `R59 (10 kΩ)`.
   - Provides **true reverse blocking** from `V_SCAP` back to `+5V_BOOST` when `U4` shuts down.
3. **2S Balanced Low-ESR Supercapacitor Bank (`SC1, SC2`):**
   - **Selected Cell:** `2 × VINATech VEC3R0335QG` (`3.3 F, 3.0 VDC, -10%/+30%`, `LCSC C132757`, `70 mΩ` AC / **`105 mΩ` DC ESR**, `Ø8.0 × 20.0 mm`, `3.5 mm` pitch).
   - **Series Bank Specs:** **`1.65 F` nominal** (`1.41 F` worst-case `-15%`), **`6.0 V` rating**, **`210 mΩ` total DC ESR**.
   - **Balancing & Overvoltage Clamp:** Matched `22 kΩ 1%` resistor ladder (`R60, R61`, `115 µA` balance bleed -> `~1.16 mW` total static loss) forces steady-state midpoint symmetry at `~2.53 V/cell`, backed by `BZT52C2V7WS` (`DZ1, DZ2`, `2.7 V` Zeners, `SOD-323`) clamping cell mismatch strictly **`<= 2.75 V/cell`** (`< 3.0 V` rated max). Accessible via `TP_SCAP` and `TP_SC_MID`.
   - **Mechanical Layout:** Laid horizontally (`CP_Radial_D8.0mm_P3.50mm_Horizontal`) along the bottom front edge of the `108.0 × 86.0 mm` Main PCB -> **`8.50 mm` max Z height**, lower than the `11.00 mm` modular `2.54 mm` pin headers.
4. **Seamless Priority Power Mux (`U11 TPS2116DRLR`, `LCSC C3235557`, `SOT-583`):**
   - **Specs:** `2.5 A` switch, `37 mΩ` typ / `55 mΩ` max `Ron`, fast priority switchover (`~2.3 mV/µs`), ideal-diode zero-reverse-current protection.
   - **Hysteresis Priority Divider (`VREF = 1.00 V` on `PR1`, `MODE` = LOW via internal `VREF` comparison):**
     - `R55 = 39.0 kΩ`, `R56 = 10.0 kΩ`, `R62 = 470.0 kΩ` (`ST` feedback), `R57 = 10 kΩ` pull-up (`ST` open-drain).
     - Verified switching thresholds (`+5V_BOOST` = `VIN1` vs `V_SCAP` = `VIN2`):
       - **Fallover (`VIN1 -> VIN2`):** **`V_fall = 4.607 V`** (immediately switches `+5V` onto `V_SCAP` before downstream devices brown out).
       - **Recovery (`VIN2 -> VIN1`):** **`V_rise = 4.983 V`** (**`376 mV` hysteresis** eliminates switchover chatter under load!).
5. **Audio Rail Transient Buffer (`C51`):** Added `220 µF 16V` electrolytic (`LCSC C2887273`) locally on `+5V_AUX` beside `J_I2S` (`MAX98357A`) to supply Class-D bass/speech crest transients without triggering `U9` `0.51 A` current-limit foldback.

---

## 3. Hold-Up Candidate Tradeoff & Calculated Performance

Model: Initial voltage `V0 = 5.059 V` (after `U10` drop at full charge equilibrium), series resistance `R_total = R_ESR + R_mux(max) = 210 mΩ + 55 mΩ = 265 mΩ` (`I * R_total` instant ohmic drop upon switchover plus linear `I * t / C` decay).

| Candidate Topology | `C_eff` | Total DC `ESR` | `dV_esr` @ `1.2 A` | Hold-Up to `4.50 V` (`0.50 A`) | Hold-Up to `4.50 V` (`1.20 A`) | Engineering Verdict |
|---|---|---|---|---|---|---|
| Coin Supercap (`0.47 F / 5.5 V`) | `0.47 F` | `25 Ω` typ | `30.1 V` (**instant collapse**) | **`0 ms`** | **`0 ms`** | Unusable: ESR exceeds load budget by ~100× |
| Eaton `PHV-5R4V474` (`0.47 F / 5.4 V`) | `0.47 F` | `300 mΩ` | `0.426 V` | `359 ms` | `52 ms` | Marginal under `1.2 A` burst |
| Eaton `PHV-5R4V155` (`1.5 F / 5.4 V`) | `1.50 F` | `160 mΩ` | `0.258 V` | `1,355 ms` | `376 ms` | Good, higher single-module cost/tall form factor |
| **Selected: 2× `VEC3R0335QG` (2S)** | **`1.65 F` nom** (`1.41 F` min) | **`210 mΩ`** | **`0.318 V`** (incl. mux) | **`1,407 ms` nom** (`1,203 ms` WC) | **`331 ms` nom** (`283 ms` WC) | **Optimal: high hold-up, `8.5 mm` horizontal profile, `6.0 V` margin, `LCSC C132757`** |

**Selected 2S Bank (`2 × VINATech VEC3R0335QG`) Extended Operating Matrix:**
- `@ 0.50 A` (Wi-Fi/TFT standby + ~15% LEDs + aux): **`1,407 ms` nom** (`1,203 ms` worst-case) to `4.50 V`.
- `@ 0.85 A` (normal DeskFlow RGB + moderate audio): **`648 ms` nom** (`554 ms` worst-case) to `4.50 V`.
- `@ 1.20 A` (heavy WS2812B + audio burst): **`331 ms` nom** (`283 ms` worst-case) to `4.50 V`; **`1,019 ms` nom** (`871 ms` worst-case) down to `4.00 V` minimum `WS2812B` operating threshold (`U7` `SN74AHCT1G125` + `MAX98357A` continue cleanly down to `2.5–4.5 V`).
