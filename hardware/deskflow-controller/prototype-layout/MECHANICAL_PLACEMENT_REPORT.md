# Option A Mechanical Prototype Placement Report

## Scope

This report covers only `deskflow-controller-option-a-prototype.kicad_pcb`. It is a visual/mechanical prototype with zero electrical nets, tracks, vias, and copper zones. It is not a routed PCB, not electrically reviewed, and not manufacturable.

## Board envelope

| Item | Value |
|---|---|
| Outline | `118 × 88 mm`, rectangular, 1.6 mm nominal board thickness metadata |
| Mounting | Four Ø3.2 mm M3 holes: `(5,12)`, `(113,12)`, `(5,82)`, `(113,82)` mm |
| ESP32 antenna visual reservation | `x=80–118`, `y=0–8` mm; final keepout must use verified module data |
| Routing | None; this is deliberate |

## Placement map

Coordinates use the KiCad board origin at the top-left corner. Dashed zones are mechanical placeholders only.

| Item | Coordinate / envelope | Review intent |
|---|---|---|
| USB-C `J_USB1` | Center `(10,8)`; visual `10 × 9.2 mm` | Check left-edge access. This may become one shared port or a debug-only port. |
| Charger / 5 V module zone | `x=18–52`, `y=10–32`; `34 × 22 mm` | Check cable/terminal access and whether this zone fits the real board. |
| ESP32-S3 `U1` | Center `(96,19)`; `18 × 25.5 mm` | Check antenna clearance and proximity to USB/display wiring. |
| LM2596S zone | `x=18–64`, `y=40–65`; `46 × 25 mm` | Check module height, trim-pot access, heat clearance and input/output routing room. |
| TFT `J_TFT1` | `(107,37)` through `(107,54.78)`; visual 1×8 socket | Check display cable direction and enclosure opening. |
| MicroSD zone | `x=69–88`, `y=39–57`; `19 × 18 mm` | Check SD card access after exact module selection. |
| Touch `J_TOUCH1` | `(92,60)` through `(92,70.16)`; female 1×5 2.54 mm | Check Dupont cable bend radius, access and strain relief. |
| Audio zone | `x=69–88`, `y=61–79`; `19 × 18 mm` | Check speaker lead exit and separation from touch/antenna. |
| LED `J_LED1` | `(14,70)` through `(14,75.08)`; 1×3 | Check high-current cable exit. |
| Buzzer `J_BUZ1` | `(26,70)` through `(26,75.08)`; 1×3 | Check buzzer/module clearance. |
| UART `J_UART1` | `(40,70)` through `(40,77.62)`; 1×4 | Check service-tool access. |
| I²C `J_I2C1` | `(54,70)` through `(54,77.62)`; 1×4 | Check expansion access. |

## Assumptions requiring replacement before real design

1. The charger and LM2596S envelopes are intentionally generous visual estimates, not evidence of actual dimensions, terminal order, mounting holes, or height.
2. USB-C is a visual placeholder. The one-port/two-port decision remains conditional on charger behavior.
3. The ESP32 module dimensions come from the historical project representation, but final RF keepout and module placement must use the confirmed module data sheet.
4. Header positions show accessibility only; they do not represent approved signal assignments, trace widths, cable current ratings, or pinout validation except for the documented touch logical order.
5. No display body or enclosure geometry is represented. The TFT connector location is only a cable-placement proxy.

## Visual review issues

- The left-side USB-C and charger zone may compete for the same enclosure cutout if the charger retains its own USB-C receptacle.
- The LM2596S zone consumes nearly half the board width. Confirm whether its terminal orientation and trim potentiometer are reachable from the desired enclosure face.
- The ESP32 antenna reservation narrows usable top-edge space; avoid placing the display cable, audio module or metal fasteners there.
- The SD/audio/touch cluster on the lower-right needs real module heights and cable paths before confirming it is serviceable.
- Dupont touch leads need a keyed visual convention (pin-1 marking plus wire colors) and strain relief because the requested connector is not mechanically keyed.
- Board dimensions are intentionally a review candidate, not a size recommendation. Reduce or increase only after the measured module envelopes and enclosure constraints are known.
