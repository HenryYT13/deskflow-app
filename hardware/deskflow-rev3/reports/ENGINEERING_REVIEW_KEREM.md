# DeskFlow Rev 3.0 — Consolidated Independent Engineering Review Package (For Kerem)

> **APPROVAL & SAFETY GATE — STRICT HOLD**
> - **Target Hardware:** DeskFlow Rev 3.0 Mainboard PCB (`94.0 × 70.0 × 1.6 mm`, 4-layer `Top / In1 GND / In2 3V3_MCU / Bottom`, single-sided Top SMT, Green HASL, JLCPCB Economic PCBA: `5` bare PCBs / `2` assembled).
> - **Existing Cuprio Connect Board:** `3f88a833-6bbf-4639-8590-7c587f87fdb3` (`3F88A8`), **`revision 37`** (`115` parts: `113` Top SMT + `2` DNP `SC1`/`SC2`, `270/270` routed, `0` Cuprio blockers, `0` JLCPCB DFM findings).
> - **Local KiCad Verification (`kicad-cli 9.0.2` & `10.0.8`):** `ERC = 0 | DRC = 0 | Unconnected = 0 | Schematic Parity = 0` (all 5 courtyard DRC checks enabled, zero rule suppression).
> - **Scope of This Review:** Automated CAD checks cannot certify battery safety, MOSFET SOA, thermal dissipation, regulator loop stability, or power-fail sequencing. **No PCB modifications, no `SW4`/`SW5` Mode B implementation, and no fabrication sign-off or orders will proceed until you return your review decisions below.**
> - **Companion Reports:** [PRE_PRODUCTION_AUDIT_REV37.md](PRE_PRODUCTION_AUDIT_REV37.md) (full 10-domain audit) and [COST_OPTIMIZATION_STUDY_REV37.md](COST_OPTIMIZATION_STUDY_REV37.md) (factory-SMT BOM/cost analysis).

---

## 1. Unresolved Electrical Safety, Thermal & Hardware Findings (`rev 37`)

| Finding ID | Category | Severity | Summary of Unresolved Engineering Concern | Requires |
| :--- | :--- | :---: | :--- | :--- |
| **E1** | Power Safety & Mode B Gate | **Critical** | Overall electrical safety sign-off for `rev 37` power/brownout design AND Go/No-Go/redlines for the proposed **`SW4` (BAT) + `SW5` (MASTER Mode B)** circuit (not yet implemented on `rev 37`). | Kerem Sign-Off |
| **E2** | Supercap Charger (`U7`, `D2`, `R13–R17`, `U8`) | **High** | Live schematic wires `R13`, `R14`, `R15` (`3 × 22 Ω`) in **series (`66 Ω`)**, not parallel. Combined with `D2` (`1N4148WS`, `V_F ≈ 0.58–0.70 V`) and `R16‖R17‖(R18+R19) = 3.44 kΩ` (`~0.8 mA` bleed), steady-state `V_SCAP` plateaus at **`~2.55–2.65 V`** (`~2.49 V` cold) instead of `2.75 V`, with `τ = 436 s` (`~15–20 min` charge time). | Kerem Decision |
| **E3** | OVP Clamp Stability (`U8` `TL431A-MS`) | **Medium** | `U8` cathode sits directly on `V_SCAP`. Once DNP `SC1`/`SC2` (`6.6 F`) are fitted, capacitance is far above the `TL431` unstable zone; **during bare-board bring-up before `SC1`/`SC2` are populated**, `V_SCAP` has only `C21 = 10 µF` low-ESR ceramic directly across `U8`, which sits near the classic `TL431` oscillation boundary. | Kerem Decision |
| **E4** | Power Mux `MODE` Pin (`U5` `TPS2116DRLR`) | **Medium** | `U5` Pin 5 (`MODE`) is tied directly to `5V_SYS` with no series resistor. `TPS2116` abs. max on `MODE` is **`6.0 V`** (`5.5 V` operating). Any USB hot-plug / `IP5306` inductive transient `> 6.0 V` stresses `U5.MODE` directly. | Kerem Decision |
| **E5** | `IP5306` Light-Load Auto-Shutoff (`U2`) | **Low** *(Advisory)* | Standard `IP5306` shuts down `5V_SYS` boost after `~32 s` if load drops `< ~45 mA`. Active ESP32-S3 + TFT draws `> 120–250 mA`, so normal operation stays awake, but deep-sleep modes expecting `5V_SYS` will lose `5V_SYS`. | Kerem + Firmware Confirm |
| **T1** | Battery Connector Rating (`J9` vs. `F1` / `IP5306`) | **High** | **`J9` (`WAFER-PH2.0-2PWB`, `C3029440`) is rated `2.0 A` continuous**, while `F1` (`1812L300/16GR`) holds `3.0 A` (trips `5.0 A`) and `IP5306` delivering `5 V / 2.1 A` from a `3.3 V` cell pulls **`~3.2–3.6 A`** from `J9`. | Kerem Decision |
| **T2** | Single `Q1` (`AO3401A`) SOT-23 Peak Thermals | **High** | On `rev 37`, a single `Q1` (`AO3401A`, SOT-23) carries all battery current. Safe at `1.5 A` (`0.20 W`), but at `3.0 A` peak low-battery boost (`R_DS(on),hot ≈ 95–105 mΩ`), `P = I²R ≈ 0.86–0.95 W` (`ΔT_J ≈ 100–113°C` in SOT-23). | Kerem Decision |
| **T3** | `VBUS_RAW` Neck (`0.3 mm`) & `IP5306` Thermals | **Medium** | `VBUS_RAW` narrows to `0.3 mm` for `3.154 mm` at `J1` (preferred `0.5 mm`); `connect_electrical` does not simulate DC IR drop / thermal rise on the 11 power rails; `U2` (`IP5306`, ESOP-8) is rated `0°C` to `+70°C` ambient. | Kerem Review |
| **P2** | Physical Peripheral Pinouts (`J2–J7`) | **Critical** *(Owner)* | Off-the-shelf ST7789, TTP223, MicroSD, MAX98357A, WS2812B, and buzzer breakout modules have not yet been bench-measured to verify Pin 1 → N order against schematic. | Owner Bench Test |

