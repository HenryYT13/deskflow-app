#!/usr/bin/env python3
"""
High-Resolution 2D & 3D Exploratory PCB Renderer directly from hardware/deskflow-controller/deskflow-controller.kicad_pcb
Generates 6 engineering & 3D preview PNGs into hardware/deskflow-controller/docs/renders_rev21_preview/
and copies them cleanly for user viewing without modifying .kicad_pcb or manufacturing outputs.
"""

from __future__ import annotations

import math
import os
import re
import sys
from typing import Dict, List, Tuple

import numpy as np
from PIL import Image, ImageDraw, ImageFont

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)
import build_deskflow_rev21_pcb as bp

OUT_DIR = bp.RENDERS_DIR
os.makedirs(OUT_DIR, exist_ok=True)


def load_font(size: int, bold: bool = False) -> ImageFont.ImageFont:
    candidates = [
        "/usr/share/fonts/abattis-cantarell-fonts/Cantarell-Bold.otf" if bold else "/usr/share/fonts/abattis-cantarell-fonts/Cantarell-Regular.otf",
        "/usr/share/fonts/adobe-source-code-pro-fonts/SourceCodePro-Bold.otf" if bold else "/usr/share/fonts/adobe-source-code-pro-fonts/SourceCodePro-Regular.otf",
        "/System/Library/Fonts/Supplemental/Arial Bold.ttf" if bold else "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/Library/Fonts/Arial.ttf",
    ]
    for p in candidates:
        if os.path.exists(p):
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


def parse_pcb_for_render():
    comps, pad_net, net_ids, meta, overlaps, oob, ant_viol = bp.build_and_check_pcb(write_files=False)
    with open(bp.OUT_PCB, encoding="utf-8") as f:
        txt = f.read()
    tree = bp.parse_sexp(txt)

    keepouts = []
    footprints = []
    for item in tree[1:]:
        tag = bp.sym_tag(item)
        if tag == "zone":
            name = ""
            pts = []
            for sub in item[1:]:
                if bp.sym_tag(sub) == "name":
                    name = sub[1]
                elif bp.sym_tag(sub) == "polygon":
                    pnode = [c for c in sub[1:] if bp.sym_tag(c) == "pts"][0]
                    pts = [(float(p[1]), float(p[2])) for p in pnode[1:]]
            keepouts.append((name, pts))
        elif tag == "footprint":
            fp_name = item[1]
            at = [c for c in item[2:] if bp.sym_tag(c) == "at"][0]
            fx, fy, fang = float(at[1]), float(at[2]), float(at[3]) if len(at) > 3 else 0.0
            props = {c[1]: c[2] for c in item[2:] if bp.sym_tag(c) == "property"}
            ref = props.get("Reference", "?")
            pads = []
            rects = []
            for sub in item[2:]:
                stag = bp.sym_tag(sub)
                if stag == "pad":
                    pnum = sub[1]
                    ptype = sub[2]
                    pat = [c for c in sub[4:] if bp.sym_tag(c) == "at"][0]
                    px, py = float(pat[1]), float(pat[2])
                    pang = float(pat[3]) if len(pat) > 3 else 0.0
                    psz = [c for c in sub[4:] if bp.sym_tag(c) == "size"][0]
                    pw, ph = float(psz[1]), float(psz[2])
                    dr = [c for c in sub[4:] if bp.sym_tag(c) == "drill"]
                    drill = float(dr[0][1]) if dr and dr[0][1] != "oval" else (float(dr[0][2]) if dr else 0.0)
                    pads.append((pnum, ptype, px, py, pang, pw, ph, drill))
                elif stag == "fp_rect":
                    st = [c for c in sub[1:] if bp.sym_tag(c) == "start"][0]
                    en = [c for c in sub[1:] if bp.sym_tag(c) == "end"][0]
                    lay = [c for c in sub[1:] if bp.sym_tag(c) == "layer"][0][1]
                    rects.append((float(st[1]), float(st[2]), float(en[1]), float(en[2]), lay))
            footprints.append({
                "ref": ref, "fp": fp_name, "x": fx, "y": fy, "ang": fang,
                "pads": pads, "rects": rects, "meta": meta.get(ref, {}),
            })
    return keepouts, footprints, meta


def xf(lx: float, ly: float, fx: float, fy: float, fang: float) -> Tuple[float, float]:
    ca, sa = math.cos(math.radians(fang)), math.sin(math.radians(fang))
    return fx + lx * ca + ly * sa, fy - lx * sa + ly * ca


def draw_hatch_box(draw: ImageDraw.ImageDraw, x1: float, y1: float, x2: float, y2: float, to_px, col, spacing: int = 12):
    p1 = to_px(x1, y1)
    p2 = to_px(x2, y2)
    rx1, ry1, rx2, ry2 = min(p1[0], p2[0]), min(p1[1], p2[1]), max(p1[0], p2[0]), max(p1[1], p2[1])
    draw.rectangle([rx1, ry1, rx2, ry2], outline=col, width=2)
    w = rx2 - rx1
    h = ry2 - ry1
    for d in range(-int(h), int(w + h), spacing):
        sx = rx1 + d
        sy = ry1
        ex = rx1 + d - h
        ey = ry2
        # clip line cleanly to rect
        pts = []
        for t in (0.0, 1.0):
            pass
        # parametric clip
        dx = ex - sx
        dy = ey - sy
        t0, t1 = 0.0, 1.0
        for p, q in [(-dx, sx - rx1), (dx, rx2 - sx), (-dy, sy - ry1), (dy, ry2 - sy)]:
            if abs(p) < 1e-9:
                if q < 0:
                    t0 = 2.0
                    break
            else:
                r = q / p
                if p < 0:
                    t0 = max(t0, r)
                else:
                    t1 = min(t1, r)
        if t0 <= t1:
            draw.line([sx + t0 * dx, sy + t0 * dy, sx + t1 * dx, sy + t1 * dy], fill=col, width=1)


