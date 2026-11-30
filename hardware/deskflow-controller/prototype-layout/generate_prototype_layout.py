#!/usr/bin/env python3
"""Generate the DeskFlow Rev 2.1 Option A mechanical-only KiCad prototype.

This intentionally generates no schematic, copper tracks, vias, zones, Gerbers,
drill files, BOM, or CPL.  All module outlines are visually prominent provisional
mechanical envelopes, not footprints approved for manufacture.
"""
from __future__ import annotations

from pathlib import Path


ROOT = Path(__file__).resolve().parent
PCB = ROOT / "deskflow-controller-option-a-prototype.kicad_pcb"
RENDERS = ROOT / "renders"
W, H = 118.0, 88.0


def rect(x: float, y: float, width: float, height: float, name: str, subtitle: str) -> list[str]:
    """Silkscreen-only provisional module envelope; deliberately has no pads."""
    return [
        f'  (gr_rect (start {x:.2f} {y:.2f}) (end {x+width:.2f} {y+height:.2f}) (stroke (width 0.35) (type dash)) (fill none) (layer "F.SilkS"))',
        f'  (gr_text "{name}" (at {x+width/2:.2f} {y+height/2-1:.2f}) (layer "F.SilkS") (effects (font (size 1.30 1.30) (thickness 0.23)) (justify)))',
        f'  (gr_text "{subtitle}" (at {x+width/2:.2f} {y+height/2+1.1:.2f}) (layer "F.SilkS") (effects (font (size 0.75 0.75) (thickness 0.14)) (justify)))',
        f'  (gr_text "PROTOTYPE / MEASURE BEFORE DESIGN" (at {x+width/2:.2f} {y+height-1.4:.2f}) (layer "F.SilkS") (effects (font (size 0.55 0.55) (thickness 0.10)) (justify)))',
    ]


def header(ref: str, value: str, x: float, y: float, pins: int, note: str) -> list[str]:
    lines = [
        f'  (footprint "Prototype:PinSocket_1x{pins}_P2.54mm" (layer "F.Cu")',
        f'    (at {x:.2f} {y:.2f})',
        f'    (property "Reference" "{ref}" (at 0 -2.0 0) (layer "F.SilkS") (effects (font (size 1 1) (thickness 0.15))))',
        f'    (property "Value" "{value}" (at 0 {pins*2.54/2+2:.2f} 0) (layer "F.SilkS") (effects (font (size 0.75 0.75) (thickness 0.12))))',
        f'    (fp_rect (start -1.45 -1.45) (end 1.45 {pins*2.54-1.05:.2f}) (stroke (width 0.25) (type default)) (fill none) (layer "F.SilkS"))',
        f'    (fp_text user "{note}" (at 2.5 {pins*2.54/2-0.3:.2f} 90) (layer "F.SilkS") (effects (font (size 0.55 0.55) (thickness 0.10))))',
    ]
    for pin in range(pins):
        shape = "rect" if pin == 0 else "circle"
        lines.append(f'    (pad "{pin+1}" thru_hole {shape} (at 0 {pin*2.54:.2f}) (size 1.8 1.8) (drill 1.0) (layers "*.Cu" "*.Mask"))')
    lines.append("  )")
    return lines


def esp32() -> list[str]:
    lines = [
        '  (footprint "RF_Module:ESP32-S3-WROOM-1" (layer "F.Cu")',
        '    (at 96.0 19.0)',
        '    (property "Reference" "U1" (at 0 15.2 0) (layer "F.SilkS") (effects (font (size 1 1) (thickness 0.15))))',
        '    (property "Value" "ESP32-S3-WROOM-1-N16R8" (at 0 16.8 0) (layer "F.SilkS") (effects (font (size 0.8 0.8) (thickness 0.12))))',
        '    (fp_rect (start -9 -12.75) (end 9 12.75) (stroke (width 0.3) (type default)) (fill none) (layer "F.SilkS"))',
        '    (fp_text user "RF MODULE — PLACEMENT ONLY" (at 0 0 90) (layer "F.SilkS") (effects (font (size 0.7 0.7) (thickness 0.11))))',
    ]
    for n in range(20):
        y = -10.8 + n * 1.14
        lines.append(f'    (pad "{n+1}" smd rect (at -8.75 {y:.2f}) (size 1.5 0.65) (layers "F.Cu" "F.Paste" "F.Mask"))')
        lines.append(f'    (pad "{40-n}" smd rect (at 8.75 {y:.2f}) (size 1.5 0.65) (layers "F.Cu" "F.Paste" "F.Mask"))')
    lines.append('    (model "${KIPRJMOD}/../3dmodels/ESP32-S3-WROOM-1.wrl" (offset (xyz 0 0 0)) (scale (xyz 1 1 1)) (rotate (xyz 0 0 0)))')
    lines.append("  )")
    return lines


