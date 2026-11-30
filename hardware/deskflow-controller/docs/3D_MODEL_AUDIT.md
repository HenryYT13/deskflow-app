# DeskFlow Rev 2.0 — PCB 3D Model & Footprint Audit Report

- **Main Controller PCB:** [deskflow-controller-main.kicad_pcb](../deskflow-controller-main.kicad_pcb) (`108.0 × 86.0 × 1.6 mm`, `31` unique `.wrl` + `.step` pairs in `../3dmodels/`)
- **Touch Panel PCB:** [deskflow-touch-panel.kicad_pcb](../../deskflow-touch-panel/deskflow-touch-panel.kicad_pcb) (`84.0 × 33.0 × 1.0 mm`, `5` unique `.wrl` + `.step` pairs in `../../deskflow-touch-panel/3dmodels/`)
- **Self-Contained Libraries:** All `.kicad_pcb` footprints reference `${KIPRJMOD}/3dmodels/<Model>.wrl` with `(offset (xyz 0 0 0))` `(scale (xyz 1 1 1))` `(rotate (xyz 0 0 0))` — no external system KiCad 3D environment variables required.

---

## 1. Unit Convention & Format Verification (KiCad 8/9 Compatibility)

| Format | Schema / Standard | Unit Scale Used | Verification |
|---|---|---|---|
| **VRML (`.wrl`)** | `#VRML V2.0 utf8` | **`1 VRML unit = 2.54 mm` (`0.1 inch`)** | Matches KiCad native VRML importer so `(scale (xyz 1 1 1))` renders exact `1:1` mechanical geometry |
| **STEP (`.step`)** | `ISO-10303-21` AP214 (`AUTOMOTIVE_DESIGN`) | **`1.0 mm` (`SI_UNIT(.MILLI.,.METRE.)`)** | Companion solid B-Rep hulls (`CLOSED_SHELL` / `MANIFOLD_SOLID_BREP`) for MCAD / Fusion 360 / FreeCAD enclosure checks |

---

## 2. Footprint & Datasheet Audit Fixes Performed

| Reference(s) | Issue Found in Rev 2.0 Audit | Verified Correction Applied |
|---|---|---|
| `SW1, SW2` | Schematic/BOM listed `MPN = PTS820` (`4`-pin `3.9×2.9 mm`) on a `2`-pad `SW_SPST_B3U-1000P` footprint | Reconciled MPN/BOM/3D model to **Omron `B3U-1000P`** (`3.00 × 2.50 × 1.60 mm` 2-pad SMD tactile switch) |
| `J_BATT` | Older body width estimate in footprint metadata | Audited to **JST `B2B-XH-A`** datasheet (`7.40 × 5.75 × 7.00 mm`, `2.50 mm` pitch) |
| `U11` (`TPS2116DRLR`) | New power-mux IC added in 5V hold-up revision | Created exact TI `DRL0008A` **`SOT-583`** footprint (`2.10 × 1.20 × 0.60 mm`, `0.50 mm` pitch, `8 × 0.30 × 0.67 mm` pads) + 3D model |
| `SC1, SC2` (`VEC3R0335QG`) | Vertical radial installation (`20.0 mm` tall) would exceed enclosure Z envelope | Audited **`Ø8.0 × 20.0 mm`** (`3.50 mm` pitch) cell laid **horizontally flat (`CP_Radial_D8.0mm_P3.50mm_Horizontal`)** -> `8.50 mm` max height (`< 11.0 mm` header envelope) |
| `U4` (`TPS61088RHLR`) | Verified TI `RHL0020A` `VQFN-20` pad pitch & EPAD | Confirmed `3.50 × 4.50 × 0.90 mm`, `0.50 mm` pitch, `5` pins/side, `2.0 × 3.0 mm` EPAD matches datasheet |
| `L1, J_USB, C38/C51` | Height / body envelope audit | Verified `WPN4020H1R5MT` (`4.00 × 4.00 × 2.00 mm`), `TYPE-C-31-M-12` (`8.94 × 7.30 × 3.25 mm` w/ tails), `220 µF 16V` (`6.6 × 6.6 × 7.70 mm`) |

---

## 3. Complete Inventory of Assigned 3D Models & Component Heights

### Board 1 — Main Controller (`deskflow-controller-main`, `31` Unique 3D Model Pairs)