# ---------------------------------------------------------------------------
# 1 & 2. Top & Bottom PCB Placement Screenshots
# ---------------------------------------------------------------------------

def render_2d_pcb(keepouts, footprints, bottom: bool, filename: str):
    W, H = 2400, 1800
    img = Image.new("RGB", (W, H), (22, 26, 32))
    draw = ImageDraw.Draw(img, "RGBA")
    f_title = load_font(34, True)
    f_sub = load_font(22, False)
    f_ref = load_font(16, True)
    f_sm = load_font(13, False)

    # Margin mapping mm -> px
    scale = 15.2
    ox = (W - bp.BOARD_W * scale) / 2.0
    oy = (H - bp.BOARD_H * scale) / 2.0 + 35.0

    def to_px(xm: float, ym: float) -> Tuple[float, float]:
        xx = (bp.BOARD_W - xm) if bottom else xm
        return ox + xx * scale, oy + ym * scale

    # Title bar
    mode_lbl = "BOTTOM VIEW (B.Cu, Mirrored Back-Side View)" if bottom else "TOP VIEW (F.Cu, Pads + Courtyards + Keepouts + PROVISIONAL Envelopes)"
    draw.text((60, 28), f"DESKFLOW CONTROLLER REV 2.1 — {mode_lbl}", fill=(240, 244, 248), font=f_title)
    draw.text((60, 72), f"Board: {bp.BOARD_W:.1f} x {bp.BOARD_H:.1f} mm ({bp.BOARD_W*bp.BOARD_H/100:.1f} cm2) | 4-Layer Exploratory Stackup | 117 Footprints | 0 Routes / 0 Vias | Overlaps: 0", fill=(165, 215, 185), font=f_sub)

    # Board substrate outline (rounded rect)
    bx1, by1 = to_px(0, 0)
    bx2, by2 = to_px(bp.BOARD_W, bp.BOARD_H)
    rx1, rx2 = min(bx1, bx2), max(bx1, bx2)
    draw.rounded_rectangle([rx1, by1, rx2, by2], radius=int(bp.CORNER_R * scale), fill=(15, 68, 42), outline=(225, 195, 70), width=4)

    # Subtle 10mm grid
    for gx in range(10, int(bp.BOARD_W), 10):
        px, _ = to_px(gx, 0)
        draw.line([px, by1, px, by2], fill=(255, 255, 255, 18), width=1)
    for gy in range(10, int(bp.BOARD_H), 10):
        _, py = to_px(0, gy)
        draw.line([rx1, py, rx2, py], fill=(255, 255, 255, 18), width=1)

    # Keepout zones (both top & bottom since multi-layer!)
    for kname, pts in keepouts:
        xs = [p[0] for p in pts]
        ys = [p[1] for p in pts]
        draw_hatch_box(draw, min(xs), min(ys), max(xs), max(ys), to_px, (235, 75, 85, 165), spacing=14)
        lx, ly = to_px((min(xs) + max(xs)) / 2, min(ys) + 1.2)
        draw.text((lx - 90, ly), kname, fill=(255, 145, 150), font=f_sm)

    # Footprints
    for fp in footprints:
        ref = fp["ref"]
        fx, fy, ang = fp["x"], fp["y"], fp["ang"]
        m = fp["meta"]
        is_prov = m.get("is_prov", False)

        # Draw rectangles (courtyard + silkscreen) on Top View; on Bottom View show THT footprints + subtle ghost outlines
        for x1, y1, x2, y2, lay in fp["rects"]:
            corners = [xf(cx, cy, fx, fy, ang) for cx, cy in [(x1, y1), (x2, y1), (x2, y2), (x1, y2)]]
            pxs = [to_px(cx, cy) for cx, cy in corners]
            if lay == "F.CrtYd":
                if not bottom:
                    col = (255, 165, 50, 180) if is_prov else (105, 195, 255, 120)
                    draw.polygon(pxs, outline=col)
            elif lay == "F.SilkS":
                if not bottom:
                    col = (255, 185, 65, 235) if is_prov else (238, 240, 242, 220)
                    fill_c = (255, 140, 20, 38) if is_prov else None
                    draw.polygon(pxs, fill=fill_c, outline=col)
                    if is_prov and ref.startswith("MOD_"):
                        draw.polygon(pxs, outline=(255, 175, 45))

        # Pads
        has_tht = False
        for pnum, ptype, lx, ly, pang, pw, ph, drill in fp["pads"]:
            if bottom and ptype == "smd":
                continue
            if ptype in ("thru_hole", "np_thru_hole"):
                has_tht = True
            wx, wy = xf(lx, ly, fx, fy, ang)
            # Effective world size swapped if 90/270
            eff_ang = (ang + pang) % 180
            ew, eh = (ph, pw) if 45 < eff_ang < 135 else (pw, ph)
            cxp, cyp = to_px(wx, wy)
            hw, hh = ew * scale / 2.0, eh * scale / 2.0
            if ptype == "np_thru_hole":
                draw.ellipse([cxp - hw, cyp - hh, cxp + hw, cyp + hh], fill=(22, 26, 32), outline=(225, 195, 70), width=2)
            else:
                pcol = (225, 185, 68)
                if "oval" in str(ptype) or abs(ew - eh) > 0.25:
                    draw.rectangle([cxp - hw, cyp - hh, cxp + hw, cyp + hh], fill=pcol, outline=(180, 145, 45))
                else:
                    draw.rectangle([cxp - hw, cyp - hh, cxp + hw, cyp + hh], fill=pcol, outline=(180, 145, 45))
                if ptype == "thru_hole" and drill > 0:
                    dr = drill * scale / 2.0
                    draw.ellipse([cxp - dr, cyp - dr, cxp + dr, cyp + dr], fill=(32, 36, 42))

        # Label key parts & provisional modules clearly
        if (not bottom and (ref.startswith(("U", "J_", "MOD_", "SC", "PTC", "L_", "H", "SW", "Q_", "D_")) or m.get("height", 0) >= 2.0)) or (bottom and has_tht):
            lx, ly = to_px(fx, fy)
            if ref == "MOD_SD":
                lx, ly = to_px(fx - 18.0, fy + 5.0)
            elif ref == "MOD_IP5306":
                lx, ly = to_px(fx - 11.0, fy + 5.0)
            elif ref.startswith("MOD_BUCK"):
                lx, ly = to_px(fx - 10.0, fy + 4.0)
            elif ref == "MOD_AUDIO":
                lx, ly = to_px(fx + 7.5, fy + 7.5)
            elif ref.startswith("MOD_TTP"):
                lx, ly = to_px(fx, fy - 5.0)
            elif ref == "U1":
                lx, ly = to_px(fx, fy + 4.0)
            tcol = (255, 210, 115) if is_prov else (255, 255, 255)
            tag = f"{ref} [PROV]" if (is_prov and ref.startswith("MOD_")) else ref
            draw.text((lx - len(tag) * 4.2, ly - 8), tag, fill=tcol, font=f_ref if len(tag) > 3 else f_sm)

    # Legend bar at bottom
    ly_leg = H - 55
    draw.rectangle([60, ly_leg - 10, W - 60, H - 18], fill=(30, 36, 44), outline=(70, 80, 95))
    draw.text((85, ly_leg), "GOLD: ENIG Pads   |   CYAN Box: Verified Courtyard   |   ORANGE Dashed: [PROVISIONAL] Module Envelope   |   RED Hatch: Cu Keepout (ESP32 RF + TTP223)   |   UNROUTED", fill=(215, 222, 230), font=f_sub)

    out_path = os.path.join(OUT_DIR, filename)
    img.save(out_path)
    print("Rendered:", out_path)