---

## 2. Relevant Schematic Excerpts (Verified Live from Cuprio `revision 37`)

### 2.1 USB-C Input, ESD/TVS & Battery Reverse-Polarity Protection
```text
J1 (TYPE-C-31-M-12, C165948):
  A4B9, B4A9 -> VBUS_RAW    | A1B12, B1A12, 1..4 -> GND
  A5 -> USB_CC1 (R3 5.1k -> GND) | B5 -> USB_CC2 (R4 5.1k -> GND)
  A6, B6 -> USB_DP_CONN -> R5 (22R) -> USB_DP_MCU (U1.14 / GPIO20)
  A7, B7 -> USB_DM_CONN -> R6 (22R) -> USB_DM_MCU (U1.13 / GPIO19)
  D1 (SRV05-4, C7420376): 1=USB_DP_CONN, 2=GND, 3=USB_DM_CONN, 4=USB_CC1, 5=VBUS_RAW, 6=USB_CC2
  D3 (SMAJ5.0A, C2925443): 1(K)=VBUS_RAW, 2(A)=GND
  C6 (100nF): VBUS_RAW -> GND
  F2 (1812L300/16GR, C18198349, 3A/16V PTC): VBUS_RAW -> VBUS_5V

J9 (WAFER-PH2.0-2PWB, C3029440, 2A):
  1 -> VBAT_CONN | 2, 3, 4 -> GND
  F1 (1812L300/16GR, 3A/16V PTC): VBAT_CONN -> VBAT_FUSED
  Q1 (AO3401A, C15127): 1(G)=Q1_GATE (R7 100k -> GND), 2(S)=VBAT_PMIC, 3(D)=VBAT_FUSED
  VBAT ADC: VBAT_PMIC -> R8 (100k) -> VBAT_ADC (U1.39 / GPIO1) -> R9 (100k) || C7 (100nF) -> GND
```

### 2.2 5 V PMIC (`IP5306`) & Primary 3.3 V Synchronous Buck (`TLV62569`)
```text
U2 (IP5306, C181692, ESOP-8, non-I2C):
  1(VIN)=VBUS_5V (C8, C9: 2x 22uF) | 2(LED1)=IP_LED1 -> LED2(A), LED2(K)->GND | 3,4=NC
  5(KEY)=IP_KEY -> SW3 -> GND      | 6(BAT)=VBAT_PMIC (C10, C11: 2x 22uF)
  7(SW)=IP_SW -> L1 (1uH 4.15A, C42193) -> VBAT_PMIC
  8(VOUT)=5V_SYS (C12, C13: 2x 22uF + C14 100nF; R10 1k -> LED3 -> GND) | 9(EP)=GND

U3 (TLV62569DBVR, C141836, SOT-23-5):
  1(EN)=5V_SYS | 2(GND)=GND | 3(SW)=BUCK_SW -> L2 (1uH 4.15A) -> 3V3_BUCK (C17, C18: 2x 22uF)
  4(VIN)=5V_SYS (C15 10uF + C16 100nF)
  5(FB)=BUCK_FB <- R11 (100k) to 3V3_BUCK, R12 (22k) to GND  [Vout = 0.6 * (1 + 100/22) = 3.327 V]
```

