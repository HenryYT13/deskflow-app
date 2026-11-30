# DeskFlow Controller Rev 2.1 — Module-First Power & System Architecture (1S2P Audited)

**Revision Status:** Active Development Schematic Revision (**Branch `rev2.1-module-first` — Schematic Only, Uncommitted, PCB NOT Approved/Generated Yet**)  
**Classification:** Student Budget Module-First Redesign + Independent 1S2P Supercapacitor Power-Path Revision  
**Verification Legend:**
- **[VERIFIED]:** Confirmed in generated KiCad schematic files, `s3_hardware_config.h`, `deskflow_s3.ino`, LCSC SKU records, or manufacturer datasheets.
- **[CALCULATED]:** Computed independently via Ohm's law, RC charging, datasheet power-stage equations, and Python step integration.
- **[PROVISIONAL]:** External breakout modules (`MOD_*`) whose exact physical footprints/pinouts **MUST** be physically measured before PCB layout.
- **[NOT TESTED ON HARDWARE]:** All runtime thermal, droop, brownout, and hold-up durations remain unmeasured on real silicon/PCBs.

---

## 1. End-to-End 1S2P Power Architecture

Following the mandatory **1S2P (`SC1 // SC2` = two `3.3 F / 3.0 V` Eaton `TV0820-3R0335-R` supercapacitors in parallel = `6.6 F` nominal, `<= 3.0 V` maximum)** requirement, Rev 2.1 separates heavy `5 V` peripheral bursts (`+5V_IP5306`) from the regulated `3.3 V` single-buck backed-up logic domain (`+3V3_MCU` / `+3V3_PERIPH`):

```
+5V_USB (USB-C J_USB 16-pin, R3/R4 5.1k CC1/CC2, USBLC6-2SC6 D_ESD, SMAJ6.0A D_TVS)
  │
  ▼
MOD_IP5306 [PROVISIONAL] ◄── VBAT_IP5306 ◄── Q_REV (AO3401A Reverse-Polarity) ◄── PTC_BAT (RXEF250 2.5A) ◄── J_BATT (JST-PH 2A, Protected 18650 BMS+NTC)
  │                             │
  │                             └── 100k/100k + 100nF ─► GPIO1 (VBAT_ADC)
  │
  ├──► +5V_IP5306 (Unbacked Main 5V Rail: 5.0–5.15 V typ)
  │      ├──► J_LED (24x WS2812B via SN74AHCT1G125DBVR + 330R + 100k PD)
  │      ├──► MOD_AUDIO [PROVISIONAL] (MAX98357A Class-D -> 4R 3W speaker)
  │      ├──► (Opt 2-3 on JP_TFT_VCC / JP_SD_VCC ONLY if user selects 5V module)
  │      │
  │      ├──► MOD_BUCK1 [PROVISIONAL] (>=1.5 A @ 3.30 V, e.g. Mini-360 / MP1584EN)
  │      │       └──► +3V3_BUCK (3.30 V) ─────────────────────────────┐
  │      │                                                            ▼
  │      └──► U_SC_LDO (XC6206P332MR, 3.30 V ±2%)              U_MUX (TPS2116DRLR)
  │              │                                                │ VIN1 = +3V3_BUCK
  │              ▼                                                │ VIN2 = +3V3_SCAP
  │           D_SC_CHG (1N4148WS, <= 0.1 µA rev @ 25°C)           │ MODE = +5V_IP5306
  │              │                                                │ PR1  = 33k/10k//330k (+5V_IP5306)
  │              ▼                                                │ ~ST  ──► 10k PU to +3V3_MCU
  │           3x 22R 1% (66R total, 0603, <=38.5 mW/part)         │        & GPIO38 (PWR_FAIL_N)
  │              │                                                │
  │              ▼                                                ▼
  │           V_SCAP (~2.69V@25C / <=2.88V@70C)              +3V3_MCU ──► ESP32-S3, Active-LOW Buzzer, 3x TTP223
  │              ├──► SC1 // SC2 (1S2P, 6.6 F nom)                │
  │              ├──► R_SC_BLEED1 // R_SC_BLEED2 (5 kΩ)      JP_SINGLE_BUCK [1-2 DEFAULT]
  │              ├──► DZ_OVP (BZT52C2V7 secondary clamp)          ▼
  │              └──► U_SC_BST (TPS61023DRLR + 1.0uH SWPA4030) +3V3_PERIPH ──► ST7789 TFT + 3.3V MicroSD + J_EXP
  │                     └──► +3V3_SCAP (3.39 V) ─────────► U_MUX VIN2
```

---

## 2. Why Single-Stage 3.3 V Supercap Backup Was Selected Over 5 V Boost

