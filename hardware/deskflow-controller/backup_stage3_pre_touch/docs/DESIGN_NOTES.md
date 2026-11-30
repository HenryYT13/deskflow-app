# DeskFlow Custom Controller — Stage 3 Schematic Design Notes

- **Revision:** 1.0 (Stage 3 Schematic — Pre-PCB)
- **Target Platform:** `firmware-esp32/deskflow_s3/` (`s3_hardware_config.h`)
- **MCU Module:** `ESP32-S3-WROOM-1-N16R8` (16 MB Flash, 8 MB Octal PSRAM)
- **Schematic Root:** [deskflow-controller.kicad_sch](../deskflow-controller.kicad_sch)
- **Rendered Schematic PDF:** [DeskFlow_Controller_Schematic.pdf](../DeskFlow_Controller_Schematic.pdf)

---

## 1. Architecture Overview (9 KiCad Sheets)

The schematic uses an explicit hierarchical multi-sheet structure matching JLCPCB 2-layer / 4-layer SMT manufacturing targets:

| Sheet | Filename | Subsystem & Key Components |
|---|---|---|
| Root | `deskflow-controller.kicad_sch` | Top-level hierarchical block diagram connecting all 8 sub-sheets |
| 01 | `01_MCU.kicad_sch` | `ESP32-S3-WROOM-1-N16R8` (`U1`), decoupling (`C1–C3`), `EN` RC delay + `SW1` RESET, `IO0` + `SW2` BOOT, explicit `no_connect` on `IO35/36/37` (PSRAM) & `IO3/45/46` (strapping) |
| 02 | `02_USB_C.kicad_sch` | 16-pin USB-C receptacle (`J_USB`, `TYPE-C-31-M-12`), `5.1 kΩ` `CC1/CC2` `Rd` (`R3, R4`), `USBLC6-2SC6` (`U6`) ESD, `22 Ω` series `R5/R6`, `SMAJ5.0A` (`D2`) VBUS TVS, `LM393DR` (`U5`) hardware CC current detector + `Q_N2` (`MMBT3904`) |
| 03 | `03_BATTERY_CHARGER.kicad_sch` | `J_BATT` (`JST XH 2.50 mm`), bidirectional reverse-polarity guard (`Q_REV` `AO3401A` + `Q_N1` `MMBT3904` + `D_REV`), `F_BAT` (`4 A` fuse), `BQ24072RGTR` (`U2`) power-path charger, `PGOOD#`/`CHG#` LEDs, `VBAT_ADC` (`100 kΩ / 100 kΩ`) |
| 04 | `04_POWER_3V3.kicad_sch` | `TPS63020DSJR` (`U3`) synchronous buck-boost (`L1 = 1.5 µH`), `560 kΩ / 100 kΩ` feedback (`3.300 V` exact), `PG` pull-up -> `PWR_3V3_PG` |
| 05 | `05_POWER_5V.kicad_sch` | `TPS61088RHLR` (`U4`) synchronous boost (`L2 = 1.5 µH`, `12 A`), `R30 = 43.2 kΩ` (`~1.0 MHz`), `R31 = 200 kΩ` (`5.95 A` typ switch limit), `C29 = 10 nF` (`1.20 ms` SS), `180 kΩ / 56 kΩ` (`5.074 V`) |
| 06 | `06_LED_POWER_DATA.kicad_sch` | `U8` (`TPS2553DBVR`, `R36 = 22.0 kΩ -> 1.09 A` nom for `+5V_LED` + `220 µF` `C38`), `U9` (`TPS2553DBVR`, `R38 = 47.0 kΩ -> 0.51 A` nom for `+5V_AUX`), `U7` (`SN74AHCT1G125DBVR` powered from `+5V_LED`) + `J_LED` |
| 07 | `07_PERIPHERALS.kicad_sch` | Modular 2.54 mm connectors: `J_TFT` (`+ JP_BLK` `3V3`/`GPIO2` option), `J_SD_SPI` (MISO/CS pull-ups + `100 nF`), `J_BTN` (`3+1` buttons), `J_I2C` (`4.7 kΩ` pull-ups), `J_I2S` (`+5V_AUX`, `100 kΩ` `SD_MODE` PD), `J_BUZZER` (`AO3400A` low-side + `1N4148WS` + `3.3 kΩ` piezo bleed) |
| 08 | `08_DEBUG_EXPANSION.kicad_sch` | `J_UART` (3.3 V UART0 recovery), `J_EXP` (1x10 safe expansion with `+3V3`, `500 mA` `+5V_AUX`, `IO38`, `IO48`, `I2C`, `TOUCH_INT`), and 10 copper test pads (`TP_*`) |

