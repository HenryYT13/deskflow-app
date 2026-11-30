# DeskFlow Custom Hardware Platform — Design Notes (Rev 2.0 Touch + Dual-PCB)

- **Revision:** 2.0 (Capacitive Touch + 5V Supercapacitor Hold-Up + Full 3D Models)
- **Target Firmware:** `firmware-esp32/deskflow_s3/` (`s3_hardware_config.h`, `DESKFLOW_TOUCH_PANEL_TTP223`)
- **Main Controller PCB:** [deskflow-controller-main.kicad_pcb](../deskflow-controller-main.kicad_pcb) (`108.0 × 86.0 mm`, 2-layer, `1.6 mm` FR-4)
- **Touch Panel PCB:** [deskflow-touch-panel.kicad_pcb](../../deskflow-touch-panel/deskflow-touch-panel.kicad_pcb) (`84.0 × 33.0 mm`, 2-layer, `1.0 mm` FR-4)
- **Schematics & Audits:** [DeskFlow_Controller_Schematic.pdf](../DeskFlow_Controller_Schematic.pdf) | [DeskFlow_Touch_Panel_Schematic.pdf](../../deskflow-touch-panel/DeskFlow_Touch_Panel_Schematic.pdf) | [Supercap Hold-Up](SUPERCAPACITOR_HOLDUP_DESIGN.md) | [3D Model Audit](3D_MODEL_AUDIT.md)

---

## 1. Dual-Board System Architecture

DeskFlow Rev 2.0 separates the core ESP32-S3 power/peripheral controller from the front-enclosure capacitive user interface so that control works reliably through a **1–2 mm solid ABS/PC enclosure wall** with **no mechanical holes or tactile button shafts**:

1. **Main Controller PCB (`deskflow-controller-main` — 9 KiCad Sheets, 168 schematic components, 172 PCB footprints):**
   - **01_MCU:** `ESP32-S3-WROOM-1-N16R8` (`U1`), `C1–C3` decoupling, `EN` RC delay + `SW1` RESET (`B3U-1000P`), `IO0` + `SW2` BOOT (`B3U-1000P`), explicit `no_connect` on `IO35/36/37` (internal Octal PSRAM) and `IO3/45/46` (strapping). `IO39` (legacy `BTN_EXTRA`) is cleanly retired to `no_connect`.
   - **02_USB_C:** 16-pin `TYPE-C-31-M-12` (`J_USB`), `5.1 kΩ` `CC1/CC2` `Rd` (`R3, R4`), `USBLC6-2SC6` (`U6`) ESD, `22 Ω` series `R5/R6`, `SMAJ5.0A` (`D2`) VBUS TVS, `LM393DR` (`U5`) hardware CC current detector + `Q_N2` (`MMBT3904`).
   - **03_BATTERY_CHARGER:** `J_BATT` (`JST XH 2.50 mm`), bidirectional reverse-polarity guard (`Q_REV` `AO3401A` + `Q_N1` `MMBT3904` + `D_REV`), `F_BAT` (`4 A` fuse), `BQ24072RGTR` (`U2`) power-path charger, `PGOOD#`/`CHG#` LEDs, `VBAT_ADC` (`100 kΩ / 100 kΩ`).
   - **04_POWER_3V3:** `TPS63020DSJR` (`U3`) synchronous buck-boost (`L1 = 1.5 µH`), `560 kΩ / 100 kΩ` feedback (`3.300 V` exact), `PG` pull-up -> `PWR_3V3_PG`.
   - **05_POWER_5V:** `TPS61088RHLR` (`U4`) synchronous boost (`L2 = 1.5 µH`, `12 A`, `180 kΩ / 56 kΩ` -> `5.074 V` `+5V_BOOST` isolated from supercap capacitance), `U10` (`TPS2553DBVR`, `R54 = 150 kΩ` -> `160 mA` nom CC charger gated by `PWR_3V3_PG`), `SC1/SC2` (`2× VINATech VEC3R0335QG` `3.3 F 3.0 V` laid flat horizontally -> `1.65 F, 6.0 V, 210 mΩ` bank) balanced by `R60/R61` (`22 kΩ 1%`) + `DZ1/DZ2` (`BZT52C2V7WS` `2.7 V` clamps), and `U11` (`TPS2116DRLR` priority mux w/ `R55/R56/R62` `376 mV` hysteresis -> `+5V`).
   - **06_LED_POWER_DATA:** `U8` (`TPS2553DBVR`, `R36 = 22.0 kΩ -> 1.09 A` nom for `+5V_LED` + `220 µF` `C38`), `U9` (`TPS2553DBVR`, `R38 = 47.0 kΩ -> 0.51 A` nom for `+5V_AUX` + `220 µF` `C51`), `U7` (`SN74AHCT1G125DBVR` powered from `+5V_LED`) + `J_LED`.
   - **07_PERIPHERALS:** `J_TOUCH` (**JST GH 1.25 mm 5-pin locking thumb-latch header `SM05B-GHS-TB`** + `C46 100 nF` + `R51–R53 100 kΩ` fail-safe pull-downs), `J_TFT` (`+ JP_BLK`), `J_SD_SPI` (MISO/CS pull-ups + `100 nF`), `J_I2C` (`4.7 kΩ` pull-ups), `J_I2S` (`+5V_AUX`, `100 kΩ` `SD_MODE` PD), `J_BUZZER` (`AO3400A` low-side + `1N4148WS` + `3.3 kΩ` piezo bleed).
   - **08_DEBUG_EXPANSION:** `J_UART` (`3.3 V` UART0 recovery), `J_EXP` (`1x10` safe expansion), and `13` bare copper test pads (`TP_*`, including `TP_5V_BST`, `TP_SCAP`, `TP_SC_MID`).