### 2.3 Supercapacitor Brownout Backup (`U7`, `D2`, `R13–R19`, `U8`, `SC1/SC2`, `U4`, `U5`)
```text
U7 (XC6206P332MR-G, C5446, 3.30V 200mA LDO):
  3(VIN)=5V_SYS (C19 1uF) | 1(GND)=GND | 2(VOUT)=SC_LDO_OUT (C20 1uF)
  D2 (1N4148WS, C2128): 2(A)=SC_LDO_OUT -> 1(K)=SC_CHG_IN
  SERIES CHARGE LIMITER (66 OHM TOTAL):
    SC_CHG_IN -> R13 (22R) -> SC_CHG_N1 -> R14 (22R) -> SC_CHG_N2 -> R15 (22R) -> V_SCAP
  BLEED & 2.75V OVP CLAMP:
    R16 (10k) || R17 (10k) : V_SCAP -> GND  (5.0 kOhm combined)
    U8 (TL431A-MS, C19272793): 2(K)=V_SCAP, 3(A)=GND, 1(REF)=SC_OVP_REF
    R18 (1k): V_SCAP -> SC_OVP_REF | R19 (10k): SC_OVP_REF -> GND [Vclamp = 2.5 * (1 + 1/10) = 2.75 V]
  STORAGE (1S2P, DNP LOCAL):
    SC1, SC2 (TV0820-3R0335-R, 3.0V 3.3F each, dnp=yes, in_bom=no): 1(POS)=V_SCAP, 2(NEG)=GND (6.6 F total)

U4 (TPS61023DRLR, C919459, SOT-563):
  3(VIN)=V_SCAP (C21 10uF) | 2(EN)=V_SCAP | 4(GND)=GND
  5(SW)=SC_BST_SW <- L3 (1uH 4.15A) <- V_SCAP
  6(VOUT)=3V3_SCAP (C22, C23: 2x 22uF)
  1(FB)=SC_BST_FB <- R20 (470k) to 3V3_SCAP, R21 (100k) to GND [Vout = 0.595 * (1 + 470/100) = 3.392 V]

U5 (TPS2116DRLR, C3235557, SOT-583):
  3(VIN1)=3V3_BUCK (C24 10uF) | 6(VIN2)=3V3_SCAP | 2,7(VOUT)=3V3_MCU (C26..C29: 4x 22uF + C30 100nF)
  5(MODE)=5V_SYS              | 1(GND)=GND
  4(PR1)=MUX_PR1 (C25 100nF -> GND) <- R22 (33k to 5V_SYS), R23 (10k to GND), R24 (330k to PWR_FAIL_N)
  8(ST)=PWR_FAIL_N (open-drain LOW on VIN2) -> U1.31 (GPIO38), pulled up via R25 (10k) to 3V3_MCU
```

---

## 3. Component Datasheets (Verified LCSC / Manufacturer Links)