---

## 2. Critical Engineering Decisions & Protection Circuits

### 2.1 USB-C Current-Capability Detection (`U5 LM393DR` + `Q_N2`)
- **Problem Solved:** USB-A/PC ports limit safe continuous current to `500 mA`, whereas native USB-C PD/Rp (`1.5 A` or `3.0 A` source) holds `CC1` or `CC2` at `~0.92–2.04 V`. Software USB enumeration cannot protect cold-boot `VSYS` inrush before the MCU boots.
- **Circuit Implementation:**
  - `R7 (82 kΩ 1%)` and `R8 (20 kΩ 1%)` divide `+3V3` to `VREF = 0.647 V` (`[0.627 V .. 0.667 V]` across 1% tolerance), sitting squarely inside the USB-C specification gap between `0.5 A` max (`<= 0.61 V`) and `1.5 A` min (`>= 0.70 V`), smoothed by `C9 (100 nF)`.
  - `CC1` and `CC2` are RC-filtered (`R9/R10 10 kΩ`, `C10/C11 100 nF`, `τ = 1 ms`) into `U5` (`LM393DR`) non-inverting inputs (`IN1+`, `IN2+`).
  - Open-collector outputs `OUT1` & `OUT2` tie together as wired-OR pulled up by `R11 (10 kΩ)` to **`+3V3`** (`CHG_EN2`). `Q_N2 (MMBT3904)` inverts `CHG_EN2` into `CHG_EN1` pulled up by `R12 (10 kΩ)` to **`+3V3`**:
    - **Cold Start (`t = 0..2 ms`, `+3V3 = 0 V`):** `CHG_EN2 = 0 V`, `CHG_EN1 = 0 V` -> BQ24072 enters safe **`100 mA` USB100** limit until `+3V3` stabilizes.
    - **Default USB / Legacy Port (`CC <= 0.61 V`):** `OUT1/2` sink LOW -> `EN2 = 0, EN1 = 1 (3.3 V)` -> **`500 mA` USB500** hard limit.
    - **USB-C `1.5 A / 3.0 A` Source (`CC >= 0.70 V`):** `OUT1/2` Hi-Z -> `EN2 = 1 (3.3 V), EN1 = 0` -> **`1.41 A` ILIM** (`R20 = 1.1 kΩ`).
- **Stage 3 Overvoltage Refinement:** `R12` pulls up to **`+3V3` instead of `VBUS`**, ensuring `BQ24072 EN1` never sees `> 3.3 V` (max rating `7 V`) even during USB `VBUS` transients inside BQ24072's `28 V` OVP window.

