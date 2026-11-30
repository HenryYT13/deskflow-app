# DeskFlow Controller Rev 2.1 — Updated Power Budget & Rail Constraints

All values below are **[CALCULATED]** from component datasheets and schematic net assignments (`deskflow_s3.ino` firmware profile). None have been measured on fabricated Rev 2.1 hardware yet (**[NOT TESTED]**).

---

## 1. System Rail Partitioning

1. **`+5V_IP5306` (`5.0–5.15 V` typ, `IP5306` `2.1 A` cont / `2.4 A` peak):**
   - Feeds high-surge peripherals **directly without supercap buffering**: `J_LED` (`24× WS2812B`), `MOD_AUDIO` (`MAX98357A`), `MOD_BUCK1`, and `U_SC_LDO` (`1S2P` charger).
2. **`+3V3_BUCK` (`3.30 V`, `MOD_BUCK1`):**
   - Feeds `U_MUX` (`TPS2116DRLR` `VIN1`). Must be verified `>= 1.5 A` continuous @ `<= 40 mVpp` ripple (**`Mini-360` thermal limit `~1.0–1.5 A` must be bench-verified; prefer synchronous `>= 2 A` buck if continuous current exceeds `1.0 A`**).
3. **`+3V3_SCAP` (`3.39 V`, `U_SC_BST` `TPS61023DRLR`):**
   - Feeds `U_MUX` (`VIN2`) from `1S2P` `V_SCAP`. Supplies backup power automatically whenever `+5V_IP5306 < 4.08 V` (or `0 V`).
4. **`+3V3_MCU` -> `+3V3_PERIPH` (`JP_SINGLE_BUCK 1-2` DEFAULT Single-Buck):**
   - Powers `ESP32-S3-N16R8`, Active-LOW `J_BUZZER`, `3× MOD_TTP`, ST7789 `J_TFT`, `3.3 V` `MOD_SD`, and `J_EXP` on **one common backed-up domain**.

---

## 2. Current Draw & Power Breakdown

| Load / Rail Item | Idle (`mA`) | Typical (`mA`) | Peak Burst (`mA`) | Source Rail |
|---|---|---|---|---|
| **ESP32-S3-N16R8** (CPU + Wi-Fi TX `355 mA` max) | `~45 mA` | `~140 mA` | **`355–420 mA`** | `+3V3_MCU` |
| **ST7789 240×320 TFT + Backlight** (`3.3 V`) | `~15 mA` | `~65 mA` | **`120 mA`** | `+3V3_PERIPH` |
| **MicroSD Card** (`SD` SPI read/write bursts) | `< 1 mA` | `~20 mA` | **`100 mA`** | `+3V3_PERIPH` |
| **3× TTP223 Touch + Buzzer (`+3V3_MCU`) + Pull-ups** | `~2 mA` | `~5 mA` | **`25 mA`** | `+3V3_MCU` |
| **Subtotal `3.3 V` Backed-Up Domain** | **`~62 mA`** | **`~230 mA`** | **`595 mA`** (Shed Target `<120 mA`) | `+3V3_MCU/PERIPH` |
| **24× WS2812B LED Ring (`J_LED`)** *(FW `<=60%` req.)* | `~24 mA` | `~250 mA` | **`850–1,440 mA`** *(Clamp in FW!)* | `+5V_IP5306` |
| **MAX98357A (`MOD_AUDIO`)** (`4 Ω 3 W` chime) | `< 1 mA` | `~180 mA` | **`650–800 mA`** | `+5V_IP5306` |
| **1S2P Charger (`U_SC_LDO`)** (`66 Ω` limit + `5k` bleed) | `~0.6 mA` | `~5–20 mA` | **`42 mA`** (`0 V` bank) | `+5V_IP5306` |
| **Estimated `+5V_IP5306` Load** (`MOD_BUCK1` @ ~88% eff) | **`~75 mA`** | **`~610 mA`** | **`~1.85–2.1 A`** *(w/ FW cap)* | `IP5306 VOUT` |

---

## 3. Critical Bottleneck Warnings [CALCULATED]

1. **`IP5306` (`2.1 A` cont / `2.4 A` peak) & Battery `JST-PH` (`2.0 A`) Limit:**
   - Simultaneous `100%` all-white WS2812B (`~1.44 A`), `MAX98357A` max chime (`~0.8 A`), AND `Wi-Fi TX + TFT + SD` (`~0.45 A` on `5 V`) reaches **`~2.69 A`**, exceeding `IP5306` (`2.4 A` peak) and pulling `~3.8–4.0 A` from the Li-ion battery (at `3.5 V` / `88%` eff) — far above **`JST-PH` (`2.0 A`)** and `RXEF250` hold ratings (`1.80–2.03 A @ 40–50°C`)!
   - **Mandatory Firmware Mitigation:** Enforce WS2812B global brightness ceiling (`<= 60–70%` white, `<= 0.85 A`), duck/pause LEDs during chime playback, OR require external USB-C `5 V >= 2.5 A` while also evaluating **`JST-XH` (`3.0 A`)** for `J_BATT` before PCB freeze.
2. **`IP5306` 32 s Light-Load Shutoff (`45–50 mA`):**
   - Typical `3.3 V` active idle (`~62–230 mA`) keeps `IP5306` awake (`~75–180 mA` on `5 V`), **unless** deep-sleep is added without wake pulses. Any accidental `IP5306` light-load shutoff is safely caught by `1S2P` `~57–83 s` idle hold-up (`PWR_FAIL_N` triggers graceful save).
3. **`Mini-360` (`MOD_BUCK1`) Thermal Ceiling:**
   - Non-heatsinked `Mini-360` (`MP2307`) modules typically tolerate **`~1.0–1.5 A`** continuously. At `230–595 mA` (`3.3 V`), it remains comfortably within thermal limits (`< 0.6 A`).
