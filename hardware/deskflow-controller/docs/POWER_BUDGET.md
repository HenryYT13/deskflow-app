# DeskFlow Custom Controller — Power Rail Architecture & Current Budget (Rev 2.0 Touch)

- **Power Sources:** Single-cell Li-Ion (`3.0–4.2 V` on `J_BATT`) & USB-C `VBUS` (`5.0 V` nominal)
- **Charger & Power Path:** `BQ24072RGTR` (`U2`) + Hardware `LM393DR` (`U5`) USB-C CC Detector
- **Regulators:** `TPS63020DSJR` (`3.300 V` Buck-Boost) & `TPS61088RHLR` (`5.074 V` Boost -> `+5V_BOOST`)
- **5V Hold-Up & Power Mux:** `U10 TPS2553DBVR` (`160 mA` nom CC charger) + `2S` Balanced Supercaps (`2× VINATech VEC3R0335QG` -> `1.65 F @ 6.0 V, 210 mΩ`) + `U11 TPS2116DRLR` (`V_fall = 4.607 V`, `V_rise = 4.983 V`, `376 mV` hysteresis -> `+5V`)
- **Output Current Limiters:** Dual `TPS2553DBVR` (`+5V_LED` @ `1.09 A` nom; `+5V_AUX` @ `0.51 A` nom + `C51 220 µF`)
- **Detailed Hold-Up Analysis:** See [SUPERCAPACITOR_HOLDUP_DESIGN.md](SUPERCAPACITOR_HOLDUP_DESIGN.md)

---

## 1. Power Rail Tree (Before vs After 5V Hold-Up Revision)

```text
J_USB (5V VBUS) ──► D2 TVS (SMAJ5.0A) ──► U2 BQ24072 IN (ILIM = 100mA -> 500mA / 1.41A)
                                              │
J_BATT (3.0–4.2V) ─► Q_REV (AO3401A) ─► F_BAT ──┼─► VBAT (<=494mA Charge / <=4A Discharge)
                                              │
                                              ▼
                                            VSYS (3.0–4.4V Power-Path Bus)
                                              │
            ┌─────────────────────────────────┴────────────────────────────────────────┐
            ▼                                                                          ▼
   U3 TPS63020DSJR (3.300V)                                                   U4 TPS61088RHLR (5.074V)
   [Enabled always on VSYS]                                                   [Enabled by PWR_3V3_PG -> +5V_BOOST]
            │                                                                          │
            ▼                                                          ┌───────────────┴───────────────┐
          +3V3                                                         ▼                               ▼
   - ESP32-S3 (U1)                                            U11 TPS2116DRLR VIN1            U10 TPS2553 (160mA CC)
   - J_TFT & J_SD_SPI                                         (Priority Mux w/ 376mV hyst)     EN = PWR_3V3_PG
   - J_TOUCH (3x TTP223-BA6 <0.1mA)                                    ▲                               │
   - J_I2C, J_UART, VREF/PU                                            │ VIN2                          ▼
                                                                       └────────────── V_SCAP (2x VEC3R0335QG + DZ1/DZ2)
                                                                       │
                                                                      +5V
                                                       ┌───────────────┴───────────────┐
                                                       ▼                               ▼
                                               U8 TPS2553 (+5V_LED)            U9 TPS2553 (+5V_AUX)
                                               EN = GPIO47 (LED_PWR_EN)        EN = PWR_3V3_PG
                                               ILIM = R36 (22.0k -> 1.09A)     ILIM = R38 (47.0k -> 0.51A)
                                               U7 + J_LED (24x WS2812B)        C51 (220uF) + J_I2S, J_BUZZER, J_EXP
```

---

## 2. Subsystem Current Budget Breakdown

### Rail 1: `+3V3` (`TPS63020DSJR`, Rated `>= 2.0 A` continuous across `3.0–4.4 V` `VSYS`)
| Load | Typical (Active Idle) | Peak Burst | Notes |
|---|---|---|---|
| `ESP32-S3-WROOM-1` (Wi-Fi/BLE TX) | `~85 mA` | `~500–700 mA` | `C1 (22 µF) + C2 (10 µF) + C3 (100 nF)` at Pin 2 absorb RF TX spikes |
| `ST7789` TFT + Backlight (`J_TFT`) | `~55 mA` | `~80 mA` | Includes SPI LCD + white LED backlight (`~40–60 mA`) |
| `MicroSD` SPI Card (`J_SD_SPI`) | `~15 mA` | `~80–100 mA` | Flash write peak; decoupled by `C45 (100 nF)` |
| `deskflow-touch-panel` (`3× TTP223-BA6`) | `< 0.01 mA` (`~5 µA` total idle) | `~0.1–0.2 mA` | Fast/slow mode touch scan + `3× 100 kΩ` pull-downs (`33 µA` per pressed key!) |
| Pull-ups, I2C, `U5` bias | `< 5 mA` | `~15 mA` | Includes `10 kΩ / 4.7 kΩ` bus pull-ups & `U5 LM393` |
| **Total `+3V3` Load** | **`~160 mA`** (`~0.53 W`) | **`~895 mA`** (`~2.95 W`) | `< 45%` of `TPS63020` `2 A+` output capability -> cool thermal operation |