### 2.2 Bidirectional Reverse-Polarity Battery Protection (`Q_REV` + `Q_N1`)
- **Topology (`03_BATTERY_CHARGER.kicad_sch`):** `J_BATT (+)` connects to `Q_REV (AO3401A)` **Drain**, and **Source** connects via `F_BAT (4 A)` to `VBAT`.
- **Why this handles both battery-only AND USB+battery:**
  - **Normal Cell (`+3.0..4.2 V`):** `R16 (47 kΩ)` turns `Q_N1 (MMBT3904)` ON, pulling `Q_REV` Gate toward `GND` via `R15 (10 kΩ)`. `Q_REV` sees `V_GS <= -3.0 V` and conducts with `< 65 mΩ` `RDS(on)` (charging & discharging seamlessly).
  - **Reversed Cell (`-3.7 V`) WITH or WITHOUT USB plugged in:** `J_BATT (+)` is at `-3.7 V`, keeping `Q_N1` strictly OFF (`D_REV` `1N4148WS` clamps base at `-0.6 V`, protecting `Q_N1` `V_EBO`). `R14 (100 kΩ)` pulls `Q_REV` Gate to `Source` (`0 V` battery-only, or `+4.2 V` if USB charger tries to float `VBAT`), turning `Q_REV` **OFF**, while `Q_REV`'s internal body diode blocks negative current from `Source -> Drain`!

### 2.3 BQ24072 Power-Path Charger (`U2`)
- **DPPM Advantage:** External USB powers `VSYS` (`OUT`, pins `10, 11`) independently of battery state, eliminating charge-termination false trips and supporting deeply discharged (`0–3.0 V`) cells cleanly.
- **Programmed Parameters:**
  - `R_ILIM = R20 = 1.1 kΩ 1%` -> `I_IN_MAX ≈ 1550 / 1.1k = 1.41 A` (USB-C 1.5A/3A mode).
  - `R_ISET = R19 = 1.8 kΩ 1%` -> `I_CHG_FAST ≈ 890 / 1.8k = 494 mA` (~0.2C–0.25C gentle charge for `2000–2500 mAh` Li-Ion).
  - `TD = VSS` -> Safety termination enabled (`CHRG` completes cleanly at `10%` taper).
  - `TS = 10 kΩ (R21)` to `VSS` -> Fixed normal-temperature dummy bias (external NTC thermistor pack not assumed on 2-pin JST-XH).

### 2.4 3.3V Synchronous Buck-Boost (`U3 TPS63020DSJR`)
- Chosen instead of an LDO or pure buck because `ESP32-S3-WROOM-1` (`3.0–3.6 V`) brownouts during `500–700 mA` Wi-Fi TX bursts when a single-cell Li-Ion battery droops to `3.1–3.4 V`.
- `VOUT = 0.500 V × (1 + R27/R28) = 0.500 × (1 + 560 kΩ / 100 kΩ) = 3.300 V` exact.
- `PS/SYNC = GND` enables automatic PFM light-load efficiency; `PG` pulls up to `+3V3` via `R29 (100 kΩ)` to form **`PWR_3V3_PG`**, gating `U4 (TPS61088)` boost and `U9 (+5V_AUX)` so `+3V3` rises first cleanly.

### 2.5 5.0V Boost (`U4 TPS61088RHLR`) & Hardware Current Limiting (`U8/U9 TPS2553DBVR`)
- **Boost Tuning:**
  - `VOUT = 1.204 V × (1 + 180 kΩ / 56 kΩ) = 5.074 V` — intentionally `+74 mV` above `5.00 V` to compensate for `TPS2553` `RDS(on)` (`~95 mΩ` -> `~90 mV` drop @ `0.95 A`), delivering **`~4.98 V`** at `J_LED`.
  - `FSW` -> `R30 = 43.2 kΩ` to `SW` (`~1.0 MHz`); `R_ILIM = R31 = 200 kΩ` (`5.95 A` typ / `4.65 A` min switch limit, safely `< L2 12 A` `I_sat`).
  - `MODE = NC` (PFM enabled at light load when LEDs are off and only `MAX98357A` / buzzer are idle).