def usb() -> list[str]:
    lines = [
        '  (footprint "Prototype:USB_C_PROVISIONAL" (layer "F.Cu")',
        '    (at 10.0 8.0)',
        '    (property "Reference" "J_USB1" (at 0 5.6 0) (layer "F.SilkS") (effects (font (size 1 1) (thickness 0.15))))',
        '    (property "Value" "USB-C COMBINED? [PROTOTYPE]" (at 0 7.0 0) (layer "F.SilkS") (effects (font (size 0.70 0.70) (thickness 0.12))))',
        '    (fp_rect (start -5 -4.6) (end 5 4.6) (stroke (width 0.3) (type dash)) (fill none) (layer "F.SilkS"))',
        '    (fp_text user "VERIFY: 1 PORT OR 2" (at 0 0) (layer "F.SilkS") (effects (font (size 0.65 0.65) (thickness 0.11))))',
    ]
    for pin in range(12):
        x = -3.85 + pin * 0.7
        lines.append(f'    (pad "{pin+1}" smd rect (at {x:.2f} -3.3) (size 0.35 1.0) (layers "F.Cu" "F.Paste" "F.Mask"))')
    lines.append("  )")
    return lines


def board() -> str:
    lines = [
        '(kicad_pcb (version 20240108) (generator "deskflow_option_a_mechanical_prototype")',
        '  (general (thickness 1.6))',
        '  (paper "A4")',
        '  (layers (0 "F.Cu" signal) (31 "B.Cu" signal) (36 "B.SilkS" user "B.Silkscreen") (37 "F.SilkS" user "F.Silkscreen") (44 "Edge.Cuts" user))',
        '  (setup (pad_to_mask_clearance 0))',
        '  (gr_rect (start 0 0) (end 118 88) (stroke (width 0.3) (type default)) (fill none) (layer "Edge.Cuts"))',
        '  (gr_text "DESKFLOW REV 2.1 — OPTION A MECHANICAL PROTOTYPE ONLY" (at 59 3.2) (layer "F.SilkS") (effects (font (size 1.35 1.35) (thickness 0.25)) (justify)))',
        '  (gr_text "UNROUTED • NO ELECTRICAL VALIDATION • NO MANUFACTURING" (at 59 5.4) (layer "F.SilkS") (effects (font (size 0.85 0.85) (thickness 0.16)) (justify)))',
        '  (gr_text "118 x 88 mm • ALL DASHED MODULE ZONES ARE PROVISIONAL" (at 59 85.3) (layer "F.SilkS") (effects (font (size 0.70 0.70) (thickness 0.13)) (justify)))',
        '  (gr_rect (start 80 0) (end 118 8) (stroke (width 0.35) (type dash)) (fill none) (layer "F.SilkS"))',
        '  (gr_text "ESP32 ANTENNA KEEP-OUT / NO COPPER / MODULES" (at 99 4) (layer "F.SilkS") (effects (font (size 0.65 0.65) (thickness 0.12)) (justify)))',
    ]
    for x, y, ref in [(5, 12, "H1"), (113, 12, "H2"), (5, 82, "H3"), (113, 82, "H4")]:
        lines += [
            '  (footprint "MountingHole_3.2mm_M3" (layer "F.Cu")',
            f'    (at {x} {y})',
            f'    (property "Reference" "{ref}" (at 0 -3 0) (layer "F.SilkS") (effects (font (size 0.8 0.8) (thickness 0.13))))',
            '    (fp_circle (center 0 0) (end 2.4 0) (stroke (width 0.3) (type default)) (fill none) (layer "F.SilkS"))',
            '    (pad "" np_thru_hole circle (at 0 0) (size 3.2 3.2) (drill 3.2) (layers "*.Cu" "*.Mask"))',
            '  )',
        ]
    lines += usb()
    lines += esp32()
    lines += rect(18, 10, 34, 22, "CHARGER / 5 V MODULE", "PROVISIONAL 34 x 22 mm ENVELOPE")
    lines += rect(18, 40, 46, 25, "LM2596S 3V3 MODULE", "PROVISIONAL 46 x 25 mm ENVELOPE")
    lines += rect(69, 39, 19, 18, "MICROSD MODULE", "PROVISIONAL 19 x 18 mm")
    lines += rect(69, 61, 19, 18, "I2S AUDIO MODULE", "PROVISIONAL 19 x 18 mm")
    lines += header("J_TFT1", "TFT 1x8 SOCKET", 107, 37, 8, "ST7789")
    lines += header("J_TOUCH1", "TOUCH FEMALE: 3V3 GND PREV PLAY NEXT", 92, 60, 5, "2.54mm")
    lines += header("J_LED1", "LED 1x3: 5V DATA GND", 14, 70, 3, "24 WS2812")
    lines += header("J_BUZ1", "BUZZER 1x3", 26, 70, 3, "GPIO17")
    lines += header("J_UART1", "UART0 1x4", 40, 70, 4, "3V3 TX RX GND")
    lines += header("J_I2C1", "I2C 1x4", 54, 70, 4, "3V3 GND SDA SCL")
    lines += [
        '  (gr_text "5V HIGH-CURRENT PERIPHERAL EDGE" (at 20 76.5) (layer "F.SilkS") (effects (font (size 0.65 0.65) (thickness 0.12)) (justify)))',
        '  (gr_text "3V3 LOGIC DISTRIBUTION: ESP32 / TFT / TOUCH / SD / BUZZER" (at 43 67.3) (layer "F.SilkS") (effects (font (size 0.60 0.60) (thickness 0.11)) (justify)))',
        '  (gr_text "USB-C DATA: GPIO19 D- / GPIO20 D+ — PROVISIONAL" (at 28 34.2) (layer "F.SilkS") (effects (font (size 0.60 0.60) (thickness 0.11)) (justify)))',
        '  (gr_text "ALL MODULE ZONES: NO FOOTPRINT/PINOUT ASSERTED" (at 59 82.2) (layer "F.SilkS") (effects (font (size 0.55 0.55) (thickness 0.10)) (justify)))',
        ')',
    ]
    return "\n".join(lines) + "\n"