### Rail 2: `+5V_LED` (`TPS2553DBVR` `U8`, Hard-Limited at `1.09 A` Nominal, `~4.98 V` at `J_LED`)
| Scenario | LED Load Current | Hardware Switch Status | Notes |
|---|---|---|---|
| LEDs Disabled (`GPIO47 = LOW`) | **`0.0 mA`** | `U8 OFF` | Zero quiescent LED strip draw (`24 × ~1 mA` WS2812B idle saved) |
| DeskFlow Normal RGB UI (8–24 LEDs, firmware cap `<= 50%`) | `~120–550 mA` | Passing (`~95 mΩ` switch) | Normal UI animations |
| 24 LEDs @ ~70–75% White | `~950 mA` | Nominal max operating point | Within `1.00–1.18 A` current-limit accuracy band |
| Startup (`EN` rising) / Shorted Strip | Clamped `~1.09 A` | Current-limiting / `FAULT#` LOW | `C38 (220 µF) + C39 (22 µF)` soft-charge in `~1.11 ms` (`3.0 mJ`) without sagging `+5V` |

### Rail 3: `+5V_AUX` (`TPS2553DBVR` `U9`, Hard-Limited at `0.51 A` Nominal + `220 µF` Audio Buffer `C51`)
| Load | Typical | Peak | Notes |
|---|---|---|---|
| `MAX98357A` I2S Audio Amp (`J_I2S`) | `~15 mA` (idle/LOW `EN`: `~0 mA`) | `~350–450 mA` (audio peaks on 4 Ω / 8 Ω speaker) | High-crest-factor audio transients buffered by `C51 (220 µF)` + `C42 (22 µF)` |
| Passive Buzzer (`J_BUZZER`) | `0 mA` | `~30–60 mA` | Short alert chimes |
| Expansion (`J_EXP` Pin 3) | User-dependent | Strictly `<= 500 mA` total shared w/ audio | Protected by `U9` `0.51 A` (`R38 = 47.0 kΩ`) hardware clamp |
| **Total `+5V_AUX` Limit** | **`~20 mA`** | **`<= 510 mA` Clamped** | Hardware isolation prevents audio/expansion faults from tripping `+5V_LED`; `2S` supercap bank holds `+5V` `1,407 ms @ 0.5 A` / `331 ms @ 1.2 A` to `4.50 V` |

---

## 3. Worst-Case Primary Input (`VSYS` / `VBAT`) Current Check

Assuming a `3.2 V` nearly-discharged battery (`VSYS = 3.20 V`) with `~88%` conversion efficiency on `TPS63020` and `TPS61088`:
- **Active Typical (Wi-Fi Idle + TFT + 350 mA LEDs):**
  - `P_OUT ≈ 0.53 W (+3V3) + 1.75 W (+5V_LED) + 0.10 W (+5V_AUX) ≈ 2.38 W`
  - `I_BAT ≈ 2.38 W / (3.20 V × 0.88) ≈ 0.85 A` -> ~2.5–3 hours active runtime on `2500 mAh` cell.
- **Simultaneous Worst-Case Continuous Load (Wi-Fi Peak `0.85 A` @ `3.3 V` + LED Clamped `1.00 A` @ `5 V` + Aux `0.30 A` @ `5 V`):**
  - `P_OUT_MAX ≈ 2.81 W + 5.00 W + 1.50 W ≈ 9.31 W`
  - `I_BAT_MAX @ 3.2 V ≈ 9.31 W / (3.20 V × 0.86) ≈ 3.38 A`
  - Protected cleanly: `< 4 A` `F_BAT` fuse, `Q_REV` (`5.7 A` rated `AO3401A`), `L2` (`12 A` `I_sat`, `TPS61088` `5.95 A` typ / `4.65 A` min switch limit).
- **USB Charging Envelope:**
  - USB-C `1.5 A / 3.0 A` adapter (`1.41 A` `BQ24072` `ILIM`) powers `VSYS` loads directly and allocates spare current (up to `494 mA`) to charge; DPPM throttles charge current smoothly before supplementing from the cell during simultaneous maximum peaks.