| Ref(s) | MPN | LCSC | Package | Key Ratings | Datasheet URL |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `U1` | `ESP32-S3-WROOM-1U-N16R8` | `C3013946` | SMD 19.2×18 | `3.0–3.6 V`, 355 mA typ TX, U.FL | [LCSC PDF](https://www.lcsc.com/datasheet/lcsc_datasheet_2411121101_Espressif-Systems-ESP32-S3-WROOM-1U-N16R8_C3013946.pdf) |
| `J1` | `TYPE-C-31-M-12` | `C165948` | USB-C 16P | `20 V / 5 A`, 10k cycles | [LCSC PDF](https://www.lcsc.com/datasheet/lcsc_datasheet_2205251630_Korean-Hroparts-Elec-TYPE-C-31-M-12_C165948.pdf) |
| `D1` | `SRV05-4` | `C7420376` | SOT-23-6L | `5 V`, 4-ch, 1 pF, 80 W ESD | [LCSC PDF](https://wmsc.lcsc.com/wmsc/upload/file/pdf/v2/lcsc/2407101112_hongjiacheng-SRV05-4_C7420376.pdf) |
| `D3` | `SMAJ5.0A` | `C2925443` | SMA | `5.0 V` VRWM, 6.4 V VBR, 400 W | [LCSC PDF](https://wmsc.lcsc.com/wmsc/upload/file/pdf/v2/lcsc/2312271606_Liown-SMAJ5-0A_C2925443.pdf) |
| `F1, F2` | `1812L300/16GR` | `C18198349` | 1812 | `3.0 A` hold / `5.0 A` trip, `16 V` | [LCSC PDF](https://wmsc.lcsc.com/wmsc/upload/file/pdf/v2/lcsc/2403012040_LUTE-1812L300-16GR_C18198349.pdf) |
| `J9` | `WAFER-PH2.0-2PWB` | `C3029440` | PH2.0 2P SMD | **`2.0 A`**, `250 V` *(see T1)* | [LCSC PDF](https://wmsc.lcsc.com/wmsc/upload/file/pdf/v2/lcsc/2205271745_XUNPU-WAFER-PH2-0-2PWB_C3029440.pdf) |
| `Q1, Q2` | `AO3401A` | `C15127` | SOT-23 | P-MOS `-30 V / -4 A`, `60 mΩ @ 4.5 V`, `85 mΩ @ 2.5 V` | [LCSC PDF](https://www.lcsc.com/datasheet/lcsc_datasheet_2412061733_Alpha---Omega-Semicon-AO3401A_C15127.pdf) |
| `U2` | `IP5306` | `C181692` | ESOP-8 | `5 V / 2.1 A` boost + `2.1 A` chg, `0–70°C` | [LCSC PDF](https://www.lcsc.com/datasheet/lcsc_datasheet_2304140030_INJOINIC-IP5306_C181692.pdf) |
| `L1–L3` | `SWPA4030S1R0NT` | `C42193` | SMD 4×4 mm | `1.0 µH ±30%`, `4.15 A` Irms, `5.7 A` Isat, `18 mΩ` | [LCSC PDF](https://wmsc.lcsc.com/wmsc/upload/file/pdf/v2/lcsc/2310251551_Sunlord-SWPA4030S1R0NT_C42193.pdf) |
| `U3` | `TLV62569DBVR` | `C141836` | SOT-23-5 | `2.5–5.5 V` in, `2 A`, `1.5 MHz`, `VFB=0.6 V` | [LCSC PDF](https://www.lcsc.com/datasheet/lcsc_datasheet_1809251629_Texas-Instruments-TLV62569DBVR_C141836.pdf) |
| `U7` | `XC6206P332MR-G` | `C5446` | SOT-23-3L | `3.30 V ±2%`, `200 mA`, `6 V` max in | [LCSC PDF](https://www.lcsc.com/datasheet/lcsc_datasheet_2304140030_Torex-Semicon-XC6206P332MR-G_C5446.pdf) |
| `D2` | `1N4148WS` | `C2128` | SOD-323 | `100 V / 150 mA`, `V_F ≈ 0.58–0.85 V` | [LCSC PDF](https://www.lcsc.com/datasheet/lcsc_datasheet_1810101110_Jiangsu-Changjing-Electronics-Technology-Co---Ltd--1N4148WS_C2128.pdf) |
| `U8` | `TL431A-MS` *(cand. `CJ431`)* | `C19272793` (`C3113`) | SOT-23 | `2.5 V ±0.5%`, `100 mA`, `I_Kmin ≈ 0.4–1 mA` | [TL431A-MS PDF](https://wmsc.lcsc.com/wmsc/upload/file/pdf/v2/lcsc/2312081751_MSKSEMI-TL431A-MS_C19272793.pdf) / [CJ431 PDF](https://www.lcsc.com/datasheet/lcsc_datasheet_2304140030_Jiangsu-Changjing-Electronics-Technology-Co---Ltd--CJ431_C3113.pdf) |
| `U4` | `TPS61023DRLR` | `C919459` | SOT-563 | `0.5–5.5 V` in (`1.8 V` startup), `3 A` sw, `VFB=0.595 V` | [TI Product/PDF](https://www.ti.com/lit/gpn/tps61023) |
| `U5` | `TPS2116DRLR` | `C3235557` | SOT-583 | `1.6–5.5 V` op, `6.0 V` abs max, `2.5 A` | [TI Product/PDF](https://www.ti.com/cn/lit/gpn/tps2116) |
| `U6` | `SN74AHCT1G125DBVR` | `C7484` | SOT-23-5 | `4.5–5.5 V`, `VIH=2.0 V`, `6.5 ns` | [LCSC PDF](https://www.lcsc.com/datasheet/lcsc_datasheet_1809192136_Texas-Instruments-SN74AHCT1G125DBVR_C7484.pdf) |
| *(Mode B)* `SW4, SW5` | `SS-3235S-L1` | `C500055` | SMD R/A DPDT | `50 mA @ 12 V` logic gate drive only | [LCSC PDF](https://www.lcsc.com/datasheet/lcsc_datasheet_2110111230_XKB-Connection-SS-3235S-L1_C500055.pdf) |
| *(Mode B)* `D4` | `SS34` | `C8678` | SMA | `3 A / 40 V` Schottky, `550 mV @ 3 A` | [LCSC PDF](https://www.lcsc.com/datasheet/lcsc_datasheet_2407101107_MDD-Microdiode-Semiconductor-SS34_C8678.pdf) |

---

## 4. Engineering Calculations, Assumptions & Worst-Case Operating Conditions

### 4.1 System Load Budget & Operating Envelope (Assumed)
- **Ambient temperature:** `20°C–40°C` indoor desk enclosure (up to `~50–55°C` local PCB air inside enclosed 3D-printed shell).
- **Typical active station load (5 V rail):** ESP32-S3 Wi-Fi (`~150–250 mA` @ 3.3 V) + ST7789 backlight (`~60 mA` @ 3.3 V) + 24× WS2812B LEDs (software-limited brightness `~150–400 mA` @ 5 V) + MAX98357A idle/moderate (`~50–250 mA` @ 5 V) ≈ **`0.5–1.0 A` @ 5 V** (`~0.8–1.6 A` from 3.7 V cell).
- **Worst-case peak load (uncapped firmware / surge):** ESP32-S3 TX burst (`~355 mA`) + TFT + SD write (`~100 mA`) + 24× WS2812B full white (`~1.2–1.4 A`) + MAX98357A peak (`~0.6 A`) → up to **`2.1 A` @ 5 V (`10.5 W`, `IP5306` limit)**.
  - At `V_BAT = 3.3 V`, `η ≈ 88%`: $I_{\text{BAT,peak}} = \frac{10.5\text{ W}}{0.88 \times 3.3\text{ V}} \approx \mathbf{3.61\text{ A}}$ (exceeds `J9` `2.0 A` rating and stresses single `Q1` SOT-23!).

### 4.2 Supercapacitor Charging, Equilibrium Voltage & Hold-Up Math (`E2`, `E3`)
- **Initial inrush (`V_SCAP = 0 V`, `U7 = 3.30 V`, `D2 V_F ≈ 0.85 V`, `R_ser = 3 × 22 Ω = 66 Ω`):**
  $$I_{\text{init}} = \frac{3.30 - 0.85}{66\text{ }\Omega} \approx 37.1\text{ mA}, \qquad P_{\text{per-resistor}} = (0.0371)^2 \times 22 \approx 30.3\text{ mW} \ll 100\text{ mW (0603)}$$
- **Time constant (`C = 6.6 F`):** $\tau = R C = 66 \times 6.6 = 435.6\text{ s}$ (`~7.26 min`; `~15–20 min` to reach `~95%` steady state).
- **Steady-state resistive bleed on `V_SCAP`:** $R_{\text{bleed}} = (R16 \parallel R17) \parallel (R18 + R19) = 5.0\text{ k}\Omega \parallel 11.0\text{ k}\Omega = 3.438\text{ k}\Omega \implies I_{\text{bleed}} \approx 0.76\text{–}0.80\text{ mA}$.
- **Steady-state `V_SCAP` equilibrium:** At `I ≈ 0.76 mA`, `1N4148WS` drops `~0.58–0.65 V` at `25°C` (`~0.70 V` cold `0°C`), plus `0.05 V` across `66 Ω`:
  - Nominal (`U7 = 3.30 V`, `25°C`): $V_{\text{SCAP,eq}} \approx 3.30 - 0.62 - 0.05 = \mathbf{2.63\text{ V}}$ (cold `-2%` `U7 = 3.234 V`: `~2.49 V`).
  - Hot / high-tolerance (`U7 = 3.366 V`, `D2 V_F = 0.45 V`): $I_{\text{shunt,U8}} \approx \frac{3.366 - 0.45 - 2.75}{66} - 0.8\text{ mA} \approx 1.7\text{ mA}$, $P_{\text{U8}} \approx 4.7\text{ mW}$ (thermally negligible).
- **Available hold-up energy (`2.60 V → 0.70 V` at `η ≈ 85%`):**
  $$E_{\text{avail}} = \tfrac{1}{2}(6.6)(2.60^2 - 0.70^2) \times 0.85 \approx \mathbf{17.6\text{ J}} \implies \text{at } 1.0\text{ W (300 mA @ 3.3 V, shed LEDs/TFT)} \approx \mathbf{17.6\text{ s}}$$

### 4.3 `TPS2116` (`U5`) Priority Switchover & Hysteresis Math (`E4`)
- `R22 = 33 kΩ` (`5V_SYS`), `R23 = 10 kΩ` (`GND`), `R24 = 330 kΩ` (`PWR_FAIL_N`), `R25 = 10 kΩ` (`3V3_MCU`), `VREF = 1.0 V`:
  - **Normal (`VIN1` active, `ST = Hi-Z`, pulled up to `3.327 V` via `R25`):**
    - At `5V_SYS = 5.0 V`: $V_{\text{PR1}} = \frac{5.0/33 + 3.327/340}{1/33 + 1/10 + 1/340} = \mathbf{1.211\text{ V}} > 1.0\text{ V}$.
    - **Falling trip (`VIN1 → VIN2`):** $V_{\text{5V,fall}} = \mathbf{4.07\text{ V}}$.
  - **Backup (`VIN2` active, `ST = LOW = 0 V`):**
    - $R_{\text{bot}} = 10\text{ k}\Omega \parallel 330\text{ k}\Omega = 9.706\text{ k}\Omega$.
    - **Rising return (`VIN2 → VIN1`):** $V_{\text{5V,rise}} = 1.0 \times \frac{33 + 9.706}{9.706} = \mathbf{4.40\text{ V}}$ (`0.33 V` hysteresis).

### 4.4 `Q1` (`AO3401A`) Thermal Math (`T2`) & `VBUS_RAW` Trace (`T3`)
- **Single `Q1` (`rev 37` baseline, SOT-23 `R_θJA ≈ 120°C/W` on 4L board):**
  - `1.5 A` (`V_BAT = 3.7 V`, `R_DS(on) ≈ 75 mΩ`): $P = 0.17\text{ W}$ (`ΔT_J ≈ 20°C` — safe).
  - `2.0 A` (`V_BAT = 3.3 V`, `R_DS(on),hot ≈ 95 mΩ`): $P = 0.38\text{ W}$ (`ΔT_J ≈ 46°C` — acceptable).
  - `3.0 A` (`V_BAT = 3.3 V`, `R_DS(on),hot ≈ 105 mΩ`): $P = \mathbf{0.945\text{ W}}$ (`ΔT_J ≈ 113°C` — **exceeds safe SOT-23 limit!**).
- **`VBUS_RAW` neck (`0.3 mm` × `3.154 mm`, 1 oz outer copper):** IPC-2152 `~1.8–2.1 A` gives `~10–15°C` rise over `3.15 mm` (higher if sustained `3.0 A` at `F2` hold limit).

---

## 5. Proposed Power-Switch Upgrade (`SW4` BAT + `SW5` MASTER Mode B — HELD PENDING APPROVAL)

> **Status:** **NOT implemented on Cuprio `revision 37` or in `kicad/`.** Requires Kerem's explicit sign-off or redlines before any schematic/layout change.

### 5.1 Functional Goals & Proposed BOM Delta (`+13` SMT parts, `+1` Extended SKU)
- **`SW4` (`BAT ON/OFF`, `SS-3235S-L1` `C500055`):** Isolates the 1S Li-Ion cell via back-to-back paralleled P-MOSFETs (`Q1A//Q1B` reverse-polarity + `Q4A//Q4B` battery disconnect, 4× Basic `AO3401A` `C15127`) while preserving USB-only operation via **`D4` (`SS34` `C8678`, Basic `3 A / 40 V` Schottky)** bypassing `IP5306` directly from `VBUS_SW` to `5V_PRE_MASTER` (`~4.5–4.6 V` when `SW4 = OFF`).
- **`SW5` (`MASTER ON/OFF` Mode B, `SS-3235S-L1` `C500055`):**
  - **Pole A:** Drives `Q5` (`AO3401A`, cuts `5V_PRE_MASTER → 5V_SYS`) AND `Q6` (`AO3401A`, cuts `VBUS_5V → VBUS_SW` upstream of `IP5306` so charging is also disabled when `SW5 = OFF`), isolated by steering diodes **`D5`, `D6` (`1N4148WS` `C2128`)** to prevent gate cross-leakage when USB is unplugged (`R41–R43 = 100 kΩ` Basic, reusing `R7`).
  - **Pole B:** Pulls `U4` (`TPS61023 EN`, Pin 2) to `GND` when `SW5 = OFF` to prevent zombie supercapacitor run-on.
- **Mechanical Layout Plan:** Relocate `J7` (`BUZZER`) to lower-left `(5.0, 56.0)` so `J1` (USB-C), `SW4` (BAT), and `SW5` (MASTER) align cleanly along the top edge (`y = 0`, `11.5 mm` pitch, `3.2 mm` actuator protrusion).

### 5.2 Mode B Power-Loss Calculation (Corrected $P = I^2 R$) & Open Concerns
- **Corrected paralleled `Q1A//Q1B` + `Q4A//Q4B` dissipation (`4× AO3401A`):**
  - At `3.0 A`, `25°C` (`R_DS(on) ≈ 68 mΩ` @ `3.7 V`): $I_{\text{FET}} = 1.5\text{ A} \implies P = \mathbf{0.153\text{ W/FET}}$ (`0.61 W` total across 4 FETs).
  - At `3.0 A`, `3.0 V` hot (`105 mΩ`): $P = \mathbf{0.236\text{ W/FET}}$ (`ΔT_J ≈ 28°C`).
  - At `4.1 A` abs. peak, hot: $P = \mathbf{0.441\text{ W/FET}}$ (`ΔT_J ≈ 53°C`).
- **Unresolved Mode B Engineering Concerns for Kerem:**
  1. **Transient current sharing & hot-plug SOA** across paralleled `AO3401A` pairs vs. upgrading to a dedicated lower-$R_{\text{DS(on)}}$ dual P-MOSFET (`+$3.07` Extended SKU).
  2. **`D4` (`SS34`) USB-only bypass around `IP5306`:** Verify zero destructive back-powering into `IP5306 VOUT`/`SW` when `VBAT = 0` (`SW4 = OFF`) and confirm `WS2812B` / `MAX98357A` margins at `~4.5–4.6 V`.
  3. **`Q6` orientation & reverse blocking:** Confirm zero battery boost leakage from `IP5306 VIN` or `D4` back onto an unplugged USB-C `VBUS` receptacle.
  4. **`D5`/`D6` gate steering `|V_GS|` margin** at `4.5 V` minimum USB input (`|V_GS| ≈ 4.5 - 0.65 = 3.85 V`).
  5. **`R8/R9` ADC divider tap:** Confirm keeping `R8` on `VBAT_PMIC` (downstream of `Q1/Q4`) for `< 1 µA` shelf drain and zero `GPIO1` ESD phantom-powering when `SW4 = OFF`.
  6. **`SW5` Pole B → `U4.EN`:** Verify clean supercap boost shutdown and `U5` behavior with zero oscillation or `V_SCAP` shorting.

---

## 6. Explicit Engineering Questions Requiring Approval

1. **`E2` (`R13–R15` `66 Ω` Series):** Is `~2.55–2.65 V` steady-state `V_SCAP` and `~15–20 min` charge time acceptable, or should we change `R13–R15` (e.g., lower series resistance / parallel), reduce `R16/R17` bleed current, or change `D2` to a low-drop Schottky (`BAT54`/`SS34`)?
2. **`E3` (`U8` `TL431` + Cost Drop-In `CJ431` `C3113`):** Is `U8` stable on `C21 = 10 µF` during bare-board bring-up before `SC1`/`SC2` are installed? Also, do you approve replacing Extended `TL431A-MS` (`C19272793`) with Basic **`CJ431` (`C3113`, identical SOT-23 pinout `1=R, 2=K, 3=A`, `±0.5%`, `-$3.05`)**?
3. **`E4` (`U5.MODE` on `5V_SYS`):** Approve tying `TPS2116` Pin 5 directly to `5V_SYS`, or require re-tying to `3V3_MCU` / adding a series resistor?
4. **`T1` & `T2` (`J9` `2.0 A` Rating & Single `Q1` Thermals):** Is `J9` (`PH2.0 2A`) + `F1` (`3 A`) acceptable under capped DeskFlow firmware current (`<= 1.8 A` bat), or do you require upgrading `J9` to a `3 A` SMD connector (e.g., JST-XH `C7429671`) and/or paralleling/upgrading `Q1` even without Mode B?
5. **`T3` (`VBUS_RAW` `0.3 mm` Neck & `IP5306` Thermals):** Approve `0.3 mm × 3.154 mm` stub and `IP5306` ESOP-8 layout, or require widening `VBUS_RAW` to `>= 0.5 mm`?
6. **Mode B (`SW4` + `SW5`):** **Approve as specified**, **Approve with redlines** (specify exact component/topology edits), or **Reject** (ship `rev 37` without `SW4`/`SW5`)?

---

## 7. Structured Engineering Sign-Off Response Table (For Kerem)

> Please mark each row **`PASS`**, **`FAIL`**, **`REDLINE`**, or **`NOT REVIEWED`** and add redline notes where applicable.

| # | Audit Item / Subsystem | Ref(s) | Status (`PASS` / `FAIL` / `REDLINE` / `NOT REVIEWED`) | Engineering Comments / Required Redlines |
| :-: | :--- | :--- | :---: | :--- |
| 1 | USB-C input protection, `VBUS_RAW` `0.3 mm` neck & `F2` (`3 A`) | `J1, D1, D3, F2, R3–R6` | `NOT REVIEWED` | |
| 2 | Battery input `J9` (`2 A`), `F1` (`3 A`), `Q1` (`AO3401A`) thermal/SOA | `J9, F1, Q1, R7–R9` | `NOT REVIEWED` | |
| 3 | `IP5306` charging/boost thermals, `LED2` direct drive, 32 s auto-off | `U2, L1, C8–C14, LED2, SW3` | `NOT REVIEWED` | |
| 4 | Primary 3.3 V buck regulation & transient stability (`3.327 V`) | `U3, L2, R11–R12, C15–C18` | `NOT REVIEWED` | |
| 5 | Supercap charger (`U7` + `D2` + `R13–R15` `66 Ω` series + `R16/R17`) | `U7, D2, R13–R17, C19–C20` | `NOT REVIEWED` | |
| 6 | Supercap `2.75 V` OVP clamp stability (`C21 = 10 µF` DNP) & `CJ431` (`C3113`) swap | `U8, R18–R19, SC1–SC2, C21` | `NOT REVIEWED` | |
| 7 | Supercap boost (`3.392 V`) & `TPS2116` mux (`MODE=5V_SYS`, `PR1` hysteresis) | `U4, L3, U5, R20–R25, C22–C30` | `NOT REVIEWED` | |
| 8 | Mode B `SW4` (`Q1A/B + Q4A/B` SOA) & `D4` (`SS34`) USB-only bypass | `SW4, Q1A/B, Q4A/B, D4` | `NOT REVIEWED` | |
| 9 | Mode B `SW5` (`Q5/Q6`, `D5/D6`, `R8/R9` tap, Pole B → `U4.EN`, `J7` move) | `SW5, Q5, Q6, D5, D6, R41–R43` | `NOT REVIEWED` | |
| 10 | Overall release gate for DeskFlow Rev 3.0 electrical safety | Whole Board | `NOT REVIEWED` | |

---

## 8. Reference PCB Visuals & Automated Verification Summary (`rev 37`)

- **Cuprio `rev 37` Assembled Renders:** [3D Top](../screenshots/rev37_cuprio/DeskFlow_Rev3_Rev37_Cuprio_3D.png) | [3D Bottom](../screenshots/rev37_cuprio/DeskFlow_Rev3_Rev37_Cuprio_3D_Bottom.png) | [Top 2D](../screenshots/rev37_cuprio/DeskFlow_Rev3_Rev37_Cuprio_Top.png) | [Bottom 2D](../screenshots/rev37_cuprio/DeskFlow_Rev3_Rev37_Cuprio_Bottom.png)
- **KiCad Raytraced Bare-Board Renders:** [3D Hero](../screenshots/kicad_raytraced/DeskFlow_Rev3_KiCad_3D_Hero.png) | [3D Bottom](../screenshots/kicad_raytraced/DeskFlow_Rev3_KiCad_3D_Bottom.png) | [Top 2D](../screenshots/kicad_raytraced/DeskFlow_Rev3_KiCad_Top.png) | [Bottom 2D](../screenshots/kicad_raytraced/DeskFlow_Rev3_KiCad_Bottom.png)
- **Automated Verification Baseline:** KiCad ERC `0`, KiCad DRC `0`, Unconnected `0`, Schematic Parity `0` (all 5 courtyard rules enabled), Cuprio `rev 37` blockers `0`, routed `270/270`, JLCPCB DFM `0` findings, `USB_DP_MCU / USB_DM_MCU` `Z_diff = 93 Ω` (`1.34 mm` skew).