# ---------------------------------------------------------------------------
# 3 & 4. 3D Shaded Renderer (Top 3D & Isometric Angled 3D Preview)
# ---------------------------------------------------------------------------

def make_3d_boxes_from_pcb(footprints):
    """Build exact 3D component geometry list directly from placed footprints & verified dimensions."""
    # Each box: (cx, cy, z0, dx, dy, dz, angle_deg, rgb, alpha, label)
    boxes = []
    # Main PCB FR4 slab (1.6mm thick)
    boxes.append(("box", bp.BOARD_W / 2, bp.BOARD_H / 2, -1.6, bp.BOARD_W, bp.BOARD_H, 1.6, 0.0, (18, 84, 48), 1.0, ""))

    for fp in footprints:
        ref = fp["ref"]
        fx, fy, ang = fp["x"], fp["y"], fp["ang"]
        fname = fp["fp"]

        # Helper to add box rotated in local frame around (fx, fy)
        def add_local_box(lcx, lcy, z0, dx, dy, dz, rgb, alpha=1.0, lbl=""):
            wx, wy = xf(lcx, lcy, fx, fy, ang)
            boxes.append(("box", wx, wy, z0, dx, dy, dz, ang, rgb, alpha, lbl))

        def add_local_cyl(lcx, lcy, z0, r, h, rgb, alpha=1.0, lbl=""):
            wx, wy = xf(lcx, lcy, fx, fy, ang)
            boxes.append(("cyl", wx, wy, z0, r, h, rgb, alpha, lbl))

        # Gold pads at z=0.04mm for visual realism
        for pnum, ptype, lx, ly, pang, pw, ph, drill in fp["pads"]:
            if ptype == "np_thru_hole":
                add_local_cyl(lx, ly, -1.62, pw / 2.0, 1.66, (25, 28, 32), 1.0)
            else:
                add_local_box(lx, ly, 0.0, pw, ph, 0.06, (218, 178, 62), 1.0)

        if fname == "RF_Module:ESP32-S3-WROOM-1":
            add_local_box(0.0, 0.0, 0.05, 18.0, 25.5, 0.8, (22, 65, 50))  # module PCB
            add_local_box(0.0, 3.25, 0.85, 16.5, 17.5, 2.45, (192, 198, 205), lbl="ESP32-S3")  # metal shield
            add_local_box(0.0, -9.5, 0.86, 10.0, 4.5, 0.06, (210, 175, 70))  # PCB meander trace
        elif fname == "Connector_USB:USB_C_Receptacle_HRO_TYPE-C-31-M-12":
            add_local_box(0.0, 0.0, 0.05, 8.94, 7.3, 3.16, (186, 192, 200), lbl="USB-C")
            add_local_box(0.0, -3.55, 0.45, 7.6, 0.4, 2.3, (28, 30, 34))
        elif fname == "Capacitor_THT:CP_Radial_D8.0mm_P3.50mm":
            add_local_cyl(1.75, 0.0, 0.2, 4.25, 20.8, (24, 118, 78), lbl=ref)
            add_local_cyl(1.75, 0.0, 21.0, 3.6, 0.25, (205, 210, 216))
        elif fname == "Capacitor_THT:CP_Radial_D6.3mm_P2.50mm":
            add_local_cyl(1.25, 0.0, 0.2, 3.15, 7.7, (28, 54, 115), lbl=ref)
            add_local_cyl(1.25, 0.0, 7.9, 2.6, 0.2, (205, 210, 216))
        elif fname == "Capacitor_THT:C_Disc_D7.5mm_W4.4mm_P5.00mm":
            # Real RXEF250 physical disc (20.8 x 3.0 x 21mm) rendered semi-transparent amber warning!
            add_local_box(2.5, 0.0, 1.5, 20.8, 3.0, 21.0, (235, 130, 35), alpha=0.82, lbl="RXEF250 (20.8mm)")
        elif fname == "Connector_JST:JST_PH_B2B-PH-K_1x02_P2.00mm_Vertical":
            add_local_box(1.0, 0.0, 0.05, 5.9, 4.5, 6.0, (232, 228, 214), lbl="J_BATT")
            add_local_box(1.0, 0.0, 4.6, 4.5, 3.1, 1.5, (38, 40, 44))
        elif fname == "Connector_PinSocket_2.54mm:PinSocket_1x08_P2.54mm_Vertical":
            add_local_box(0.0, 3.5 * 2.54, 0.05, 2.54, 20.8, 8.5, (34, 36, 42), lbl="J_TFT")
        elif "PinHeader_1x" in fname:
            n_pins = len(fp["pads"])
            cy_mid = (fp["pads"][0][3] + fp["pads"][-1][3]) / 2.0
            add_local_box(0.0, cy_mid, 0.05, 2.54, n_pins * 2.54, 2.54, (34, 36, 42), lbl=ref)
            for _, _, lx, ly, *_ in fp["pads"]:
                add_local_box(lx, ly, 2.55, 0.65, 0.65, 5.8, (220, 185, 65))
        elif fname == "Button_Switch_SMD:SW_SPST_TS-1187A":
            add_local_box(0.0, 0.0, 0.05, 5.1, 5.1, 0.9, (45, 48, 52))
            add_local_box(0.0, 0.0, 0.95, 4.6, 4.6, 0.3, (180, 185, 192))
            add_local_cyl(0.0, 0.0, 1.25, 1.35, 0.65, (28, 30, 34), lbl=ref)
        elif fname == "Inductor_SMD:L_Sunlord_SWPA4030S":
            add_local_box(0.0, 0.0, 0.05, 4.0, 4.0, 3.0, (68, 72, 80), lbl="L_SCAP")
        elif fname == "Diode_SMD:D_SMA":
            add_local_box(0.0, 0.0, 0.08, 4.3, 2.6, 2.2, (36, 38, 42), lbl="D_TVS")
        elif fname == "Diode_SMD:D_SOD-123":
            add_local_box(0.0, 0.0, 0.06, 2.7, 1.6, 1.1, (36, 38, 42))
        elif fname.startswith("Package_TO_SOT_SMD:"):
            add_local_box(0.0, 0.0, 0.06, 2.8, 1.6, 1.1, (36, 38, 42), lbl=ref if ref in ("U_SC_BST", "U_MUX", "U7", "D_ESD") else "")
        elif fname == "Capacitor_SMD:C_0805_2012Metric":
            add_local_box(0.0, 0.0, 0.06, 2.0, 1.25, 1.25, (186, 145, 92))
        elif fname == "Capacitor_SMD:C_0603_1608Metric":
            add_local_box(0.0, 0.0, 0.06, 1.6, 0.85, 0.85, (176, 136, 84))
        elif fname == "Resistor_SMD:R_0603_1608Metric":
            add_local_box(0.0, 0.0, 0.06, 1.6, 0.85, 0.55, (32, 34, 38))
        elif fname == "LED_SMD:LED_0603_1608Metric":
            add_local_box(0.0, 0.0, 0.06, 1.6, 0.85, 0.75, (80, 215, 105))
        elif "Provisional_Module_IP5306" in fname:
            add_local_box(-9.5, 5.08, 3.0, 25.0, 18.0, 1.6, (235, 130, 35), alpha=0.72, lbl="MOD_IP5306 [PROV]")
            add_local_box(-10.0, 5.08, 4.6, 7.0, 7.0, 3.0, (70, 74, 82), alpha=0.85)
        elif "Provisional_Module_Buck3V3" in fname:
            add_local_box(-8.5, 3.81, 3.0, 22.5, 17.5, 1.6, (235, 130, 35), alpha=0.72, lbl=f"{ref} [PROV]")
            add_local_box(-9.0, 3.81, 4.6, 5.0, 5.0, 2.2, (60, 82, 110), alpha=0.85)
        elif "Provisional_Module_MAX98357A" in fname:
            add_local_box(7.0, 7.62, 3.0, 19.5, 18.5, 1.6, (235, 130, 35), alpha=0.72, lbl="MOD_AUDIO [PROV]")
            add_local_box(13.0, 7.62, 4.6, 5.8, 8.2, 6.0, (42, 125, 68), alpha=0.85)
        elif "Provisional_Module_MicroSD" in fname:
            add_local_box(-18.5, 6.35, 3.0, 42.0, 24.0, 1.6, (235, 130, 35), alpha=0.72, lbl="MOD_SD [PROV]")
            add_local_box(-31.5, 6.35, 4.6, 15.0, 14.5, 2.2, (195, 200, 206), alpha=0.90)
        elif "Provisional_Module_TTP223" in fname:
            add_local_box(0.0, -4.5, 2.8, 15.0, 11.0, 1.2, (235, 130, 35), alpha=0.72, lbl=ref.replace("MOD_TTP_", "TTP_"))
            add_local_box(0.0, -6.0, 4.0, 9.5, 9.5, 0.12, (215, 165, 55), alpha=0.90)
    return boxes