def render():
    RENDERS.mkdir(exist_ok=True)
    scale, margin = 10, 55
    width, height = int(W * scale + margin * 2), int(H * scale + margin * 2)
    def p(x, y): return margin + x * scale, margin + y * scale
    def txt(x, y, value, size=12, color="#eef2f6", anchor="middle"):
        lines = value.split("\n")
        return "".join(f'<text x="{x:.1f}" y="{y+i*size*1.2:.1f}" font-size="{size}" fill="{color}" text-anchor="{anchor}" font-family="Arial, sans-serif">{line}</text>' for i, line in enumerate(lines))
    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}">',
        '<defs><pattern id="grid" width="100" height="100" patternUnits="userSpaceOnUse"><path d="M 100 0 L 0 0 0 100" fill="none" stroke="#ffffff" stroke-opacity=".10" stroke-width="1"/></pattern><pattern id="hatch" width="12" height="12" patternUnits="userSpaceOnUse" patternTransform="rotate(35)"><line x1="0" y1="0" x2="0" y2="12" stroke="#ffa541" stroke-opacity=".32" stroke-width="3"/></pattern></defs>',
        f'<rect width="{width}" height="{height}" fill="#14191f"/>',
        txt(margin, 24, "DESKFLOW REV 2.1 — OPTION A MECHANICAL PROTOTYPE", 22, anchor="start"),
        txt(margin, 44, "UNROUTED • ALL DASHED MODULE ZONES ARE PROVISIONAL • NOT FOR MANUFACTURE", 11, "#fab450", "start"),
        f'<rect x="{margin}" y="{margin}" width="{W*scale}" height="{H*scale}" rx="12" fill="#164e30" stroke="#efcd49" stroke-width="3"/>',
        f'<rect x="{margin}" y="{margin}" width="{W*scale}" height="{H*scale}" fill="url(#grid)"/>',
        f'<rect x="{p(80,0)[0]}" y="{p(80,0)[1]}" width="{38*scale}" height="{8*scale}" fill="none" stroke="#f0525a" stroke-width="3"/>',
        txt(*p(99, 3.1), "ANTENNA KEEP-OUT", 10, "#ff9ba1"),
    ]
    def zone(x, y, w, h, title, sub):
        px, py = p(x, y)
        parts.extend([f'<rect x="{px}" y="{py}" width="{w*scale}" height="{h*scale}" fill="url(#hatch)" stroke="#ffa541" stroke-width="3" stroke-dasharray="10,6"/>', txt(*p(x+w/2, y+h/2-1), f"{title}\n{sub}\nPROVISIONAL", 11, "#ffbc70")])
    zone(18, 10, 34, 22, "CHARGER / 5V", "34 × 22 mm")
    zone(18, 40, 46, 25, "LM2596S 3V3", "46 × 25 mm")
    zone(69, 39, 19, 18, "MICROSD", "19 × 18 mm")
    zone(69, 61, 19, 18, "I2S AUDIO", "19 × 18 mm")
    def comp(x, y, w, h, label):
        px, py = p(x-w/2, y-h/2)
        parts.extend([f'<rect x="{px}" y="{py}" width="{w*scale}" height="{h*scale}" fill="#243d46" stroke="#82d2ff" stroke-width="3"/>', txt(*p(x,y-0.5), label, 10, "#a5defa")])
    comp(10, 8, 10, 9.2, "USB-C\nPROV")
    comp(96, 19, 18, 25.5, "ESP32-S3\nWROOM-1\nN16R8")
    comp(107, 46, 4, 21, "TFT\n1x8")
    comp(92, 65, 4, 14, "TOUCH\n1x5")
    comp(14, 72.5, 4, 9, "LED\n1x3")
    comp(26, 72.5, 4, 9, "BUZZ\n1x3")
    comp(40, 74, 4, 12, "UART\n1x4")
    comp(54, 74, 4, 12, "I2C\n1x4")
    for x, y, ref in [(5, 12, "H1"), (113, 12, "H2"), (5, 82, "H3"), (113, 82, "H4")]:
        cx, cy = p(x, y); parts.extend([f'<circle cx="{cx}" cy="{cy}" r="13" fill="none" stroke="#e6e6e6" stroke-width="3"/>', txt(cx, cy+4, ref, 10)])
    parts += [txt(*p(59,85), "118 × 88 mm • M3 holes Ø3.2 mm • TOP VIEW", 13), '</svg>']
    top = "\n".join(parts)
    (RENDERS / "option-a-prototype-top.svg").write_text(top, encoding="utf-8")
    iso = top.replace('TOP VIEW', 'ILLUSTRATIVE TOP-SIDE RENDER').replace('</svg>', f'<polygon points="{margin},{margin+H*scale} {margin+W*scale},{margin+H*scale} {margin+W*scale+35},{margin+H*scale+35} {margin+35},{margin+H*scale+35}" fill="#0a2417" opacity=".85"/></svg>')
    (RENDERS / "option-a-prototype-top-illustrative.svg").write_text(iso, encoding="utf-8")


if __name__ == "__main__":
    PCB.write_text(board(), encoding="utf-8")
    render()
    print(f"Wrote {PCB.relative_to(ROOT)} and inspection renders to {RENDERS.relative_to(ROOT)}")
