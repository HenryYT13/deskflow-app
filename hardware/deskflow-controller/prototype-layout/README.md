# DeskFlow Rev 2.1 Option A — Mechanical PCB Prototype

This directory contains a **visual/mechanical KiCad prototype only**. It is intentionally isolated from historical Rev 2.0/2.1 boards and contains no schematic, copper routing, fills, Gerbers, drills, BOM, CPL, or manufacturing output.

## Open and regenerate

- Open `deskflow-controller-option-a-prototype.kicad_pcb` in KiCad PCB Editor.
- Regenerate the board and inspection SVGs with `python3 generate_prototype_layout.py`.

The board is an unrouted `118 × 88 mm` rectangle with four Ø3.2 mm M3 mounting holes. It provides visual placement only for an ESP32-S3 module, USB-C location, TFT/touch/LED/audio/debug connectors, and dashed module zones.

## Provisional mechanical assumptions

| Item | Placeholder envelope / placement | Assumption status |
|---|---|---|
| Charging / power-path module | `34 × 22 mm`, x=18–52, y=10–32 | Estimated envelope only; no terminal, hole, height or pinout is asserted. |
| LM2596S module | `46 × 25 mm`, x=18–64, y=40–65 | Estimated envelope only; no terminal, hole, height or pinout is asserted. |
| MicroSD module | `19 × 18 mm`, x=69–88, y=39–57 | Estimated envelope only. |
| I2S audio module | `19 × 18 mm`, x=69–88, y=61–79 | Estimated envelope only. |
| USB-C | `10 × 9.2 mm` visual envelope at x≈10, y≈8 | Port strategy is unresolved; it may be a single combined port or a dedicated debug port. |
| ESP32-S3-WROOM-1 | `18 × 25.5 mm` visual module at x=96, y=19 | Historical module geometry; verify actual module before a real PCB. |
| Antenna area | x=80–118, y=0–8 silkscreen warning | Visual reservation only; final keepout must use the verified module data sheet. |

## Fixed inspection interfaces

- `J_TOUCH1` is a **female 1×5 2.54 mm** socket at x=92, y=60. Intended order: `3V3, GND, PREV (GPIO6), PLAY (GPIO4), NEXT (GPIO5)`.
- The separate touch panel is expected to carry the mating **male 1×5 2.54 mm** header. It is not part of this main-board prototype.
- `J_TFT1` is an 8-pin visual socket; `J_LED1`, `J_BUZ1`, `J_UART1`, and `J_I2C1` are visual connector placements, not electrically assigned footprints.

## Visual review checklist

1. Is `118 × 88 mm` acceptable for the enclosure and display arrangement?
2. Are the USB-C, charging-module and LM2596S zones accessible for cables, adjustment and replacement?
3. Is the ESP32 antenna end clear of enclosure metal, module zones and wiring?
4. Are the TFT, touch-panel, LED/audio and debug connectors reachable in the intended assembly order?
5. Are the M3 mounting holes compatible with the enclosure and module mounting hardware?
6. Does the selected board need a separate charging USB-C port after the physical charger module is inspected?

## Non-manufacturing status

The board intentionally has zero tracks, vias, copper zones, electrical nets, and ratline-derived connectivity. It is not electrically validated and must never be sent to fabrication. Replace each dashed provisional zone with measured mounting data only after the user approves the visual placement and the Stage 2 gate is opened.