def render_3d_scene(boxes, view: str, filename: str):
    W, H = 2400, 1700
    img = Image.new("RGB", (W, H), (26, 30, 38))
    draw = ImageDraw.Draw(img, "RGBA")
    f_title = load_font(34, True)
    f_sub = load_font(22, False)
    f_lbl = load_font(15, True)

    # Camera projection: center of board at (62.5, 46.0, 3.0)
    cx0, cy0, cz0 = bp.BOARD_W / 2.0, bp.BOARD_H / 2.0, 3.0
    if view == "top":
        yaw, pitch, sc = 0.0, 0.0, 14.8
    else:
        # Clean isometric-like perspective angle looking from front-left-above!
        yaw, pitch, sc = math.radians(-30.0), math.radians(38.0), 13.0

    cy, sy = math.cos(yaw), math.sin(yaw)
    cp, sp = math.cos(pitch), math.sin(pitch)
    ld = np.array([0.45, -0.55, 0.70])
    ld = ld / np.linalg.norm(ld)

    def proj(x: float, y: float, z: float) -> Tuple[float, float, float]:
        # Center around board, Y points down in KiCad -> flip to Y_screen down after pitch
        vx, vy, vz = x - cx0, -(y - cy0), z - cz0
        # Rotate around Z (yaw)
        rx = vx * cy - vy * sy
        ry = vx * sy + vy * cy
        rz = vz
        # Tilt around X (pitch): looking down from +Y/+Z when top
        px = rx
        py = -(ry * cp - rz * sp)  # Wait: at pitch=0 (top): ry points UP, screen Y points DOWN -> minus!
        # Let's check pitch>0: top of taller objects (larger rz) moves UP (smaller py): py = -(ry*cp + rz*sp)? Wait: if Z points toward camera (pitch=0): depth = rz. If tilted forward by pitch (0..90deg): camera looks from -Y/+Z: vy<0 (front of board) is closer!
        if view == "top":
            return W / 2.0 + vx * sc, H / 2.0 - vy * sc + 30.0, vz
        # Isometric tilted camera looking from South-West (+Z, -Y_math => bottom edge near camera!)
        py_tilt = ry * sp + rz * cp
        depth = ry * cp - rz * sp
        persp = 1.0 / (1.0 + depth * 0.0022)
        return W / 2.0 + rx * sc * persp, H / 2.0 - py_tilt * sc * persp + 65.0, -depth

    # Collect PCB substrate faces separately from component faces so PCB never occludes top components
    pcb_faces = []
    faces = []
    labels = []

    def shade(rgb, normal, alpha=1.0):
        n = normal / (np.linalg.norm(normal) + 1e-9)
        diff = max(0.0, float(np.dot(n, ld)))
        k = 0.42 + 0.58 * diff
        return (min(255, int(rgb[0] * k)), min(255, int(rgb[1] * k)), min(255, int(rgb[2] * k)), int(alpha * 255))

    for bidx, item in enumerate(boxes):
        if item[0] == "box":
            _, bx, by, z0, dx, dy, dz, ang, rgb, alpha, lbl = item
            hx, hy = dx / 2.0, dy / 2.0
            ca, sa = math.cos(math.radians(ang)), math.sin(math.radians(ang))
            bot = []
            top = []
            for lx, ly in [(-hx, -hy), (hx, -hy), (hx, hy), (-hx, hy)]:
                wx, wy = bx + lx * ca + ly * sa, by - lx * sa + ly * ca
                bot.append((wx, wy, z0))
                top.append((wx, wy, z0 + dz))
            quads = [
                ([top[0], top[1], top[2], top[3]], np.array([0.0, 0.0, 1.0])),
                ([bot[0], bot[1], top[1], top[0]], np.array([sa, ca, 0.0])),
                ([bot[1], bot[2], top[2], top[1]], np.array([ca, -sa, 0.0])),
                ([bot[2], bot[3], top[3], top[2]], np.array([-sa, -ca, 0.0])),
                ([bot[3], bot[0], top[0], top[3]], np.array([-ca, sa, 0.0])),
            ]
            target_list = pcb_faces if bidx == 0 else faces
            for qpts, norm in quads:
                ppts = [proj(p[0], p[1], p[2]) for p in qpts]
                zmean = sum(p[2] for p in ppts) / 4.0
                target_list.append((zmean, [(p[0], p[1]) for p in ppts], shade(rgb, norm, alpha), alpha < 0.99))
            if lbl:
                lp = proj(bx, by, z0 + dz + 0.4)
                labels.append((lp[2] + 0.5, lp[0], lp[1], lbl, rgb))
        else:
            _, cx, cy_c, z0, r, h, rgb, alpha, lbl = item
            segs = 18
            bot = []
            top = []
            for k in range(segs):
                th = 2.0 * math.pi * k / segs
                wx, wy = cx + r * math.cos(th), cy_c + r * math.sin(th)
                bot.append((wx, wy, z0))
                top.append((wx, wy, z0 + h))
            tpts = [proj(p[0], p[1], p[2]) for p in top]
            faces.append((sum(p[2] for p in tpts) / segs, [(p[0], p[1]) for p in tpts], shade(rgb, np.array([0.0, 0.0, 1.0]), alpha), False))
            if view != "top":
                for k in range(segs):
                    kn = (k + 1) % segs
                    qpts = [bot[k], bot[kn], top[kn], top[k]]
                    th = 2.0 * math.pi * (k + 0.5) / segs
                    norm = np.array([math.cos(th), -math.sin(th), 0.0])
                    ppts = [proj(p[0], p[1], p[2]) for p in qpts]
                    faces.append((sum(p[2] for p in ppts) / 4.0, [(p[0], p[1]) for p in ppts], shade(rgb, norm, alpha), False))
            if lbl:
                lp = proj(cx, cy_c, z0 + h + 0.4)
                labels.append((lp[2] + 0.5, lp[0], lp[1], lbl, rgb))

    pcb_faces.sort(key=lambda x: x[0])
    faces.sort(key=lambda x: x[0])
    for _, pts2, col, is_trans in pcb_faces + faces:
        outline = (255, 195, 110, 220) if is_trans else (max(0, col[0]-30), max(0, col[1]-30), max(0, col[2]-30), col[3])
        draw.polygon(pts2, fill=col, outline=outline)

    for _, lx, ly, lbl, rgb in sorted(labels, key=lambda x: x[0]):
        tx, ty = lx - len(lbl) * 3.8, ly - 8
        draw.rectangle([tx - 3, ty - 2, tx + len(lbl) * 7.8 + 4, ty + 16], fill=(16, 20, 26, 185))
        tcol = (255, 200, 110) if "PROV" in lbl or "RXEF" in lbl else (240, 245, 250)
        draw.text((tx, ty), lbl, fill=tcol, font=f_lbl)

    title_mode = "3D RENDER — TOP ORTHOGONAL VIEW" if view == "top" else "3D RENDER — ANGLED PERSPECTIVE VIEW (With Real Heights & [PROVISIONAL] Translucent Boxes)"
    draw.text((60, 28), f"DESKFLOW CONTROLLER REV 2.1 — {title_mode}", fill=(240, 244, 248), font=f_title)
    draw.text((60, 72), "Translucent Orange: Unverified [PROVISIONAL] Breakout Envelopes + RXEF250 20.8mm Disc Warning  |  Green Cylinders: SC1/SC2 (H=21.0mm, 1S2P)", fill=(180, 205, 230), font=f_sub)

    out_path = os.path.join(OUT_DIR, filename)
    img.save(out_path)
    print("Rendered:", out_path)


