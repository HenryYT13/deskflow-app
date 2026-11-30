# DeskFlow Capacitive Touch Panel — Engineering & Sensing Design (`deskflow-touch-panel`)

- **Board File:** [deskflow-touch-panel.kicad_pcb](../../deskflow-touch-panel/deskflow-touch-panel.kicad_pcb)
- **Schematic:** [deskflow-touch-panel.kicad_sch](../../deskflow-touch-panel/deskflow-touch-panel.kicad_sch) ([PDF](../../deskflow-touch-panel/DeskFlow_Touch_Panel_Schematic.pdf))
- **Dimensions:** `84.0 × 33.0 mm`, **2-Layer `1.0 mm` FR-4 (`1 oz` Cu)** — thinner `1.0 mm` substrate reduces backside capacitance slightly and allows compact flush mounting behind a `1–2 mm` solid plastic bezel
- **Visual Previews (2D):** [Top Sensing Side](../../deskflow-touch-panel/renders/touch_panel_top.png) | [Bottom Electronics Side](../../deskflow-touch-panel/renders/touch_panel_bottom.png) | [Composite](../../deskflow-touch-panel/renders/touch_panel_composite.png)
- **Visual Previews (3D):** [Top 3D](../../deskflow-touch-panel/renders/touch_3d_top.png) | [Bottom 3D](../../deskflow-touch-panel/renders/touch_3d_bottom.png) | [Isometric 3D](../../deskflow-touch-panel/renders/touch_3d_angled.png) | [Combined 2-Board Assembly](renders/combined_assembly_3d.png)

---

## 1. Through-Plastic (`1–2 mm` ABS/PC) Capacitive Sensing Architecture

1. **Three Dedicated `TTP223-BA6` ICs (`U_TOUCH1..3`, SOT-23-6, LCSC `C80757`):**
   - Each key (`E1 = PREV`, `E2 = PLAY`, `E3 = NEXT`) has its own independent IC rather than a shared scan matrix, eliminating channel-to-channel crosstalk and keeping trace runs `<= 5 mm`.
   - Configured for **Direct Momentary Active-HIGH** (`TOG` pin 6 = `GND`, `AHLB` pin 4 = `GND`, `3.3 V` push-pull output idle `LOW`, press `HIGH`).
   - Operating voltage (`+3V3`) draws `< 10 µA` total idle quiescent current across all 3 channels.

2. **Electrode Geometry (`E1`, `E2`, `E3`) & Strict Anti-Ground Keepout:**
   - Copper pads on `F.Cu` (mounted flat against the **inside wall of the plastic front enclosure**, no metal fasteners passing near the face): **`14.0 × 14.0 mm` rounded (`R = 2.0 mm` corner radius)** on a **`22.0 mm` horizontal pitch** (`X = 20.0, 42.0, 64.0 mm`, `Y = 12.0 mm`) — comfortably sized for a human fingertip (`~10–14 mm`).
   - **Zero Back-Side Ground Under Electrodes:** All control electronics (`U_TOUCH1..3`, `CT1–CT7`, `RT1–RT6`, `JT1`) are consolidated onto the bottom strip (`Y = 21.5..33.0 mm`, `B.Cu`), while the **entire upper sensing band (`Y = 0.0..21.2 mm`) carries ZERO `B.Cu` copper pour and ZERO crossing traces**, plus a **`2.0 mm` perimeter keepout** around every `14 × 14 mm` pad! This maximizes electric-field projection forward through the `1–2 mm` ABS/PC overlay instead of shunting to PCB ground.

3. **ESD / RF Damping & Field Sensitivity Tuning (`Cs`):**
   - `RT1–RT3` (`220 Ω 1%` `0603`) sit right between `E1..E3` and `TTP223` pin 3 (`I`) to absorb ESD zaps and RF edges through the overlay.
   - `CT4–CT6` (`0603` pads wired `I <-> GND`) are marked **`DNP` (Do Not Populate)** at factory build for **maximum sensitivity through `1.5–2.0 mm` ABS/PC plastic**. If field testing through thinner plastic (`<= 1.0 mm`) produces overly hair-trigger touches, solder `5 pF`–`22 pF` NPO/C0G capacitors onto `CT4–CT6` (up to `50 pF` max per datasheet).
   - `RT4–RT6` (`100 Ω 1%`) damp edges on `Q -> JT1`; `CT1–CT3` (`100 nF`) bypass each IC locally alongside `CT7` (`10 µF`) at `JT1`.

4. **Mechanical Mounting & Calibration Guidance:**
   - Mount flush against the enclosure inner face using `4× M3` standoffs (`H1–H4` at `(4, 7), (80, 7), (4, 25.5), (80, 25.5)` — note non-metallic **nylon standoffs/screws** recommended or `3M VHB` tape around the perimeter so grounded metal screws do not load corners) + thin `<= 0.13 mm` `3M 467MP` adhesive around the pad perimeter if zero air-gap is desired.
   - Eliminate air gaps between `F.Cu` solder mask and plastic interior (air `εr ≈ 1.0` sharply degrades sensitivity compared to direct plastic contact `εr ≈ 2.8–3.2`).
   - **Auto-Calibration Rule:** At power-on, keep fingers clear of the front overlay for **`~0.5 s`** so `TTP223` samples the idle baseline capacitance cleanly. (TTP223 also re-calibrates automatically after `~4 s` idle / `~16 s` continuous hold).