2. **Separate Capacitive Touch Panel PCB (`deskflow-touch-panel` — 1 KiCad Sheet, 25 schematic components, 29 PCB footprints):**
   - **3 Independent Touch Channels:** `U_TOUCH1` (`TOUCH_PREV`), `U_TOUCH2` (`TOUCH_PLAY`), `U_TOUCH3` (`TOUCH_NEXT`), built with `TTP223-BA6` (`SOT-23-6`, LCSC `C80757`) running at clean `3.3 V` (`+3V3`).
   - **Mode Configuration:** `TOG = GND` (Direct / Momentary) and `AHLB = GND` (**Active-HIGH** on touch, `0 V` idle).
   - **Fail-Safe Unplugged Protection:** `R51–R53` (`100 kΩ` pull-downs) on the Main PCB hold `GPIO4/5/6` safely at `0 V` (unpressed idle) even if the 5-pin JST GH harness is unplugged or damaged during servicing.
   - **Interconnect:** Matches `J_TOUCH` <-> `JT1` (`SM05B-GHS-TB`) **pin-for-pin 1:1** (`1:+3V3, 2:GND, 3:TOUCH_PREV, 4:TOUCH_PLAY, 5:TOUCH_NEXT`) for a straight non-crossover `15–25 cm` JST GH cable assembly.

---

## 2. Firmware Alignment (`DESKFLOW_TOUCH_PANEL_TTP223`)

- Classic/DevKit builds (`DESKFLOW_TOUCH_PANEL_TTP223 = 0` default in `firmware-esp32/deskflow_s3/s3_hardware_config.h`) retain `INPUT_PULLUP` Active-LOW mechanical button polarity for backwards compatibility.
- Building for the Rev 2.0 custom hardware PCB sets `-DDESKFLOW_TOUCH_PANEL_TTP223=1` (or `1` in `s3_hardware_config.h`), configuring `BTN_PLAY (GPIO4)`, `BTN_NEXT (GPIO5)`, and `BTN_PREV (GPIO6)` with `INPUT_PULLDOWN` and inverting the raw `HIGH = pressed` logic inside `deskflow_s3.ino`.

---

## 3. Core Electrical Protection & Power Path Notes (Preserved from Stage 3)

- **USB-C Current Detection (`U5 LM393DR` + `Q_N2`):** `R7/R8` (`82 kΩ / 20 kΩ`) set `VREF ≈ 0.647 V` inside the USB-C `0.5 A` (`<= 0.61 V`) to `1.5 A` (`>= 0.70 V`) threshold window, enforcing `100 mA` cold start -> `500 mA` default USB -> `1.41 A` native USB-C without blocking boot or exceeding `BQ24072 EN1` `3.3 V` pull-up limits.
- **Bidirectional Reverse-Polarity Guard (`Q_REV AO3401A` + `Q_N1` + `D_REV`):** Protects `J_BATT` against reversed cells both standalone and with USB connected.
- **Sequenced Rails (`PWR_3V3_PG`):** `TPS63020` (`3.300 V`) powers `ESP32-S3` across full single-cell discharge (`3.0–4.2 V`) and gates `TPS61088` (`5.074 V`) + `U9` (`+5V_AUX` `0.51 A` limit); `GPIO47` gates `U8` (`+5V_LED` `1.09 A` limit + back-power-safe `SN74AHCT1G125` level shifter `U7`).
- **Reserved GPIOs:** `IO35/36/37` (internal Octal PSRAM), `IO3/45/46` (boot/VDD_SPI strapping), and `IO19/20` (dedicated native USB) remain strictly isolated; `TOUCH_INT` uses `GPIO42` (`GPIO38` exposed cleanly on `J_EXP` only).