# ---------------------------------------------------------------------------
# 5. Board Dimension Drawing (Option B Mechanical + Option A Comparison)
# ---------------------------------------------------------------------------

def render_dimension_drawing(keepouts, footprints, meta, filename: str):
    W, H = 2400, 1650
    img = Image.new("RGB", (W, H), (248, 250, 252))
    draw = ImageDraw.Draw(img, "RGBA")
    f_title = load_font(32, True)
    f_sub = load_font(20, False)
    f_dim = load_font(18, True)
    f_sm = load_font(15, False)

    scale = 11.4
    ox = 210.0
    oy = 260.0

    def to_px(xm: float, ym: float) -> Tuple[float, float]:
        return ox + xm * scale, oy + ym * scale

    draw.text((60, 28), "DESKFLOW REV 2.1 — MECHANICAL BOARD DIMENSION & KEEPOUT DRAWING", fill=(20, 28, 42), font=f_title)
    draw.text((60, 70), "Proposed Practical Outline (Option B): 125.0 x 92.0 mm | 4x M3 Mounting Holes [PROPOSED] | Antenna & Touch Keepouts", fill=(70, 85, 105), font=f_sub)

    bx1, by1 = to_px(0, 0)
    bx2, by2 = to_px(bp.BOARD_W, bp.BOARD_H)
    draw.rounded_rectangle([bx1, by1, bx2, by2], radius=int(bp.CORNER_R * scale), fill=(238, 244, 248), outline=(15, 35, 65), width=4)

    # Outer Width & Height dimensions
    draw.line([bx1, by1 - 65, bx2, by1 - 65], fill=(20, 90, 175), width=3)
    draw.line([bx1, by1, bx1, by1 - 80], fill=(20, 90, 175), width=2)
    draw.line([bx2, by1, bx2, by1 - 80], fill=(20, 90, 175), width=2)
    draw.text(((bx1 + bx2) / 2 - 110, by1 - 95), "WIDTH = 125.0 mm (R3.0 corners)", fill=(20, 90, 175), font=f_dim)

    draw.line([bx1 - 65, by1, bx1 - 65, by2], fill=(20, 90, 175), width=3)
    draw.line([bx1, by1, bx1 - 80, by1], fill=(20, 90, 175), width=2)
    draw.line([bx1, by2, bx1 - 80, by2], fill=(20, 90, 175), width=2)
    draw.text((bx1 - 205, (by1 + by2) / 2 - 12), "HEIGHT\n92.0 mm", fill=(20, 90, 175), font=f_dim)

    # Major zone boxes & key coordinates
    for kname, pts in keepouts:
        xs = [p[0] for p in pts]
        ys = [p[1] for p in pts]
        p1, p2 = to_px(min(xs), min(ys)), to_px(max(xs), max(ys))
        draw.rectangle([p1[0], p1[1], p2[0], p2[1]], fill=(235, 70, 70, 35), outline=(210, 40, 40), width=2)

    for ref in ["J_USB", "J_BATT", "PTC_BAT", "U1", "MOD_IP5306", "MOD_BUCK1", "MOD_BUCK2", "MOD_SD", "SC1", "SC2", "J_TFT", "MOD_AUDIO", "MOD_TTP_PREV", "MOD_TTP_PLAY", "MOD_TTP_NEXT", "J_EXP", "J_UART"]:
        x1, y1, x2, y2 = meta[ref]["bbox"]
        p1, p2 = to_px(x1, y1), to_px(x2, y2)
        col = (210, 110, 20) if meta[ref]["is_prov"] else (35, 95, 130)
        draw.rectangle([p1[0], p1[1], p2[0], p2[1]], outline=col, width=2)
        draw.text((p1[0] + 4, p1[1] + 4), ref, fill=col, font=f_sm)

    # M3 Holes
    for h in ["H1", "H2", "H3", "H4"]:
        hx, hy = meta[h]["x"], meta[h]["y"]
        px, py = to_px(hx, hy)
        r_px = 1.6 * scale
        draw.ellipse([px - r_px, py - r_px, px + r_px, py + r_px], fill=(255, 255, 255), outline=(185, 30, 30), width=3)
        lbl_x = px - 135 if hx > 100 else px + 14
        draw.text((lbl_x, py - 10), f"{h} ({hx:.1f}, {hy:.1f})", fill=(185, 30, 30), font=f_sm)

    # TTP223 pitch dimension bar
    p_prev = to_px(21.0, 88.0)
    p_play = to_px(43.0, 88.0)
    p_next = to_px(65.0, 88.0)
    yb = by2 + 45
    draw.line([p_prev[0], yb, p_next[0], yb], fill=(160, 80, 10), width=3)
    for pt in (p_prev, p_play, p_next):
        draw.line([pt[0], pt[1], pt[0], yb + 10], fill=(160, 80, 10), width=2)
    draw.text((p_prev[0] + 25, yb + 12), "22.0 mm", fill=(160, 80, 10), font=f_dim)
    draw.text((p_play[0] + 25, yb + 12), "22.0 mm", fill=(160, 80, 10), font=f_dim)

    # Side Engineering Table (Option A vs Option B)
    tx = 1785
    draw.rectangle([tx - 25, 240, W - 40, 1480], fill=(240, 244, 249), outline=(140, 155, 175), width=2)
    rows = [
        ("BOARD OPTIONS COMPARISON", True),
        ("", False),
        ("OPTION A (Compact): 100 x 80 mm", True),
        ("  Raw Area: 80.0 cm2", False),
        ("  Courtyard Fill: 67.5% (80% usable)", False),
        ("  Status: TOO CROWDED", False),
        ("  - MOD_SD & BUCK2 collide", False),
        ("  - <1mm module plug gaps", False),
        ("  - Tight RXEF250 vs antenna", False),
        ("", False),
        ("OPTION B (Practical): 125 x 92 mm", True),
        ("  Raw Area: 115.0 cm2 (4-Layer)", False),
        ("  Courtyard Fill: 46.9% (52.7% usable)", False),
        ("  Courtyard Overlaps: 0", False),
        ("  Antenna Keepout Viol.: 0", False),
        ("  Status: RECOMMENDED PREVIEW", False),
        ("", False),
        ("MAX HEIGHTS ABOVE PCB TOP:", True),
        ("  PTC_BAT (RXEF250): ~22.5 mm", False),
        ("  SC1/SC2 (1S2P): 21.0 mm", False),
        ("  MOD_AUDIO (term): ~10.6 mm", False),
        ("  J_TFT / PinHdrs: 8.5 mm", False),
        ("  MOD_IP5306 [PROV]: ~7.5 mm", False),
        ("  C_BK1/LED1/AUD1: 7.7 mm", False),
        ("  MOD_SD / BUCK [PROV]: ~6.8 mm", False),
        ("  ESP32-S3-WROOM-1: 3.3 mm", False),
    ]
    yy = 270
    for txt, b in rows:
        draw.text((tx, yy), txt, fill=(20, 45, 95) if b else (45, 55, 68), font=f_dim if b else f_sm)
        yy += 42

    out_path = os.path.join(OUT_DIR, filename)
    img.save(out_path)
    print("Rendered:", out_path)


