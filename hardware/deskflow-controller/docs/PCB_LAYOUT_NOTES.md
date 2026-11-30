# DeskFlow Main Controller PCB — Layout & Routing Notes (`deskflow-controller-main`)

- **Board File:** [deskflow-controller-main.kicad_pcb](../deskflow-controller-main.kicad_pcb)
- **Dimensions:** `108.0 × 86.0 mm` (`2.0 mm` corner radii, `4× M3` mounting holes `H1–H4` at `(4,4), (104,4), (4,82), (104,82)`)
- **Stackup:** **2-Layer `1.6 mm` FR-4 (`1 oz / 35 µm` Cu)** — chosen over 4-layer to keep JLCPCB prototype cost low while achieving `0` unrouted nets and continuous bottom-layer ground return through functional zoning
- **Visual Previews (2D):** [Top View](renders/main_controller_top.png) | [Bottom View](renders/main_controller_bottom.png) | [Composite](renders/main_controller_composite.png)
- **Visual Previews (3D):** [Top 3D](renders/main_3d_top.png) | [Bottom 3D](renders/main_3d_bottom.png) | [Isometric 3D](renders/main_3d_angled.png) | [Combined Assembly](renders/combined_assembly_3d.png)

---

## 1. Functional Floorplan & Noise Isolation Zones

1. **Zone 1 — ESP32-S3 RF & Antenna Keepout (`Top Center`, `X = 50.0, Y = 12.75`):**
   - `ESP32-S3-WROOM-1-N16R8` (`U1`) protrudes its PCB antenna cleanly into the top edge keepout box (`KO_ESP32_ANTENNA`: `X = 38.5..61.5 mm`, `Y = 0.0..7.2 mm`) enforcing **zero tracks, zero vias, zero F.Cu/B.Cu copper pour** directly underneath the radiator.
   - Bulk + HF decoupling (`C1 22 µF`, `C2 10 µF`, `C3 100 nF`) sits directly beside `U1` Pin 2 (`3V3`).
2. **Zone 2 — Touch Panel Interconnect & UART Recovery (`Top Left`, far from 5 V boost):**
   - `J_TOUCH` (`SM05B-GHS-TB`, `X = 20.0, Y = 4.0`) faces the top edge with `C46 (100 nF)` + `R51–R53 (100 kΩ)` pull-downs adjacent, isolating `3.3 V` capacitive touch inputs from `TPS61088` switching noise (`SW` node > `30 mm` away).
3. **Zone 3 — USB-C, ESD, & Hardware CC Guard (`Left Edge`, `X = 4.0, Y = 34.0`):**
   - `TYPE-C-31-M-12` (`J_USB`) is flush at `X = 0.5 mm`, immediately flanked by `D2` (`SMAJ5.0A`), `U6` (`USBLC6-2SC6`), `22 Ω` series resistors (`R5/R6`), `5.1 kΩ` `Rd` resistors (`R3/R4`), and `LM393DR` (`U5`).
4. **Zone 4 — Battery Input, Reverse Guard & BQ24072 Charger (`Bottom Left`):**
   - `J_BATT` (`JST-XH 2P`) -> `Q_REV` (`AO3401A`) + `Q_N1` -> `F_BAT` (`4 A`) -> `BQ24072` (`U2`) + `VBAT_ADC` (`R24/R25`).
5. **Zone 5 — 3.3 V Buck-Boost (`Center Left`) & Zone 6 — 5.0 V Boost, Hold-Up Supercaps & Limiters (`Center & Bottom Right`):**
   - `U3` (`TPS63020`, `L1 1.5 µH`) sits near `U1` (`+3V3`) with short input/output ceramic loops (`C18–C23`).
   - `U4` (`TPS61088`, `L2 1.5 µH`, `C30–C33`) outputs isolated `+5V_BOOST` into `U10` (`TPS2553` `160 mA` CC supercap charger) and `U11` (`TPS2116DRLR` `2.5 A` priority mux -> `+5V` -> `U8 +5V_LED` / `U9 +5V_AUX` + `C38/C51 220 µF`).
   - `SC1, SC2` (`2× VEC3R0335QG` `3.3 F 3.0 V`) lie horizontally along the front bottom edge (`X = 49..96, Y = 74..82 mm`, `8.50 mm` max Z height) alongside `R60/R61` & `DZ1/DZ2` balancers, cleanly clearing `J_LED` and `J_BUZZER`.
6. **Zone 7 — Right-Edge Modular Headers:**
   - `J_EXP` (top right horizontal), `J_I2C`, `J_TFT` (`+ JP_BLK`), `J_SD_SPI`, `J_I2S` (w/ `C51 220 µF`), `J_BUZZER` (`Q2 + D1 + R50`).

---

## 2. Track Widths, Thermal Vias & Grounding Discipline

- **Net Class Track Widths (`1 oz` External Copper):**
  - High-current power nets (`VSYS`, `VBAT`, `VBAT_RAW`, `V_SCAP`, `+5V_LED`): `0.70 mm` (`0.65 mm` `+5V` / `+5V_BOOST`, `0.60 mm` `VBUS`, `0.45 mm` `+5V_AUX`, `0.35 mm` `+3V3` main bus, with `0.50 mm` boost switch node and `0.18–0.22 mm` short radial fanout necks right at `0.50 mm`-pitch QFN / SOT-583 pads).
  - Differential native USB (`USB_DP_MCU`, `USB_DM_MCU`): `0.30 mm`.
  - Signals (SPI, I2S, I2C, GPIO, Touch): `0.25 mm` (`0.18 mm` minimum QFN/SOT-583 neck).
- **Exposed Pad Thermal & Ground Via Stitching:**
  - `U1` (`ESP32-S3` center EPAD): `3 × 3 = 9` `0.60 / 0.30 mm` `GND` vias.
  - `U2` (`BQ24072`), `U3` (`TPS63020`), `U4` (`TPS61088`) center thermal EPADs: `2 × 2 = 4` `0.60 / 0.30 mm` vias each, plus short inward `F.Cu` ties from perimeter QFN `GND` pins directly to each EPAD.
- **Solid Reference Plane:**
  - `B.Cu` carries a continuous solid `GND` polygon pour across the entire board (strictly carved outside `KO_ESP32_ANTENNA`), stitched to every `GND` pad via `0.60 / 0.30 mm` vias (`0` disconnected islands).
