# DeskFlow Controller Rev 2.1 — Schematic ERC & Validation Report

**Validated Target:** [`hardware/deskflow-controller/deskflow-controller.kicad_pro`](../deskflow-controller.kicad_pro) (`8` hierarchical sheets)  
**Generator & Script Checker:** [`build_deskflow_rev21_sch.py`](../scripts/build_deskflow_rev21_sch.py)  
**Host Environment Limitation:** `kicad-cli` and `arduino-cli` are **NOT installed** on this Linux container. Native KiCad 7/8/9 GUI ERC and `arduino-cli` sketch compilation **MUST** be executed locally prior to PCB layout and fabrication.

---

## 1. Automated Custom Structural ERC Results (`run_strict_erc`)

- **Total Hierarchical Sheets:** `8` (`00_ROOT` + `01_MCU` through `07_MODULES_EXP`)
- **Components Instantiated:** `113` total (`87` JLCPCB SMT + `20` external/manual + `6` copper-only solder jumpers)
- **Structural ERC Errors:** **`0`**
- **Unconnected / Floating Pins:** **`0`** (unused ESP32-S3 strapping / Octal PSRAM `GPIO35–37` explicitly marked with `no_connect`)
- **Undriven Power Rails:** **`0`**
- **Verified Driven Power Rails (`10`):**
  `+5V_USB`, `VBAT_CONN`, `VBAT_IP5306`, `+5V_IP5306`, `+3V3_BUCK`, `V_SCAP`, `+3V3_SCAP`, `+3V3_MCU`, `+3V3_PERIPH`, `GND`
- **Direct Pin Collisions / Wire Errors:** **`0`** (confirmed across all 8 sheets and visually inspected on rendered PDF pages)

---

## 2. Preprocessor Firmware Macro Validation (`s3_hardware_config.h`)

Checked with `gcc -E -P -x c++` under both `DESKFLOW_CUSTOM_PCB_REV2_1=0` (legacy DevKitC-1 profile) and `DESKFLOW_CUSTOM_PCB_REV2_1=1` (Rev 2.1 PCB profile):
- Confirmed `#define PWR_FAIL_PIN 38` active cleanly when `DESKFLOW_CUSTOM_PCB_REV2_1 == 1` with zero GPIO conflicts (`TFT_BLK=2`, `TOUCH_PLAY=4`, `NEXT=5`, `PREV=6`, `LED=7`, `TFT_CS=10`, `MOSI=11`, `SCK=12`, `MISO=13`, `DC=14`, `RST=15`, `SD_CS=16`, `BUZZER=17`, `I2S_EN=18`, `USB=19/20`, `BCLK=21`, `LRCLK=40`, `DOUT=41`, `TOUCH_INT=42`).
- **Remaining Firmware Gap:** `deskflow_s3.ino` does **not** yet attach an ISR/poller to `PWR_FAIL_PIN`, does **not** automatically disable `WiFi`/backlight/audio on power-fail, and does **not** force `SD` unmount + `Preferences` (`NVS`) flush on supercap switchover.

---

## 3. Pre-PCB Validation Checklist (Required Locally Before Fab)

- [ ] Open `hardware/deskflow-controller/deskflow-controller.kicad_pro` in KiCad and run native **Electrical Rules Checker (`ERC`)** (`0` unresolved errors/warnings).
- [ ] Physically measure every `[PROVISIONAL]` module (`MOD_IP5306`, `MOD_BUCK1`, `MOD_AUDIO`, `MOD_SD`, `3× MOD_TTP`) and replace `DeskFlow_Provisional:*` footprints with exact verified footprints.
- [ ] Bench-test a `1S2P` (`2× 3.3 F / 3.0 V`) + `TPS61023` + `TPS2116` breadboard/eval prototype against `IP5306` plug/unplug (`1–50 ms` droop) and `PWR_FAIL_PIN` firmware shutdown handler.