| Model Name | Assigned Components | Envelope (`L × W × H`, `mm`) | Key Visual & Mechanical Details |
|---|---|---|---|
| `ESP32-S3-WROOM-1` | `U1` (`1`) | `18.0 × 25.5 × 3.10` | `0.8 mm` green carrier, castellated gold pads, `Al` RF shield can, gold PCB meander antenna over keepout |
| `CP_Radial_D8.0mm_P3.50mm_Horizontal` | `SC1, SC2` (`2`) | `20.0 × Ø8.0 × 8.50` | Blue-sleeved horizontal supercap cylinder, `Al` end caps, `-` stripe on Pin 2, bent THT wire leads |
| `CP_Elec_6.3x7.7` | `C38, C51` (`2`) | `6.60 × 6.60 × 7.70` | Molded base + aluminum radial can + black cathode polarity half-crescent on top |
| `USB_C_Receptacle_HRO_TYPE-C-31-M-12` | `J_USB` (`1`) | `8.94 × 7.30 × 3.25` | Steel mid-mount shell, recessed port cavity, center tongue, rear SMT tails |
| `JST_GH_SM05B-GHS-TB_1x05-1MP_P1.25mm_Horizontal` | `J_TOUCH` (`1`) | `8.75 × 4.25 × 4.05` | Cream PBT housing, thumb-latch cavity (`5P`, `1.25 mm` pitch), metal mounting tabs |
| `JST_XH_B2B-XH-A_1x02_P2.50mm_Vertical` | `J_BATT` (`1`) | `7.40 × 5.75 × 7.00` | Cream vertical shrouded JST-XH header + `0.64 mm` brass pins |
| `PinHeader_1x02..1x10_P2.54mm_Vertical` | `J_LED, J_TFT, J_SD_SPI, J_I2C, J_I2S, J_BUZZER, J_UART, J_EXP` (`8`) | `(N×2.54) × 2.54 × 11.00` | `2.54 mm` black insulator block + `0.64 mm` gold square posts (`11.00 mm` tallest part on board) |
| `L_6.3x6.3_H3` / `L_4020` | `L2` (`1`) / `L1` (`1`) | `6.6×6.6×3.00` / `4.0×4.0×2.00` | Molded ferrite shielded inductors + silver end terminals |
| `VQFN-20 / VSON-14 / VQFN-16` | `U4, U3, U2` (`3`) | `3.5×4.5` / `3×4` / `3×3 × 0.90` | QFN/SON epoxy body + Pin 1 dot (`2×2` / `3×3` thermal vias underneath) |
| `SOIC-8 / SOT-23-6 / SOT-23-5 / SOT-583 / SOT-23` | `U5..U11, Q2, Q_REV, Q_N1..2` (`11`) | `0.60–1.75 mm H` | Gull-wing / leadframe silver pins, Pin 1 chamfer/dot |
| `SW_SPST_B3U-1000P` | `SW1, SW2` (`2`) | `3.00 × 2.50 × 1.60` | Metallic steel housing + ivory round actuator plunger |
| `D_SMA / D_SOD-323 / Fuse_1206` | `D2, DZ1..2, D1, D_REV, F_BAT` (`6`) | `0.95–2.30 mm H` | Polarity cathode stripe (`D_SMA`/`D_SOD-323`) & gold fuse band |
| `C_1206 / C_0805 / C_0603 / R_0603 / LED_0603` | Passives & status LEDs (`99` placed) | `0.55–1.75 mm H` | Ceramic tan MLCCs, dark resistor top films, amber/green LED lenses (`TestPoint` + `SolderJumper` & `H1–H4` have `0 mm` copper height intentionally) |

### Board 2 — Capacitive Touch Panel (`deskflow-touch-panel`, `5` Unique 3D Model Pairs)

- **Tallest Component:** `JT1` (`JST_GH_SM05B-GHS-TB`, **`4.05 mm`**) mounted on **`B.Cu`** (rear electronics side), leaving **`F.Cu`** (`E1–E3` `14×14 mm` copper pads) completely flat (`0.00 mm` protrusion) against the inner plastic enclosure wall.
- **Other Models (`B.Cu`):** `U_TOUCH1..3` (`SOT-23-6`, `1.25 mm`), `CT7` (`C_0805`, `1.35 mm`), `CT1..CT6` (`C_0603`, `0.90 mm`, `CT4–CT6` DNP pads), `RT1..RT6` (`R_0603`, `0.55 mm`).

---

## 4. Updated 3D Renders & Mechanical Envelope Summary

- **Main Controller 3D Views:** [Top 3D](renders/main_3d_top.png) | [Bottom 3D](renders/main_3d_bottom.png) | [Isometric 3D](renders/main_3d_angled.png)
- **Touch Panel 3D Views:** [Top 3D](../../deskflow-touch-panel/renders/touch_3d_top.png) | [Bottom 3D](../../deskflow-touch-panel/renders/touch_3d_bottom.png) | [Isometric 3D](../../deskflow-touch-panel/renders/touch_3d_angled.png)
- **Combined 2-Board Mechanical Assembly:** [Combined 3D Assembly (1.5 mm Bezel + JST-GH Harness + Supercaps)](renders/combined_assembly_3d.png)
- **Verified Collision Status:** Custom 3D courtyard/body intersection check reported **`0` body-to-body overlaps** on both `deskflow-controller-main` and `deskflow-touch-panel` (`body_collisions: []`).