Two 1S2P integration topologies were evaluated independently before modifying `04_SUPERCAP_BACKUP.kicad_sch`:
1. **Rejected (`1S2P -> 5.0 V Boost -> TPS2116 -> +5V_BACKUP`):** Boosting `~2.7 V -> 5.0 V` via `TPS61023` (`3.7 A` typ valley switch limit) or `MT3608` saturates around `~600–800 mA` output, collapsing immediately if `IP5306` droops during a `1.15–1.80 A` WS2812B + MAX98357A surge. It also suffers dual conversion losses (`~25%` energy wasted boosting `2.7V -> 5V -> 3.3V`).
2. **Selected (`1S2P -> TPS61023DRLR (3.39 V) -> TPS2116DRLR -> +3V3_MCU` & `+3V3_PERIPH`):**
   - Keeps `1S2P` (`SC1 // SC2`) strictly at **`<= 2.88 V`** across temperature — zero series cell imbalance, zero balancing resistors required.
   - Bypasses heavy unbacked `5 V` LEDs/Audio (`+5V_IP5306`) cleanly while backing up the `3.3 V` MCU, Active-LOW buzzer, `3× TTP223`, ST7789 TFT, and `3.3 V` MicroSD together under **Single-Buck Default (`JP_SINGLE_BUCK 1-2` bridged)**.
   - Eliminates `SPI` back-powering faults between ESP32-S3 (`+3V3_MCU`) and ST7789 / MicroSD (`+3V3_PERIPH`) and ensures MicroSD stays powered so emergency `SD.end()` / file close can complete on power failure.
   - Leaves `MOD_BUCK2` slot and `JP_SINGLE_BUCK 2-3` as an optional unpopulated expansion if a future split-rail configuration is explicitly desired.

---

## 3. Protection, Control & Compatibility Guarantees

| Subsystem | Design Choice & Verification Basis |
|---|---|
| **Supercap Topology (`SC1 // SC2`)** | **[VERIFIED]** Both positive pins tied to `V_SCAP`, both negative pins to `GND`; nominal `6.6 F / 3.0 V` (min EOL assumed `5.28 F`). **NOTE:** Per Eaton datasheet, `85°C` ambient requires `2.5 V` derating (`<= 65°C` supports full `3.0 V` rating). |
| **Charger Limiting & Backfeed Guard** | **[CALCULATED]** `XC6206P332MR` (`3.30 V ±2%`) + `1N4148WS` (`C2128` Basic) + `3× 22 Ω` (`C23345` Basic = `66 Ω`). Short-circuit/0V bank inrush is `42.0 mA` WC (`38.5 mW` per `0603`, `38.5%` of `100 mW @ 70°C` rating). `5 kΩ` bleed guarantees `Vf >= 0.48 V` so `V_SCAP` rests at `~2.69 V` (`25°C`) / `<= 2.88 V` (`70°C`); `BZT52C2V7` acts as secondary OVP clamp. |
| **Power-Fail Early Warning (`PWR_FAIL_N`)** | **[CALCULATED / VERIFIED PINOUT]** `PR1` (`33 kΩ / 10 kΩ // 330 kΩ`) monitors `+5V_IP5306`: switches `+3V3_BUCK -> +3V3_SCAP` in `~8 µs` at `+5V_IP5306 < 4.08 V` typ (`3.73–4.43 V` over `V_REF` `0.92–1.08 V`), recovers at `~4.40 V` (`323 mV` hysteresis). Asserts `~ST` LOW (`GPIO38`) while `MOD_BUCK1` output (`+3V3_BUCK`) is still regulated `3.30 V`! |
| **TPS2116 `MODE` Deadband Check** | **[VERIFIED DATASHEET]** `MODE = +5V_IP5306`. Normal `5.0–5.15 V` (`< 5.5 V` rec max) operates in Priority Mode; when `+5V_IP5306 -> 0 V`, `PR1 = 0 V` (`<< 0.35 V`) keeps `VIN2 > VIN1 -> VOUT = VIN2` in Auto-Switch Mode (zero shutdown state). |
| **Battery Protection Coordination** | **[CALCULATED]** `J_BATT` (`JST-PH B2B-PH-K`) is rated `2.0 A` max (AWG 24). `PTC_BAT` (`RXEF250`: `I_h = 2.50 A @ 20°C`, `~1.80–2.03 A @ 40–50°C`, `I_t = 5.00 A`, `~15.6 s @ 5.0 A`) is strictly a **secondary thermal fault limiter**; primary fast short-circuit protection relies on a **protected 18650 cell's internal DW01A/MOSFET BMS + NTC** (AND swapping `J_BATT` to `JST-XH` (`3 A`) is recommended in PCB layout if continuous battery peaks exceed `2.0 A`). |
| **Active-LOW Buzzer & ESP32 Strapping** | **[VERIFIED]** `J_BUZZER` powered from `+3V3_MCU` with `R_BUZ_PU` (`10 kΩ`) to `+3V3_MCU` matching `deskflow_s3.ino` `HIGH` idle state (`GPIO17`); `Q_REV` (`AO3401A`) blocks reverse cell insertion; `R_LED_PD` (`100 kΩ`) holds WS2812B data LOW during reset; `USB_DP`/`DM` pass via `USBLC6-2SC6` + `22 Ω` (`R5/R6`). |
| **Firmware Compatibility** | **[VERIFIED HEADER / INCOMPLETE SKETCH]** `s3_hardware_config.h` defines `#define PWR_FAIL_PIN 38` when `DESKFLOW_CUSTOM_PCB_REV2_1 == 1`. However, `deskflow_s3.ino` does **not yet** implement `PWR_FAIL_PIN` edge detection, peripheral load-shedding, emergency `SD.end()`/NVS save, or Wi-Fi brightness throttling! |