- **Precision Current-Limited Load Switches (Replaces imprecise PPTC/FET):**
  - `U8 (+5V_LED)`: Controlled by `GPIO47` (`LED_PWR_EN` w/ `100 kΩ` PD `R35`). `ILIM = R36 = 22.0 kΩ 1%` enforces **`1.09 A` nominal (`~1.00–1.18 A` constant-current fault band)** per TI datasheet `I_OS = 23950 / R_ILIM`. Soft-charges bulk `C38 (220 µF) + C39 (22 µF)` without crashing `+5V`. Reports overcurrent faults via open-drain `LED_FAULT_N`.
  - `U9 (+5V_AUX)`: Enabled by `PWR_3V3_PG` (active whenever system is awake). `ILIM = R38 = 47.0 kΩ 1%` enforces **`0.51 A` nominal (`~0.47–0.55 A`)** dedicated to `MAX98357A` (`J_I2S`), Passive Buzzer (`J_BUZZER`), and `J_EXP` pin 3 (`+5V_AUX`). Isolates audio/expansion faults from crashing `+5V` LEDs or `+3V3` MCU.

### 2.6 Glitch-Free, Back-Power-Safe WS2812B Data Level Shifter (`U7 SN74AHCT1G125DBVR`)
- `U7 VCC` connects to **`+5V_LED` (NOT `+5V`)** with `OE# = GND` and `R40 (100 kΩ)` pull-down on input `A` (`GPIO15`):
  1. When `LED_PWR_EN = 0` (`+5V_LED = 0 V`), `U7` outputs `0 V`, preventing ESD clamp diode back-powering into an unpowered WS2812B strip.
  2. When MCU boots/resets (`GPIO15` Hi-Z), `R40` holds `A = 0 V` -> `Y = 0 V` (`R41 330 Ω` series termination to `J_LED`), eliminating spurious LED flash on reset.

### 2.7 Universal Passive Buzzer Driver (`J_BUZZER`) & TFT Backlight (`JP_BLK`)
- **Buzzer:** `Q2 (AO3400A)` low-side MOSFET driven by `GPIO17` (`BUZZER_PWM` via `R48 100 Ω`), locked OFF during reset/boot/crash by **`R49 (100 kΩ)` pull-down**. Both `D1 (1N4148WS` flyback for magnetic coil buzzers) and `R50 (3.3 kΩ` discharge resistor for capacitive piezo discs) are populated in parallel.
- **TFT Backlight Jumper (`JP_BLK`):** 3-pad solder jumper defaults to **`1–2` (`+3V3` direct, safe for all ST7789 2.54 mm modules)**. Bridging `2–3` connects `GPIO2` (`TFT_BLK`) via `R42 (100 Ω)` for PWM dimming (use only if the TFT breakout includes an onboard backlight transistor).

### 2.8 Battery ADC Telemetry (`VBAT_ADC` on `GPIO1`)
- `R24 (100 kΩ 1%)` and `R25 (100 kΩ 1%)` divide `VBAT` (downsampled downstream of `F_BAT`) `2:1` with `C17 (100 nF)` low-pass filter into `GPIO1 (ADC1_CH0)`:
  - `4.20 V` full cell -> **`2.100 V`** (well within ESP32-S3 `ADC_11db` linear range `<= 2.5 V`).
  - Continuous bleed draw = `~21 µA` (`< 1%` of `2500 mAh` cell self-discharge per month).

---

## 3. Reserved & Protected Pins (Strict Compliance)

- **`IO35 / IO36 / IO37` (`U1` Pads `28, 29, 30`):** Connected to internal Octal PSRAM inside `N16R8`. Explicitly marked `no_connect (X)` on `01_MCU.kicad_sch` — **DO NOT route or expose**.
- **`IO3 / IO46 / IO45` (`U1` Pads `15, 16, 26`):** Strapping pins marked `no_connect (X)` so `VDD_SPI = 3.3 V` and USB-JTAG boot straps cannot be corrupted by external peripherals.
- **`IO19 / IO20` (`U1` Pads `13, 14`):** Dedicated solely to native USB `D- / D+` (`USBLC6-2SC6` + `22 Ω` `R5/R6`). Never wired to `J_EXP`.
- **`GPIO38`:** Exposed cleanly on `J_EXP` (`Pin 6`) only (`TOUCH_INT` stays on `GPIO42` per DeskFlow Rev `s3_hardware_config.h` DevKitC-1 v1.1 alignment).