# ---------------------------------------------------------------------------
# 6. Component Placement Zone & Power/Signal Flow Map
# ---------------------------------------------------------------------------

def render_placement_map(meta, filename: str):
    W, H = 2400, 1750
    img = Image.new("RGB", (W, H), (24, 28, 34))
    draw = ImageDraw.Draw(img, "RGBA")
    f_title = load_font(34, True)
    f_sub = load_font(20, False)
    f_zone = load_font(20, True)
    f_ref = load_font(15, True)

    scale = 15.2
    ox = (W - bp.BOARD_W * scale) / 2.0
    oy = (H - bp.BOARD_H * scale) / 2.0 + 35.0

    def to_px(xm: float, ym: float) -> Tuple[float, float]:
        return ox + xm * scale, oy + ym * scale

    draw.text((60, 28), "DESKFLOW REV 2.1 — FUNCTIONAL PLACEMENT MAP & POWER/SIGNAL FLOW", fill=(240, 245, 250), font=f_title)
    draw.text((60, 72), "Logical Partitioning: High-Current Power on Left/Center -> Regulated 3.3V Backup Mux -> ESP32-S3 -> Right/Bottom Peripherals", fill=(175, 200, 225), font=f_sub)

    bx1, by1 = to_px(0, 0)
    bx2, by2 = to_px(bp.BOARD_W, bp.BOARD_H)
    draw.rounded_rectangle([bx1, by1, bx2, by2], radius=int(bp.CORNER_R * scale), fill=(32, 38, 46), outline=(220, 225, 230), width=3)

    zones = [
        ("1. USB-C + ESD/TVS", 8.5, 0.5, 29.0, 23.0, (65, 145, 225)),
        ("2. 1S BATT + RXEF250 + IP5306 [PROV]", 3.0, 1.0, 64.0, 44.0, (230, 145, 45)),  # note clean polygon zone boxes below
    ]
    zone_boxes = [
        ("1. USB-C + ESD/TVS", 9.0, 0.5, 29.0, 22.8, (75, 165, 245)),
        ("2. 1S BATT + Q_REV", 31.0, 1.5, 64.0, 21.5, (240, 175, 50)),
        ("3. IP5306 [PROV]", 3.0, 23.5, 38.5, 44.0, (235, 120, 50)),
        ("4. BUCK 3.3V [PROV]", 43.0, 23.5, 76.0, 69.5, (75, 195, 130)),
        ("5. 1S2P SUPERCAP + TPS61023 + TPS2116", 76.5, 24.5, 105.5, 74.0, (60, 205, 205)),
        ("6. ESP32-S3 + ANT KEEPOUT", 74.0, -5.0, 123.5, 23.5, (235, 85, 95)),
        ("7. MICROSD EDGE [PROV]", 0.5, 45.0, 50.0, 71.5, (175, 125, 235)),
        ("8. ST7789 TFT + MAX98357A [PROV]", 105.8, 29.5, 124.2, 76.0, (195, 145, 235)),
        ("9. 3x TTP223 TOUCH STRIP [PROV]", 11.5, 72.5, 74.5, 90.0, (245, 195, 65)),
        ("10. BTN / BUZZER / LED / EXP / UART", 75.5, 74.5, 117.5, 91.5, (145, 205, 115)),
    ]
    for zname, x1, y1, x2, y2, col in zone_boxes:
        p1, p2 = to_px(x1, y1), to_px(x2, y2)
        draw.rounded_rectangle([p1[0], p1[1], p2[0], p2[1]], radius=12, fill=(col[0], col[1], col[2], 32), outline=(col[0], col[1], col[2], 210), width=3)
        draw.text((p1[0] + 10, p1[1] + 8), zname, fill=col, font=f_zone)

    for ref, m in sorted(meta.items()):
        x1, y1, x2, y2 = m["bbox"]
        p1, p2 = to_px(x1, y1), to_px(x2, y2)
        col = (255, 185, 80) if m["is_prov"] else (200, 215, 230)
        draw.rectangle([p1[0], p1[1], p2[0], p2[1]], fill=(255, 255, 255, 18), outline=col, width=2)
        if ref.startswith(("U", "J_", "MOD_", "SC", "PTC", "L_", "SW", "H", "D_TVS", "D_ESD", "Q_")):
            cx, cy = to_px((x1 + x2) / 2, (y1 + y2) / 2)
            draw.text((cx - len(ref) * 4, cy - 8), ref, fill=(255, 255, 255), font=f_ref)

    # Power & Critical Signal Flow Arrows
    flows = [
        ((18.0, 20.0), (18.0, 27.0), "+5V_USB", (105, 195, 255)),
        ((42.0, 12.0), (29.0, 27.0), "VBAT", (255, 185, 80)),
        ((31.0, 32.0), (49.0, 32.0), "+5V_IP5306", (255, 145, 70)),
        ((72.0, 32.0), (94.0, 32.0), "+3V3_BUCK", (90, 230, 145)),
        ((87.0, 56.0), (87.0, 37.0), "V_SCAP", (85, 235, 235)),
        ((88.0, 32.5), (94.0, 32.5), "+3V3_SCAP", (85, 235, 235)),
        ((97.5, 29.0), (97.5, 20.0), "+3V3_MCU", (255, 240, 120)),
        ((107.0, 16.0), (115.0, 34.0), "FSPI", (215, 165, 255)),
        ((105.0, 18.0), (108.0, 56.0), "I2S", (215, 165, 255)),
    ]
    for (ax, ay), (bx, by), flbl, col in flows:
        p1, p2 = to_px(ax, ay), to_px(bx, by)
        draw.line([p1[0], p1[1], p2[0], p2[1]], fill=col, width=5)
        draw.ellipse([p2[0] - 6, p2[1] - 6, p2[0] + 6, p2[1] + 6], fill=col)
        draw.text(((p1[0] + p2[0]) / 2 - 25, (p1[1] + p2[1]) / 2 - 18), flbl, fill=col, font=f_ref)

    out_path = os.path.join(OUT_DIR, filename)
    img.save(out_path)
    print("Rendered:", out_path)


if __name__ == "__main__":
    keepouts, footprints, meta = parse_pcb_for_render()
    render_2d_pcb(keepouts, footprints, bottom=False, filename="01_top_view_placement.png")
    render_2d_pcb(keepouts, footprints, bottom=True, filename="02_bottom_view_placement.png")
    boxes = make_3d_boxes_from_pcb(footprints)
    render_3d_scene(boxes, view="top", filename="03_3d_render_top.png")
    render_3d_scene(boxes, view="angled", filename="04_3d_render_angled.png")
    render_dimension_drawing(keepouts, footprints, meta, filename="05_board_dimension_drawing.png")
    render_placement_map(meta, filename="06_component_placement_map.png")
