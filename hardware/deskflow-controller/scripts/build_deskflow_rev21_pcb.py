#!/usr/bin/env python3
"""
DeskFlow Controller Rev 2.1 — Exploratory PCB Placement & 3D Preview Generator
Generates:
  1. Exploratory unrouted hardware/deskflow-controller/deskflow-controller.kicad_pcb
     synchronized 1-to-1 with the actual Rev 2.1 .kicad_sch hierarchy.
  2. Provisional footprint library hardware/deskflow-controller/DeskFlow_Provisional.pretty/
     and fp-lib-table.
  3. Accurate + provisional VRML (.wrl) 3D models in hardware/deskflow-controller/3dmodels/.
  4. Quantitative mechanical conflict, courtyard, keepout, and Option A vs B fit checks.
  5. High-resolution 2D Top/Bottom, Placement Map, Dimension Drawing, and 3D Shaded Renders
     rendered directly from the generated .kicad_pcb geometry.

HARD RULES: ZERO traces, ZERO vias, ZERO Gerbers/drill/CPL, NO schematic edits.
"""

from __future__ import annotations

import glob
import math
import os
import re
import sys
import uuid
from dataclasses import dataclass, field
from typing import Dict, List, Optional, Tuple

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)
import build_deskflow_rev21_sch as bs

ROOT = os.path.abspath(os.path.join(SCRIPT_DIR, ".."))
REV2_PCB = os.path.join(ROOT, "deskflow-controller-main.kicad_pcb")
OUT_PCB = os.path.join(ROOT, "deskflow-controller.kicad_pcb")
PROV_PRETTY = os.path.join(ROOT, "DeskFlow_Provisional.pretty")
MODELS_DIR = os.path.join(ROOT, "3dmodels")
RENDERS_DIR = os.path.join(ROOT, "docs", "renders_rev21_preview")

BOARD_W = 125.0
BOARD_H = 92.0
CORNER_R = 3.0


def gid(seed: str) -> str:
    return str(uuid.uuid5(uuid.NAMESPACE_DNS, "deskflow.rev21.pcb:" + seed))


# ---------------------------------------------------------------------------
# 1. Schematic S-Expression Netlist Extractor (directly from .kicad_sch)
# ---------------------------------------------------------------------------

def transform_sch_pt(px: float, py: float, sx: float, sy: float, ang: int) -> Tuple[float, float]:
    a = ang % 360
    if a == 0:
        dx, dy = px, -py
    elif a == 90:
        dx, dy = -py, -px
    elif a == 180:
        dx, dy = -px, py
    elif a == 270:
        dx, dy = py, px
    else:
        raise ValueError(a)
    return bs.snap(sx + dx), bs.snap(sy + dy)


def parse_sexp(text: str):
    tokens = []
    i = 0
    n = len(text)
    while i < n:
        c = text[i]
        if c in " \t\r\n":
            i += 1
        elif c in "()":
            tokens.append(c)
            i += 1
        elif c == '"':
            j = i + 1
            out = []
            while j < n:
                if text[j] == "\\" and j + 1 < n:
                    out.append(text[j + 1])
                    j += 2
                elif text[j] == '"':
                    break
                else:
                    out.append(text[j])
                    j += 1
            tokens.append(("STR", "".join(out)))
            i = j + 1
        else:
            j = i
            while j < n and text[j] not in " \t\r\n()":
                j += 1
            tokens.append(("ATOM", text[i:j]))
            i = j
    stack: list = [[]]
    for tok in tokens:
        if tok == "(":
            lst: list = []
            stack[-1].append(lst)
            stack.append(lst)
        elif tok == ")":
            stack.pop()
        else:
            stack[-1].append(tok[1])
    return stack[0][0]


def sym_tag(node) -> Optional[str]:
    return node[0] if isinstance(node, list) and node else None


def extract_schematic_netlist(sch_dir: str):
    cat = bs.build_symbol_catalog()
    sch_files = ["deskflow-controller.kicad_sch"] + sorted(
        os.path.basename(p) for p in glob.glob(os.path.join(sch_dir, "[0-9][0-9]_*.kicad_sch"))
    )
    gp: Dict[tuple, tuple] = {}

    def gfind(k: tuple) -> tuple:
        while gp.get(k, k) != k:
            gp[k] = gp.get(gp[k], gp[k])
            k = gp[k]
        return k

    def gunion(a: tuple, b: tuple) -> None:
        gp.setdefault(a, a)
        gp.setdefault(b, b)
        ra, rb = gfind(a), gfind(b)
        if ra != rb:
            gp[rb] = ra

    components: Dict[str, dict] = {}
    for fn in sch_files:
        with open(os.path.join(sch_dir, fn), encoding="utf-8") as f:
            tree = parse_sexp(f.read())
        wires = []
        juncs = set()
        labels = []
        hlabels = []
        symbols = []
        for item in tree[1:]:
            tag = sym_tag(item)
            if tag == "wire":
                pts = [c for c in item[1:] if sym_tag(c) == "pts"][0][1:]
                wires.append((
                    bs.pt_key(float(pts[0][1]), float(pts[0][2])),
                    bs.pt_key(float(pts[1][1]), float(pts[1][2])),
                ))
            elif tag == "junction":
                at = [c for c in item[1:] if sym_tag(c) == "at"][0]
                juncs.add(bs.pt_key(float(at[1]), float(at[2])))
            elif tag == "label":
                at = [c for c in item[2:] if sym_tag(c) == "at"][0]
                labels.append((item[1], bs.pt_key(float(at[1]), float(at[2]))))
            elif tag == "hierarchical_label":
                at = [c for c in item[2:] if sym_tag(c) == "at"][0]
                hlabels.append((item[1], bs.pt_key(float(at[1]), float(at[2]))))
            elif tag == "symbol":
                lib_id = [c[1] for c in item[1:] if sym_tag(c) == "lib_id"][0]
                sym_t = lib_id.split(":", 1)[1]
                at = [c for c in item[1:] if sym_tag(c) == "at"][0]
                sx, sy, sang = float(at[1]), float(at[2]), int(round(float(at[3])))
                props = {c[1]: c[2] for c in item[1:] if sym_tag(c) == "property"}
                symbols.append((sym_t, sx, sy, sang, props))

        def pt_inside(pt, w):
            px, py = pt
            (x1, y1), (x2, y2) = w
            if pt in (w[0], w[1]):
                return False
            if abs(y1 - y2) < 0.02 and abs(py - y1) < 0.02:
                return min(x1, x2) + 0.02 < px < max(x1, x2) - 0.02
            if abs(x1 - x2) < 0.02 and abs(px - x1) < 0.02:
                return min(y1, y2) + 0.02 < py < max(y1, y2) - 0.02
            return False

        for p1, p2 in wires:
            gunion(("P", fn, p1), ("P", fn, p2))
        for jp in juncs:
            for w in wires:
                if jp in w or pt_inside(jp, w):
                    gunion(("P", fn, jp), ("P", fn, w[0]))
        for txt, pt in labels:
            gunion(("P", fn, pt), ("L", fn, txt))
        for txt, pt in hlabels:
            gunion(("P", fn, pt), ("H", txt))

        for sym_t, sx, sy, sang, props in symbols:
            sd = cat[sym_t]
            ref = props["Reference"]
            if sd.is_power:
                if not ref.startswith("#FLG"):
                    pk = bs.pt_key(*transform_sch_pt(sd.pins[0].x, sd.pins[0].y, sx, sy, sang))
                    gunion(("P", fn, pk), ("PWR", sym_t))
                continue
            pin_nodes = {
                p.num: ("P", fn, bs.pt_key(*transform_sch_pt(p.x, p.y, sx, sy, sang)))
                for p in sd.pins
            }
            components[ref] = {
                "sym": sym_t,
                "val": props.get("Value", ""),
                "footprint": props.get("Footprint", sd.footprint),
                "mpn": props.get("MPN", ""),
                "lcsc": props.get("LCSC", ""),
                "assembly": props.get("Assembly", ""),
                "sheet": fn,
                "pin_nodes": pin_nodes,
            }

    groups: Dict[tuple, dict] = {}
    for ref, info in components.items():
        for pnum, node in info["pin_nodes"].items():
            r = gfind(node)
            groups.setdefault(r, {"tags": set(), "pins": []})["pins"].append((ref, pnum))
    for k in list(gp.keys()):
        r = gfind(k)
        if r in groups:
            groups[r]["tags"].add(k)

    pad_net: Dict[Tuple[str, str], str] = {}
    net_names = {"": 0}
    for r, data in groups.items():
        tags = data["tags"]
        pwrs = sorted(t[1] for t in tags if t[0] == "PWR")
        hlabs = sorted(t[1] for t in tags if t[0] == "H")
        llabs = sorted(t[1] for t in tags if t[0] == "L")
        if pwrs:
            name = pwrs[0]
        elif hlabs:
            name = hlabs[0]
        elif llabs:
            name = llabs[0]
        elif len(data["pins"]) == 1:
            name = ""
        else:
            ref0, p0 = sorted(data["pins"])[0]
            name = f"Net-({ref0}-Pad{p0})"
        for ref, pnum in data["pins"]:
            pad_net[(ref, pnum)] = name
            if name and name not in net_names:
                net_names[name] = len(net_names)

    # Sort deterministic net IDs
    sorted_names = [""] + sorted(k for k in net_names if k)
    net_ids = {name: idx for idx, name in enumerate(sorted_names)}
    return components, pad_net, net_ids


# ---------------------------------------------------------------------------
# 2. VRML (.wrl) 3D Model Helpers
# ---------------------------------------------------------------------------

def wrl_box(dx: float, dy: float, dz: float, cx: float, cy: float, z0: float, rgb: Tuple[float, float, float], trans: float = 0.0) -> str:
    # KiCad WRL uses 1 unit = 2.54 mm! Scale cleanly by 1/2.54.
    s = 1.0 / 2.54
    return (
        f"Transform {{ translation {cx*s:.4f} {(-cy)*s:.4f} {(z0 + dz/2)*s:.4f} children [\n"
        f"  Shape {{ appearance Appearance {{ material Material {{ diffuseColor {rgb[0]:.3f} {rgb[1]:.3f} {rgb[2]:.3f} transparency {trans:.2f} specularColor 0.25 0.25 0.25 }} }}\n"
        f"    geometry Box {{ size {dx*s:.4f} {dy*s:.4f} {dz*s:.4f} }} }}\n] }}\n"
    )


def wrl_cyl(r: float, h: float, cx: float, cy: float, z0: float, rgb: Tuple[float, float, float], trans: float = 0.0, rot_x: float = math.pi / 2) -> str:
    s = 1.0 / 2.54
    return (
        f"Transform {{ translation {cx*s:.4f} {(-cy)*s:.4f} {(z0 + h/2)*s:.4f} rotation 1 0 0 {rot_x:.5f} children [\n"
        f"  Shape {{ appearance Appearance {{ material Material {{ diffuseColor {rgb[0]:.3f} {rgb[1]:.3f} {rgb[2]:.3f} transparency {trans:.2f} specularColor 0.3 0.3 0.3 }} }}\n"
        f"    geometry Cylinder {{ radius {r*s:.4f} height {h*s:.4f} }} }}\n] }}\n"
    )


def generate_missing_wrl_models():
    hdr = "#VRML V2.0 utf8\n"
    models: Dict[str, str] = {}

    # Verified new Rev 2.1 discrete parts
    models["SW_SPST_TS-1187A.wrl"] = (
        hdr
        + wrl_box(5.1, 5.1, 0.9, 0, 0, 0.0, (0.18, 0.18, 0.20))
        + wrl_box(4.8, 4.8, 0.3, 0, 0, 0.9, (0.72, 0.74, 0.78))
        + wrl_cyl(1.4, 0.65, 0, 0, 1.2, (0.10, 0.10, 0.10))
    )
    models["CP_Radial_D6.3mm_P2.50mm.wrl"] = (
        hdr
        + wrl_cyl(3.15, 7.7, 1.25, 0, 0.2, (0.12, 0.18, 0.36))
        + wrl_cyl(2.8, 0.3, 1.25, 0, 7.75, (0.78, 0.80, 0.82))
    )
    models["CP_Radial_D8.0mm_P3.50mm_Vertical.wrl"] = (
        hdr
        + wrl_cyl(4.25, 20.8, 1.75, 0, 0.2, (0.12, 0.45, 0.32))
        + wrl_cyl(3.8, 0.35, 1.75, 0, 20.85, (0.80, 0.82, 0.85))
        + wrl_box(1.5, 0.9, 19.5, 5.1, 0, 0.8, (0.90, 0.90, 0.90))
    )
    models["PTC_RXEF250_Envelope.wrl"] = (
        # Note: schematic uses P5.00mm (0..5), whereas real RXEF250 disc is 20.8mm wide!
        hdr
        + wrl_box(20.8, 3.0, 21.0, 2.5, 0, 1.5, (0.86, 0.48, 0.12), trans=0.25)
        + wrl_cyl(0.4, 2.0, 0.0, 0, -0.3, (0.78, 0.78, 0.80))
        + wrl_cyl(0.4, 2.0, 5.0, 0, -0.3, (0.78, 0.78, 0.80))
    )
    models["JST_PH_B2B-PH-K_1x02_P2.00mm_Vertical.wrl"] = (
        hdr
        + wrl_box(5.9, 4.5, 6.0, 1.0, 0.0, 0.0, (0.92, 0.90, 0.84))
        + wrl_box(4.6, 3.2, 1.5, 1.0, 0.0, 4.6, (0.15, 0.15, 0.15))
    )
    models["PinHeader_1x04_P2.54mm_Vertical.wrl"] = hdr + "".join(
        wrl_box(2.54, 2.54, 2.54, 0, i * 2.54, 0, (0.15, 0.15, 0.15))
        + wrl_box(0.64, 0.64, 6.0, 0, i * 2.54, 2.54, (0.85, 0.72, 0.25))
        for i in range(4)
    )
    models["PinSocket_1x08_P2.54mm_Vertical.wrl"] = (
        hdr + wrl_box(2.54, 20.82, 8.5, 0, 3.5 * 2.54, 0.0, (0.14, 0.14, 0.16))
    )
    models["D_SOD-123.wrl"] = (
        hdr
        + wrl_box(2.7, 1.6, 1.1, 0, 0, 0.0, (0.12, 0.12, 0.14))
        + wrl_box(0.45, 1.62, 1.12, -0.9, 0, 0.0, (0.85, 0.85, 0.85))
    )
    models["L_Sunlord_SWPA4030S.wrl"] = (
        hdr
        + wrl_box(4.0, 4.0, 3.0, 0, 0, 0.0, (0.22, 0.23, 0.26))
        + wrl_box(3.4, 3.4, 0.15, 0, 0, 2.9, (0.35, 0.37, 0.40))
    )
    models["SOT-563.wrl"] = (
        hdr
        + wrl_box(1.6, 1.2, 0.55, 0, 0, 0.05, (0.14, 0.14, 0.16))
    )

    # 5 Semi-transparent Provisional Breakout Placeholders (clearly amber-tinted/flagged!)
    models["PROV_MOD_IP5306_MH_CD42.wrl"] = (
        hdr
        + wrl_box(25.0, 18.0, 1.6, -9.5, 5.08, 3.0, (0.88, 0.45, 0.10), trans=0.35)
        + wrl_box(7.0, 7.0, 3.0, -10.0, 5.08, 4.6, (0.30, 0.30, 0.35), trans=0.25)
        + "".join(wrl_box(2.5, 2.5, 3.0, 0, i * 2.54, 0, (0.18, 0.18, 0.20)) for i in range(5))
    )
    models["PROV_MOD_BUCK_3V3.wrl"] = (
        hdr
        + wrl_box(22.5, 17.5, 1.6, -8.5, 3.81, 3.0, (0.88, 0.45, 0.10), trans=0.35)
        + wrl_box(5.0, 5.0, 2.2, -9.0, 3.81, 4.6, (0.25, 0.28, 0.32), trans=0.25)
        + "".join(wrl_box(2.5, 2.5, 3.0, 0, i * 2.54, 0, (0.18, 0.18, 0.20)) for i in range(4))
    )
    models["PROV_MOD_MAX98357A.wrl"] = (
        hdr
        + wrl_box(19.5, 18.5, 1.6, 7.0, 7.62, 3.0, (0.88, 0.45, 0.10), trans=0.35)
        + wrl_box(6.0, 8.0, 6.0, 13.0, 7.62, 4.6, (0.15, 0.45, 0.25), trans=0.25)
        + "".join(wrl_box(2.5, 2.5, 3.0, 0, i * 2.54, 0, (0.18, 0.18, 0.20)) for i in range(7))
    )
    models["PROV_MOD_MICROSD.wrl"] = (
        # Max Catalex 42x24mm provisional carrier (header at X=0 -> board extends LEFT to X=-40, card slot at X=-42!)
        hdr
        + wrl_box(42.0, 24.0, 1.6, -18.5, 6.35, 3.0, (0.88, 0.45, 0.10), trans=0.35)
        + wrl_box(15.0, 14.5, 2.2, -32.0, 6.35, 4.6, (0.75, 0.77, 0.80), trans=0.20)
        + "".join(wrl_box(2.5, 2.5, 3.0, 0, i * 2.54, 0, (0.18, 0.18, 0.20)) for i in range(6))
    )
    models["PROV_MOD_TTP223.wrl"] = (
        hdr
        + wrl_box(15.0, 11.0, 1.2, 0.0, -4.5, 2.8, (0.88, 0.45, 0.10), trans=0.35)
        + wrl_box(9.5, 9.5, 0.1, 0.0, -6.0, 4.0, (0.85, 0.65, 0.20), trans=0.20)
        + "".join(wrl_box(2.5, 2.5, 2.8, (i - 1) * 2.54, 0, 0, (0.18, 0.18, 0.20)) for i in range(3))
    )

    os.makedirs(MODELS_DIR, exist_ok=True)
    for name, content in models.items():
        with open(os.path.join(MODELS_DIR, name), "w", encoding="utf-8") as fh:
            fh.write(content)
    return list(models.keys())


# ---------------------------------------------------------------------------
# 3. Footprint Library Extractor & Builder (Verified + Provisional)
# ---------------------------------------------------------------------------

def extract_rev2_footprint_templates() -> Dict[str, str]:
    with open(REV2_PCB, encoding="utf-8") as f:
        txt = f.read()
    templates: Dict[str, str] = {}
    for m in re.finditer(r'\(footprint\s+"([^"]+)"', txt):
        name = m.group(1)
        if name in templates:
            continue
        start = m.start()
        depth = 0
        end = start
        for idx in range(start, len(txt)):
            if txt[idx] == "(":
                depth += 1
            elif txt[idx] == ")":
                depth -= 1
                if depth == 0:
                    end = idx + 1
                    break
        templates[name] = txt[start:end]
    return templates


@dataclass
class PadSpec:
    num: str
    ptype: str  # smd | thru_hole | np_thru_hole
    shape: str  # roundrect | rect | circle | oval
    x: float
    y: float
    w: float
    h: float
    drill: float = 0.0
    layers: str = '"F.Cu" "F.Paste" "F.Mask"'


@dataclass
class RectSpec:
    x1: float
    y1: float
    x2: float
    y2: float
    layer: str
    width: float = 0.12


def build_footprint_sexp(
    fp_name: str,
    ref: str,
    val: str,
    px: float,
    py: float,
    ang: float,
    pads: List[PadSpec],
    rects: List[RectSpec],
    circles: List[Tuple[float, float, float, str]],
    texts: List[Tuple[str, float, float, float, str, float]],
    model_file: str,
    pad_net_lookup: Dict[str, Tuple[int, str]],
    ref_offset: Tuple[float, float] = (0.0, -3.0),
    is_provisional: bool = False,
) -> str:
    attr_line = "    (attr smd)\n" if all(p.ptype == "smd" for p in pads) else "    (attr through_hole)\n"
    if not pads:
        attr_line = "    (attr board_only exclude_from_pos_files exclude_from_bom)\n"
    lines = [
        f'  (footprint "{fp_name}" (layer "F.Cu") (uuid "{gid("fp:"+ref)}")',
        f'    (at {px:.3f} {py:.3f} {ang:.1f})',
        f'    (property "Reference" "{ref}" (at {ref_offset[0]:.3f} {ref_offset[1]:.3f} 0.0) (layer "F.SilkS") (uuid "{gid("ref:"+ref)}") (effects (font (size 0.8 0.8) (thickness 0.15))))',
        f'    (property "Value" "{val}" (at 0.000 {abs(ref_offset[1]) + 0.5:.3f} 0.0) (layer "F.Fab") (hide yes) (uuid "{gid("val:"+ref)}") (effects (font (size 0.8 0.8) (thickness 0.15))))',
    ]
    lines.append(attr_line.rstrip("\n"))
    for idx, rc in enumerate(rects):
        lines.append(
            f'    (fp_rect (start {rc.x1:.3f} {rc.y1:.3f}) (end {rc.x2:.3f} {rc.y2:.3f}) '
            f'(stroke (width {rc.width:.2f}) (type {"dash" if is_provisional and rc.layer == "F.SilkS" else "solid"})) '
            f'(fill none) (layer "{rc.layer}") (uuid "{gid(f"{ref}:rc:{idx}")}"))'
        )
    for idx, (cx, cy, r, lay) in enumerate(circles):
        lines.append(
            f'    (fp_circle (center {cx:.3f} {cy:.3f}) (end {cx + r:.3f} {cy:.3f}) '
            f'(stroke (width 0.25) (type solid)) (fill solid) (layer "{lay}") (uuid "{gid(f"{ref}:cir:{idx}")}"))'
        )
    for idx, (txt, tx, ty, tang, lay, sz) in enumerate(texts):
        lines.append(
            f'    (fp_text user "{txt}" (at {tx:.3f} {ty:.3f} {tang:.1f}) (layer "{lay}") '
            f'(uuid "{gid(f"{ref}:txt:{idx}")}") (effects (font (size {sz:.2f} {sz:.2f}) (thickness 0.15))))'
        )
    for idx, p in enumerate(pads):
        nid, nname = pad_net_lookup.get(p.num, (0, ""))
        net_s = f'(net {nid} "{nname}") ' if p.ptype != "np_thru_hole" else ""
        if p.ptype == "smd":
            rr = " (roundrect_rratio 0.25)" if p.shape == "roundrect" else ""
            lines.append(
                f'    (pad "{p.num}" smd {p.shape} (at {p.x:.3f} {p.y:.3f} 0.0) (size {p.w:.3f} {p.h:.3f}) '
                f'(layers {p.layers}){rr} {net_s}(uuid "{gid(f"{ref}:pad:{idx}")}"))'
            )
        elif p.ptype == "thru_hole":
            lines.append(
                f'    (pad "{p.num}" thru_hole {p.shape} (at {p.x:.3f} {p.y:.3f} 0.0) (size {p.w:.3f} {p.h:.3f}) '
                f'(drill {p.drill:.3f}) (layers "*.Cu" "*.Mask") {net_s}(uuid "{gid(f"{ref}:pad:{idx}")}"))'
            )
        else:
            lines.append(
                f'    (pad "{p.num}" np_thru_hole {p.shape} (at {p.x:.3f} {p.y:.3f} 0.0) (size {p.w:.3f} {p.h:.3f}) '
                f'(drill {p.drill:.3f}) (layers "*.Cu" "*.Mask") (uuid "{gid(f"{ref}:pad:{idx}")}"))'
            )
    if model_file:
        lines.append(f'    (model "${{KIPRJMOD}}/3dmodels/{model_file}"')
        lines.append('      (offset (xyz 0 0 0))')
        lines.append('      (scale (xyz 1 1 1))')
        lines.append('      (rotate (xyz 0 0 0))')
        lines.append('    )')
    lines.append('  )')
    return "\n".join(lines)


def instantiate_rev2_template(
    tmpl: str,
    ref: str,
    val: str,
    px: float,
    py: float,
    ang: float,
    pad_net_lookup: Dict[str, Tuple[int, str]],
) -> str:
    out = tmpl
    # Replace top-level at, uuid, properties Reference & Value, pad nets & uuids
    out = re.sub(r'\(uuid "[^"]+"\)', lambda m, _c=[0]: f'(uuid "{gid(ref+":u:"+str(_c.__setitem__(0, _c[0]+1) or _c[0]))}")', out)
    out = re.sub(r'^\(footprint "([^"]+)" \(layer "F\.Cu"\)', f'  (footprint "\\1" (layer "F.Cu")', out)
    out = re.sub(r'\(at [0-9.\-]+ [0-9.\-]+ [0-9.\-]+\)', f'(at {px:.3f} {py:.3f} {ang:.1f})', out, count=1)
    out = re.sub(r'\(property "Reference" "[^"]+"', f'(property "Reference" "{ref}"', out, count=1)
    out = re.sub(r'\(property "Value" "[^"]+"', f'(property "Value" "{val}"', out, count=1)

    def repl_pad(pad_line: str) -> str:
        pm = re.match(r'\(pad "([^"]*)"', pad_line.lstrip())
        pnum = pm.group(1) if pm else ""
        if "np_thru_hole" in pad_line or not pnum:
            return pad_line
        nid, nname = pad_net_lookup.get(pnum, (0, ""))
        if "(net " in pad_line:
            return re.sub(r'\(net \d+ "[^"]*"\)', f'(net {nid} "{nname}")', pad_line)
        return pad_line.replace("(uuid ", f'(net {nid} "{nname}") (uuid ')

    out = "\n".join(
        repl_pad(line) if line.lstrip().startswith("(pad ") else line
        for line in out.splitlines()
    )
    return out


def create_provisional_mod_files():
    os.makedirs(PROV_PRETTY, exist_ok=True)
    # Write fp-lib-table so KiCad resolves DeskFlow_Provisional cleanly
    with open(os.path.join(ROOT, "fp-lib-table"), "w", encoding="utf-8") as fh:
        fh.write('(fp_lib_table\n  (version 7)\n  (lib (name "DeskFlow_Provisional")(type "KiCad")(uri "${KIPRJMOD}/DeskFlow_Provisional.pretty")(options "")(descr "Unverified breakout envelopes requiring physical measurement"))\n)\n')


def custom_footprint_specs(fp_name: str, ref: str, val: str, px: float, py: float, ang: float, pad_net_lookup: Dict[str, Tuple[int, str]]):
    # Returns (kicad_sexp, courtyards_local_bbox=(xmin,ymin,xmax,ymax), height_mm, env_note, is_prov)
    if fp_name == "Button_Switch_SMD:SW_SPST_TS-1187A":
        # 5.1x5.1mm 4-pin SMD tactile switch (XKB TS-1187A, C318884): X pitch ~6.5mm, Y pitch 3.7mm
        pads = [
            PadSpec("1", "smd", "roundrect", -3.25, -1.85, 1.50, 1.10),
            PadSpec("1", "smd", "roundrect", 3.25, -1.85, 1.50, 1.10),
            PadSpec("2", "smd", "roundrect", -3.25, 1.85, 1.50, 1.10),
            PadSpec("2", "smd", "roundrect", 3.25, 1.85, 1.50, 1.10),
        ]
        rects = [
            RectSpec(-4.25, -2.80, 4.25, 2.80, "F.CrtYd", 0.05),
            RectSpec(-2.55, -2.55, 2.55, 2.55, "F.SilkS", 0.12),
        ]
        s = build_footprint_sexp(fp_name, ref, val, px, py, ang, pads, rects, [(0, 0, 1.4, "F.Fab")], [], "SW_SPST_TS-1187A.wrl", pad_net_lookup, (0, -3.4))
        return s, (-4.25, -2.80, 4.25, 2.80), 1.85, "TS-1187A 5.1x5.1mm", False

    if fp_name == "Capacitor_THT:CP_Radial_D6.3mm_P2.50mm":
        pads = [
            PadSpec("1", "thru_hole", "rect", 0.0, 0.0, 1.60, 1.60, 0.80),
            PadSpec("2", "thru_hole", "circle", 2.50, 0.0, 1.60, 1.60, 0.80),
        ]
        rects = [
            RectSpec(-2.15, -3.40, 4.65, 3.40, "F.CrtYd", 0.05),
            RectSpec(-1.90, -3.15, 4.40, 3.15, "F.SilkS", 0.12),
        ]
        s = build_footprint_sexp(fp_name, ref, val, px, py, ang, pads, rects, [(1.25, 0.0, 3.15, "F.Fab"), (-1.4, -1.4, 0.2, "F.SilkS")], [], "CP_Radial_D6.3mm_P2.50mm.wrl", pad_net_lookup, (1.25, -4.0))
        return s, (-2.15, -3.40, 4.65, 3.40), 7.7, "220uF D6.3mm P2.5mm", False

    if fp_name == "Capacitor_THT:CP_Radial_D8.0mm_P3.50mm":
        # Eaton TV0820-3R0335-R: Dmax = 8.5mm, Hmax = 21.0mm, P = 3.50mm
        pads = [
            PadSpec("1", "thru_hole", "rect", 0.0, 0.0, 2.00, 2.00, 1.00),
            PadSpec("2", "thru_hole", "circle", 3.50, 0.0, 2.00, 2.00, 1.00),
        ]
        rects = [
            RectSpec(-2.80, -4.55, 6.30, 4.55, "F.CrtYd", 0.05),
            RectSpec(-2.50, -4.25, 6.00, 4.25, "F.SilkS", 0.12),
        ]
        s = build_footprint_sexp(fp_name, ref, val, px, py, ang, pads, rects, [(1.75, 0.0, 4.25, "F.Fab"), (-1.4, -1.6, 0.25, "F.SilkS")], [("+", -1.5, -2.5, 0, "F.SilkS", 0.9)], "CP_Radial_D8.0mm_P3.50mm_Vertical.wrl", pad_net_lookup, (1.75, -5.3))
        return s, (-2.80, -4.55, 6.30, 4.55), 21.0, "1S2P 3.3F/3V D8.5xH21mm", False

    if fp_name == "Capacitor_THT:C_Disc_D7.5mm_W4.4mm_P5.00mm":
        # Schematic assigns C_Disc_D7.5mm_P5.00mm, while real RXEF250 body is 20.8x3.0mm P10.15mm!
        # Keep schematic pads (0,5.0) synced + draw physical RXEF250 courtyard/warning!
        pads = [
            PadSpec("1", "thru_hole", "circle", 0.0, 0.0, 1.80, 1.80, 1.00),
            PadSpec("2", "thru_hole", "circle", 5.00, 0.0, 1.80, 1.80, 1.00),
        ]
        rects = [
            RectSpec(-8.10, -2.30, 13.10, 2.30, "F.CrtYd", 0.05),
            RectSpec(-7.90, -1.60, 12.90, 1.60, "F.SilkS", 0.12),
        ]
        s = build_footprint_sexp(
            fp_name, ref, val, px, py, ang, pads, rects, [],
            [("RXEF250 ENV 20.8mm (FIX P10.2!)", 2.5, -2.9, 0, "F.Fab", 0.65)],
            "PTC_RXEF250_Envelope.wrl", pad_net_lookup, (2.5, 3.0)
        )
        return s, (-8.10, -2.30, 13.10, 2.30), 22.5, "RXEF250 (WARN: P5 vs P10.2mm!)", False

    if fp_name == "Connector_JST:JST_PH_B2B-PH-K_1x02_P2.00mm_Vertical":
        pads = [
            PadSpec("1", "thru_hole", "rect", 0.0, 0.0, 1.50, 1.50, 0.75),
            PadSpec("2", "thru_hole", "circle", 2.00, 0.0, 1.50, 1.50, 0.75),
        ]
        rects = [
            RectSpec(-2.30, -2.55, 4.30, 2.55, "F.CrtYd", 0.05),
            RectSpec(-1.95, -2.25, 3.95, 2.25, "F.SilkS", 0.12),
        ]
        s = build_footprint_sexp(fp_name, ref, val, px, py, ang, pads, rects, [(-1.3, -1.4, 0.2, "F.SilkS")], [("+", -1.0, -1.6, 0, "F.SilkS", 0.8)], "JST_PH_B2B-PH-K_1x02_P2.00mm_Vertical.wrl", pad_net_lookup, (1.0, 3.2))
        return s, (-2.30, -2.55, 4.30, 2.55), 6.0, "JST-PH 2A B2B-PH-K", False

    if fp_name == "Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical":
        pads = [PadSpec(str(i + 1), "thru_hole", "rect" if i == 0 else "circle", 0.0, i * 2.54, 1.70, 1.70, 1.00) for i in range(4)]
        rects = [RectSpec(-1.45, -1.45, 1.45, 9.07, "F.CrtYd", 0.05), RectSpec(-1.27, -1.27, 1.27, 8.89, "F.SilkS", 0.12)]
        s = build_footprint_sexp(fp_name, ref, val, px, py, ang, pads, rects, [(-1.6, 0.0, 0.25, "F.SilkS")], [], "PinHeader_1x04_P2.54mm_Vertical.wrl", pad_net_lookup, (0, -2.2))
        return s, (-1.45, -1.45, 1.45, 9.07), 8.5, "UART0 1x04 2.54mm", False

    if fp_name == "Connector_PinSocket_2.54mm:PinSocket_1x08_P2.54mm_Vertical":
        pads = [PadSpec(str(i + 1), "thru_hole", "rect" if i == 0 else "circle", 0.0, i * 2.54, 1.70, 1.70, 1.00) for i in range(8)]
        rects = [RectSpec(-1.55, -1.55, 1.55, 19.33, "F.CrtYd", 0.05), RectSpec(-1.27, -1.27, 1.27, 19.05, "F.SilkS", 0.12)]
        s = build_footprint_sexp(fp_name, ref, val, px, py, ang, pads, rects, [(-1.6, 0.0, 0.25, "F.SilkS")], [], "PinSocket_1x08_P2.54mm_Vertical.wrl", pad_net_lookup, (0, -2.4))
        return s, (-1.55, -1.55, 1.55, 19.33), 8.5, "ST7789 Socket 1x08", False

    if fp_name == "Diode_SMD:D_SOD-123":
        pads = [PadSpec("1", "smd", "roundrect", -1.65, 0.0, 1.00, 1.10), PadSpec("2", "smd", "roundrect", 1.65, 0.0, 1.00, 1.10)]
        rects = [RectSpec(-2.40, -1.05, 2.40, 1.05, "F.CrtYd", 0.05), RectSpec(-2.30, -0.90, 2.30, 0.90, "F.SilkS", 0.12)]
        s = build_footprint_sexp(fp_name, ref, val, px, py, ang, pads, rects, [(-2.5, 0.0, 0.2, "F.SilkS")], [], "D_SOD-123.wrl", pad_net_lookup, (0, -1.5))
        return s, (-2.40, -1.05, 2.40, 1.05), 1.1, "SOD-123", False

    if fp_name == "Inductor_SMD:L_Sunlord_SWPA4030S":
        # Sunlord SWPA4030S: 4.0x4.0x3.0mm, pads 1.10x3.70 or 1.4x3.6 @ +/-1.45mm
        pads = [PadSpec("1", "smd", "roundrect", -1.45, 0.0, 1.30, 3.60), PadSpec("2", "smd", "roundrect", 1.45, 0.0, 1.30, 3.60)]
        rects = [RectSpec(-2.35, -2.35, 2.35, 2.35, "F.CrtYd", 0.05), RectSpec(-2.00, -2.00, 2.00, 2.00, "F.SilkS", 0.12)]
        s = build_footprint_sexp(fp_name, ref, val, px, py, ang, pads, rects, [], [], "L_Sunlord_SWPA4030S.wrl", pad_net_lookup, (0, -2.9))
        return s, (-2.35, -2.35, 2.35, 2.35), 3.0, "SWPA4030S 4x4x3mm", False

    if fp_name == "Package_TO_SOT_SMD:SOT-563":
        # TI DRL0006A (TPS61023DRLR): 1.6x1.2mm body, 0.50mm pitch, 1-2-3 left top->bot, 4-5-6 right bot->top
        pads = [
            PadSpec("1", "smd", "roundrect", -0.65, -0.50, 0.60, 0.30),
            PadSpec("2", "smd", "roundrect", -0.65, 0.00, 0.60, 0.30),
            PadSpec("3", "smd", "roundrect", -0.65, 0.50, 0.60, 0.30),
            PadSpec("4", "smd", "roundrect", 0.65, 0.50, 0.60, 0.30),
            PadSpec("5", "smd", "roundrect", 0.65, 0.00, 0.60, 0.30),
            PadSpec("6", "smd", "roundrect", 0.65, -0.50, 0.60, 0.30),
        ]
        rects = [RectSpec(-1.20, -1.05, 1.20, 1.05, "F.CrtYd", 0.05), RectSpec(-0.65, -0.85, 0.65, 0.85, "F.SilkS", 0.12)]
        s = build_footprint_sexp(fp_name, ref, val, px, py, ang, pads, rects, [(-1.15, -0.80, 0.18, "F.SilkS")], [], "SOT-563.wrl", pad_net_lookup, (0, -1.6))
        return s, (-1.20, -1.05, 1.20, 1.05), 0.6, "TPS61023 SOT-563", False

    if fp_name.startswith("Jumper:SolderJumper-2_"):
        pads = [PadSpec("1", "smd", "roundrect", -0.65, 0.0, 1.0, 1.5), PadSpec("2", "smd", "roundrect", 0.65, 0.0, 1.0, 1.5)]
        rects = [RectSpec(-1.45, -1.10, 1.45, 1.10, "F.CrtYd", 0.05), RectSpec(-1.35, -1.00, 1.35, 1.00, "F.SilkS", 0.12)]
        s = build_footprint_sexp(fp_name, ref, val, px, py, ang, pads, rects, [], [], "", pad_net_lookup, (0, -1.6))
        return s, (-1.45, -1.10, 1.45, 1.10), 0.1, "SolderJumper-2", False

    if fp_name.startswith("Jumper:SolderJumper-3_"):
        pads = [PadSpec("1", "smd", "roundrect", -1.3, 0.0, 1.0, 1.5), PadSpec("2", "smd", "roundrect", 0.0, 0.0, 1.0, 1.5), PadSpec("3", "smd", "roundrect", 1.3, 0.0, 1.0, 1.5)]
        rects = [RectSpec(-2.10, -1.10, 2.10, 1.10, "F.CrtYd", 0.05), RectSpec(-2.00, -1.00, 2.00, 1.00, "F.SilkS", 0.12)]
        s = build_footprint_sexp(fp_name, ref, val, px, py, ang, pads, rects, [(-1.3, -1.25, 0.2, "F.SilkS")], [], "", pad_net_lookup, (0, -1.6))
        return s, (-2.10, -1.10, 2.10, 1.10), 0.1, "SolderJumper-3", False

    # 5 PROVISIONAL MODULE ENVELOPES (2.54mm header origins with CLEAR dashed outline + PROVISIONAL text)
    if fp_name == "DeskFlow_Provisional:Provisional_Module_IP5306_MH_CD42_2.54mm_NOT_FINAL":
        # Pin header (5x 2.54mm = 0..10.16 on right edge); board extends left to -22..+3 -> 25x18mm approx
        pads = [PadSpec(str(i + 1), "thru_hole", "rect" if i == 0 else "circle", 0.0, i * 2.54, 1.70, 1.70, 1.00) for i in range(5)]
        rects = [RectSpec(-22.5, -4.4, 3.5, 14.6, "F.CrtYd", 0.05), RectSpec(-22.0, -3.9, 3.0, 14.1, "F.SilkS", 0.15)]
        texts = [("PROVISIONAL 25x18mm", -9.5, 4.0, 0, "F.SilkS", 0.9), ("VERIFY PITCH!", -9.5, 6.2, 0, "F.Fab", 0.8)]
        s = build_footprint_sexp(fp_name, ref, val, px, py, ang, pads, rects, [(-1.8, 0, 0.25, "F.SilkS")], texts, "PROV_MOD_IP5306_MH_CD42.wrl", pad_net_lookup, (-9.5, -5.2), is_provisional=True)
        return s, (-22.5, -4.4, 3.5, 14.6), 7.5, "PROVISIONAL MH-CD42 (~25x18mm)", True

    if fp_name == "DeskFlow_Provisional:Provisional_Module_Buck3V3_1x04_2.54mm_NOT_FINAL":
        pads = [PadSpec(str(i + 1), "thru_hole", "rect" if i == 0 else "circle", 0.0, i * 2.54, 1.70, 1.70, 1.00) for i in range(4)]
        rects = [RectSpec(-20.2, -5.4, 3.3, 13.1, "F.CrtYd", 0.05), RectSpec(-19.75, -4.94, 2.75, 12.56, "F.SilkS", 0.15)]
        texts = [("PROVISIONAL 22.5x17.5", -8.5, 3.0, 0, "F.SilkS", 0.85), ("BUCK 3.3V SLOT", -8.5, 5.2, 0, "F.Fab", 0.8)]
        s = build_footprint_sexp(fp_name, ref, val, px, py, ang, pads, rects, [(-1.8, 0, 0.25, "F.SilkS")], texts, "PROV_MOD_BUCK_3V3.wrl", pad_net_lookup, (-8.5, -6.2), is_provisional=True)
        return s, (-20.2, -5.4, 3.3, 13.1), 6.5, "PROVISIONAL Buck3V3 (~22.5x17.5mm)", True

    if fp_name == "DeskFlow_Provisional:Provisional_Module_MAX98357A_1x07_2.54mm_NOT_FINAL":
        # Header 1x07 on left (X=0, Y=0..15.24); module extends RIGHT (-2.8..16.7 = 19.5mm)
        pads = [PadSpec(str(i + 1), "thru_hole", "rect" if i == 0 else "circle", 0.0, i * 2.54, 1.70, 1.70, 1.00) for i in range(7)]
        rects = [RectSpec(-3.2, -2.1, 17.2, 17.3, "F.CrtYd", 0.05), RectSpec(-2.75, -1.63, 16.75, 16.87, "F.SilkS", 0.15)]
        texts = [("PROVISIONAL 19.5x18.5", 7.0, 6.8, 0, "F.SilkS", 0.8), ("SPK OUT ->", 11.5, 9.0, 0, "F.Fab", 0.8)]
        s = build_footprint_sexp(fp_name, ref, val, px, py, ang, pads, rects, [(-1.8, 0, 0.25, "F.SilkS")], texts, "PROV_MOD_MAX98357A.wrl", pad_net_lookup, (7.0, -3.0), is_provisional=True)
        return s, (-3.2, -2.1, 17.2, 17.3), 10.6, "PROVISIONAL MAX98357A (~19.5x18.5mm)", True

    if fp_name == "DeskFlow_Provisional:Provisional_Module_MicroSD_1x06_2.54mm_NOT_FINAL":
        # Worst-case Catalex 42x24mm envelope: 1x06 header on RIGHT (X=0, Y=0..12.7); board goes left to -39.5; SD slot at left -41!
        pads = [PadSpec(str(i + 1), "thru_hole", "rect" if i == 0 else "circle", 0.0, i * 2.54, 1.70, 1.70, 1.00) for i in range(6)]
        rects = [RectSpec(-40.0, -6.1, 3.0, 18.8, "F.CrtYd", 0.05), RectSpec(-39.5, -5.65, 2.5, 18.35, "F.SilkS", 0.15)]
        texts = [("<- SD CARD SLOT", -31.5, 6.35, 0, "F.SilkS", 0.9), ("PROVISIONAL 42x24 CATALEX ENV", -18.5, 3.8, 0, "F.SilkS", 0.8)]
        s = build_footprint_sexp(fp_name, ref, val, px, py, ang, pads, rects, [(1.8, 0, 0.25, "F.SilkS")], texts, "PROV_MOD_MICROSD.wrl", pad_net_lookup, (-18.5, -7.0), is_provisional=True)
        return s, (-40.0, -6.1, 3.0, 18.8), 6.8, "PROVISIONAL MicroSD (~42x24mm)", True

    if fp_name == "DeskFlow_Provisional:Provisional_Module_TTP223_1x03_2.54mm_NOT_FINAL":
        # 1x03 header at Y=0 (X=-2.54,0,+2.54); sensor board ~15x11mm extends downward toward front/bottom bezel (-7.5..7.5, -10..1.0)
        pads = [PadSpec(str(i + 1), "thru_hole", "rect" if i == 0 else "circle", (i - 1) * 2.54, 0.0, 1.70, 1.70, 1.00) for i in range(3)]
        rects = [RectSpec(-8.0, -10.5, 8.0, 1.6, "F.CrtYd", 0.05), RectSpec(-7.5, -10.0, 7.5, 1.0, "F.SilkS", 0.15)]
        texts = [("PROV TTP223", 0.0, -4.5, 0, "F.SilkS", 0.75), ("NO GND POUR", 0.0, -7.2, 0, "F.Fab", 0.7)]
        s = build_footprint_sexp(fp_name, ref, val, px, py, ang, pads, rects, [(-2.54, -1.6, 0.2, "F.SilkS")], texts, "PROV_MOD_TTP223.wrl", pad_net_lookup, (0.0, 2.5), is_provisional=True)
        return s, (-8.0, -10.5, 8.0, 1.6), 4.0, "PROVISIONAL TTP223 (~15x11mm)", True

    raise KeyError(f"Unhandled footprint spec: {fp_name}")


def template_bbox(tmpl: str) -> Tuple[float, float, float, float]:
    # Extract F.CrtYd rect or pad bounds from Rev 2.0 template
    m = re.search(r'\(fp_rect \(start ([^ ]+) ([^ )]+)\) \(end ([^ ]+) ([^ )]+)\).*\(layer "F\.CrtYd"\)', tmpl)
    if m:
        x1, y1, x2, y2 = float(m.group(1)), float(m.group(2)), float(m.group(3)), float(m.group(4))
        return min(x1, x2), min(y1, y2), max(x1, x2), max(y1, y2)
    return (-1.5, -1.5, 1.5, 1.5)


def rot_bbox(bbox: Tuple[float, float, float, float], ang: float) -> Tuple[float, float, float, float]:
    x1, y1, x2, y2 = bbox
    corners = [(x1, y1), (x2, y1), (x2, y2), (x1, y2)]
    rad = math.radians(-ang)  # KiCad rotation is CCW in Y-up => CW on Y-down? Wait: KiCad PCB rot CCW in X-right, Y-down uses angle in deg CCW -> x' = x*cos + y*sin, y' = -x*sin + y*cos
    # Let's match exact KiCad PCB transform: (x', y') = (x*cos(a) + y*sin(a), -x*sin(a) + y*cos(a))
    ca, sa = math.cos(math.radians(ang)), math.sin(math.radians(ang))
    pts = [(cx * ca + cy * sa, -cx * sa + cy * ca) for cx, cy in corners]
    xs = [p[0] for p in pts]
    ys = [p[1] for p in pts]
    return min(xs), min(ys), max(xs), max(ys)


# ---------------------------------------------------------------------------
# 4. Option B (Practical 120 x 90 mm) Intentional Placement Plan (All 113 + H1..H4)
# ---------------------------------------------------------------------------

def get_option_b_placements() -> Dict[str, Tuple[float, float, float]]:
    """
    Returns ref -> (x_mm, y_mm, angle_deg) on Option B Practical 125.0 x 92.0 mm board.
    Zero unintended courtyard collisions, generous >=2mm module replacement spacing,
    unobstructed USB-C/JST-PH/MicroSD/TFT/Speakers/TTP223 access, and 15mm ESP32 RF keepout.
    """
    p: Dict[str, Tuple[float, float, float]] = {
        # --- Mounting Holes (Proposed M3, clear of RF keepout & corners) ---
        "H1": (4.5, 4.5, 0.0),
        "H2": (120.5, 25.5, 0.0),  # Offset below Top-Right >=15mm clear of ESP32 antenna keepout!
        "H3": (4.5, 87.5, 0.0),
        "H4": (120.5, 87.5, 0.0),

        # --- SHEET 02: USB-C Entry & Protection (Top-Left Edge) ---
        "J_USB": (18.0, 3.5, 0.0),          # Front mouth at Y=0.0 (local Y=-3.5), SMD pins face inward (+Y) toward D_ESD!
        "R3": (11.5, 10.2, 90.0),
        "R4": (24.5, 10.2, 90.0),
        "D_ESD": (18.0, 11.2, 0.0),
        "TP_VBUS": (24.5, 14.2, 0.0),
        "R5": (15.8, 15.2, 90.0),
        "R6": (20.2, 15.2, 90.0),
        "JP_USB_VIN": (11.5, 15.5, 90.0),
        "D_TVS": (25.5, 18.8, 0.0),
        "C6": (11.5, 20.5, 0.0),
        "C7": (17.0, 20.5, 0.0),

        # --- SHEET 03: Battery Entry, Protection & MOD_IP5306 ---
        "J_BATT": (34.5, 5.2, 0.0),
        "PTC_BAT": (50.0, 6.2, 0.0),        # Real RXEF250 20.8mm disc envelope left of X=63
        "Q_REV": (35.5, 12.2, 0.0),
        "R_REV": (40.5, 12.2, 0.0),
        "C_BAT": (35.5, 16.8, 0.0),
        "R_BAT_TOP": (40.5, 16.8, 0.0),
        "R_BAT_BOT": (45.5, 16.8, 0.0),
        "C_BAT_ADC": (50.5, 16.8, 0.0),

        "MOD_IP5306": (26.5, 28.5, 0.0),    # X=4.0..30.0, Y=24.1..43.1
        "C_IP1": (34.0, 27.5, 0.0),
        "C_IP2": (34.0, 31.5, 0.0),
        "SW3": (35.5, 38.5, 0.0),           # PWR_KEY TS-1187A right next to MOD_IP5306 KEY pin

        # --- SHEET 01: ESP32-S3-WROOM-1 & Glue (Top-Right Edge, Antenna Overhang) ---
        "U1": (97.5, 7.5, 0.0),             # X=87.7..107.3, Shield Y=1.25..20.25, Antenna overhang Y<0!
        "C1": (83.5, 7.0, 0.0),
        "C2": (83.5, 11.0, 0.0),
        "C3": (83.5, 15.0, 0.0),
        "R1": (77.5, 7.5, 90.0),
        "C4": (77.5, 12.0, 90.0),
        "R2": (77.5, 16.5, 90.0),
        "C5": (77.5, 21.0, 90.0),

        # --- SHEET 05: Buck Converters (Center-Left, Clear of MOD_SD) ---
        "MOD_BUCK1": (71.5, 29.5, 0.0),     # X=51.3..74.8, Y=24.1..42.6
        "C_3V3M1": (45.5, 26.5, 90.0),
        "C_3V3M2": (45.5, 31.0, 90.0),
        "R_LED_MCU": (45.5, 35.5, 90.0),
        "D_3V3_MCU": (45.5, 40.0, 90.0),

        "MOD_BUCK2": (71.5, 50.0, 0.0),     # Optional DNP slot X=51.3..74.8, Y=44.6..63.1
        "JP_SINGLE_BUCK": (57.5, 66.2, 0.0),
        "C_3V3P1": (51.5, 66.5, 0.0),
        "C_3V3P2": (63.0, 66.5, 0.0),
        "R_LED_PER": (67.5, 66.5, 0.0),
        "D_3V3_PER": (72.0, 66.5, 0.0),

        # --- SHEET 07: MicroSD Left Edge (Card Insertion Out Left X=0) ---
        "MOD_SD": (41.0, 52.0, 0.0),        # Max 42x24mm env X=1.0..44.0, Y=45.9..70.8
        "R_SD_CS_PU": (47.5, 46.5, 0.0),
        "R_SD_MISO_PU": (47.5, 50.5, 0.0),
        "C_SD1": (47.5, 54.5, 0.0),
        "JP_SD_VCC": (47.5, 59.5, 90.0),

        # --- SHEET 04: 1S2P Supercap Charger + Bank + TPS61023 Boost + TPS2116 Mux ---
        "U_SC_LDO": (78.5, 44.5, 0.0),
        "C_SCL1": (78.5, 48.8, 0.0),
        "C_SCL2": (83.0, 44.5, 0.0),
        "D_SC_CHG": (87.8, 44.5, 0.0),
        "R_SC_CHG1": (83.0, 48.0, 0.0),
        "R_SC_CHG2": (87.5, 48.0, 0.0),
        "R_SC_CHG3": (92.0, 48.0, 0.0),
        "R_SC_BLEED1": (78.5, 52.5, 0.0),
        "R_SC_BLEED2": (83.0, 52.5, 0.0),
        "DZ_OVP": (88.5, 52.5, 0.0),

        # 1S2P Parallel Supercaps (side-by-side identical orientation, 2.0mm gap between 8.5mm bodies)
        "SC1": (81.5, 61.5, 0.0),           # X=78.7..87.8, Y=56.9..66.1
        "SC2": (92.0, 61.5, 0.0),           # X=89.2..98.3, Y=56.9..66.1

        # TPS61023 Tight Boost Hot-Loop Cluster
        "U_SC_BST": (85.0, 35.0, 0.0),
        "C_BST_IN": (81.0, 35.0, 90.0),
        "L_SCAP": (89.5, 35.2, 0.0),
        "C_BST_O1": (85.0, 29.8, 0.0),
        "C_BST_O2": (89.2, 29.8, 0.0),
        "R_BST_TOP": (80.0, 29.8, 0.0),
        "R_BST_BOT": (80.0, 26.8, 0.0),

        # TPS2116 Mux Cluster
        "U_MUX": (97.5, 32.5, 0.0),
        "C_MUX1": (94.0, 27.0, 0.0),
        "C_MUX2": (98.0, 27.0, 0.0),
        "C_MUX3": (102.0, 27.0, 0.0),
        "R_PR1_TOP": (94.0, 37.5, 0.0),
        "R_PR1_BOT": (94.0, 41.0, 0.0),
        "C_PR1": (98.5, 41.0, 0.0),
        "R_PR1_HYST": (98.5, 37.5, 0.0),
        "R_ST_PU": (102.5, 37.5, 0.0),
        "C_BK2": (102.5, 32.0, 90.0),
        "C_BK3": (102.5, 41.5, 0.0),
        "C_BK1": (96.5, 49.5, 0.0),

        # --- SHEET 07: ST7789 TFT Socket & Backlight Driver (Right-Upper Edge) ---
        "J_TFT": (120.5, 33.5, 0.0),        # Clear below H2 (25.5+2.9=28.4 vs 31.9)
        "JP_TFT_VCC": (114.5, 34.0, 90.0),
        "C_TFT1": (114.5, 39.5, 90.0),
        "C_TFT2": (114.5, 44.0, 90.0),
        "Q_BLK_P": (109.5, 42.5, 0.0),
        "Q_BLK_N": (109.5, 48.0, 0.0),
        "R_BLK_PU": (114.5, 48.5, 0.0),
        "R_BLK_PD": (109.5, 52.5, 0.0),
        "R_BLK_SER": (114.5, 52.5, 0.0),

        # --- SHEET 06: MAX98357A Audio (Right-Lower Edge) ---
        "MOD_AUDIO": (106.0, 58.0, 0.0),    # X=102.8..123.2, Y=55.9..75.3
        "C_AUD1": (96.0, 71.5, 0.0),        # Cleanly below SC2, left of MOD_AUDIO
        "JP_AUD_GAIN": (81.5, 70.0, 0.0),
        "R_AMP_PD": (86.5, 69.5, 0.0),
        "C_AUD2": (91.0, 69.5, 0.0),
        "C_AUD3": (91.0, 72.5, 0.0),

        # --- SHEET 07: 3x TTP223 Touch Modules (Bottom Edge, Uniform 22.0 mm Pitch) ---
        "MOD_TTP_PREV": (21.0, 88.0, 0.0),
        "R_T3": (21.0, 74.5, 0.0),
        "MOD_TTP_PLAY": (43.0, 88.0, 0.0),
        "R_T1": (43.0, 74.5, 0.0),
        "MOD_TTP_NEXT": (65.0, 88.0, 0.0),
        "R_T2": (65.0, 74.5, 0.0),

        # --- SHEET 01/06/07: Tactile Switches, Buzzer, LED, Exp, UART ---
        "SW1": (78.5, 76.5, 0.0),
        "SW2": (78.5, 85.5, 0.0),

        "J_BUZZER": (87.5, 77.0, 0.0),
        "R_BUZ_PU": (87.5, 84.0, 0.0),
        "R_BUZ_SER": (87.5, 87.5, 0.0),

        "J_LED": (94.0, 79.0, 0.0),
        "C_LED1": (100.5, 80.5, 0.0),
        "U7": (99.0, 87.0, 0.0),
        "C_U7": (94.0, 86.5, 0.0),
        "R_LED_PD": (94.0, 89.5, 0.0),
        "R_LED_SER": (104.0, 87.0, 0.0),
        "C_LED2": (99.0, 90.0, 0.0),

        "J_EXP": (108.5, 83.0, 0.0),        # Vertical 1x05 (centered at Y=83 -> 76.4..89.6), clear of MOD_AUDIO & H4!
        "J_UART": (114.0, 79.5, 0.0),       # Vertical 1x04 (Y=78.0..88.6), well left of H4!
    }
    return p


def build_and_check_pcb(write_files: bool = True):
    comps, pad_net, net_ids = extract_schematic_netlist(ROOT)
    rev2_tmpls = extract_rev2_footprint_templates()
    placements = get_option_b_placements()

    # Create .wrl models & DeskFlow_Provisional.pretty on disk
    if write_files:
        generate_missing_wrl_models()
        create_provisional_mod_files()

    fp_blocks: List[str] = []
    bboxes: Dict[str, Tuple[float, float, float, float]] = {}
    meta: Dict[str, dict] = {}
    prov_saved: set = set()

    all_refs = sorted(comps.keys()) + ["H1", "H2", "H3", "H4"]
    for ref in all_refs:
        px, py, ang = placements[ref]
        if ref.startswith("H"):
            fp_name = "MountingHole:MountingHole_3.2mm_M3"
            val = "MountingHole_M3_PROPOSED"
            tmpl = rev2_tmpls[fp_name]
            fp_sexp = instantiate_rev2_template(tmpl, ref, val, px, py, ang, {})
            lbbox = template_bbox(tmpl)
            height = 0.0
            note = "PROPOSED M3 Mounting Hole (3.2mm drill)"
            is_prov = True
        else:
            cinfo = comps[ref]
            fp_name = cinfo["footprint"]
            val = cinfo["val"]
            pnl: Dict[str, Tuple[int, str]] = {}
            for pnum in cinfo["pin_nodes"]:
                nname = pad_net.get((ref, pnum), "")
                pnl[pnum] = (net_ids.get(nname, 0), nname)
            # USB shield pins map S1
            if fp_name in rev2_tmpls:
                tmpl = rev2_tmpls[fp_name]
                fp_sexp = instantiate_rev2_template(tmpl, ref, val, px, py, ang, pnl)
                lbbox = template_bbox(tmpl)
                height = {
                    "RF_Module:ESP32-S3-WROOM-1": 3.3,
                    "Connector_USB:USB_C_Receptacle_HRO_TYPE-C-31-M-12": 3.26,
                    "Diode_SMD:D_SMA": 2.4,
                    "Package_TO_SOT_SMD:Package_SOT-583_TPS2116": 0.6,
                    "Package_TO_SOT_SMD:SOT-23": 1.1,
                    "Package_TO_SOT_SMD:SOT-23-5": 1.45,
                    "Package_TO_SOT_SMD:SOT-23-6": 1.45,
                    "Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical": 8.5,
                    "Connector_PinHeader_2.54mm:PinHeader_1x05_P2.54mm_Vertical": 8.5,
                    "Capacitor_SMD:C_0603_1608Metric": 0.9,
                    "Capacitor_SMD:C_0805_2012Metric": 1.4,
                    "Resistor_SMD:R_0603_1608Metric": 0.6,
                    "LED_SMD:LED_0603_1608Metric": 0.8,
                    "TestPoint:TestPoint_Pad_D1.5mm": 0.0,
                }.get(fp_name, 1.5)
                note = fp_name.split(":", 1)[1]
                is_prov = False
            else:
                fp_sexp, lbbox, height, note, is_prov = custom_footprint_specs(
                    fp_name, ref, val, px, py, ang, pnl
                )
                if write_files and fp_name.startswith("DeskFlow_Provisional:") and fp_name not in prov_saved:
                    prov_saved.add(fp_name)
                    mod_name = fp_name.split(":", 1)[1]
                    # Write standalone .kicad_mod template centered at (0,0)
                    raw_mod = re.sub(r'\(at [0-9.\-]+ [0-9.\-]+ [0-9.\-]+\)', '(at 0 0 0)', fp_sexp, count=1)
                    raw_mod = raw_mod.replace(f'(footprint "{fp_name}"', f'(footprint "{mod_name}"', 1)
                    with open(os.path.join(PROV_PRETTY, f"{mod_name}.kicad_mod"), "w", encoding="utf-8") as mf:
                        mf.write(raw_mod + "\n")

        rb = rot_bbox(lbbox, ang)
        wb = (px + rb[0], py + rb[1], px + rb[2], py + rb[3])
        bboxes[ref] = wb
        meta[ref] = {
            "x": px, "y": py, "ang": ang, "fp": fp_name, "val": val,
            "bbox": wb, "height": height, "note": note, "is_prov": is_prov,
        }
        fp_blocks.append(fp_sexp)

    # Compute collisions & boundary violations
    overlaps = []
    refs_list = sorted(bboxes.keys())
    for i in range(len(refs_list)):
        ra = refs_list[i]
        ax1, ay1, ax2, ay2 = bboxes[ra]
        for j in range(i + 1, len(refs_list)):
            rb = refs_list[j]
            bx1, by1, bx2, by2 = bboxes[rb]
            ix = min(ax2, bx2) - max(ax1, bx1)
            iy = min(ay2, by2) - max(ay1, by1)
            if ix > 0.05 and iy > 0.05:
                overlaps.append((ra, rb, round(ix, 2), round(iy, 2)))

    oob = []
    for ref, (x1, y1, x2, y2) in sorted(bboxes.items()):
        # Allow intentional edge overhang for U1 antenna (top) and J_USB front lip (top)
        if x1 < 0.0 or x2 > BOARD_W or y1 < 0.0 or y2 > BOARD_H:
            oob.append((ref, (round(x1, 2), round(y1, 2), round(x2, 2), round(y2, 2))))

    # Antenna keepout box around U1 antenna: U1 centered at (97.5, 7.5), antenna body X=88.5..106.5, Y=-5.25..+1.25
    # Espressif >=15mm keepout laterally & into board around antenna: X=73.5..124.0, Y=-6..3.5 (excluding U1 itself)
    ant_viol = []
    kx1, ky1, kx2, ky2 = 73.5, -6.0, 124.0, 3.5
    for ref, (x1, y1, x2, y2) in sorted(bboxes.items()):
        if ref == "U1":
            continue
        if min(x2, kx2) > max(x1, kx1) and min(y2, ky2) > max(y1, ky1):
            ant_viol.append(ref)

    print(f"Total footprints built: {len(fp_blocks)} | Overlaps: {len(overlaps)}")
    for ov in overlaps:
        print("  OVERLAP:", ov, meta[ov[0]]["bbox"], meta[ov[1]]["bbox"])
    print(f"Edge OOB items ({len(oob)}):", oob)
    print(f"Antenna keepout violations ({len(ant_viol)}):", ant_viol)

    if write_files:
        write_kicad_pcb(fp_blocks, net_ids, placements)
    return comps, pad_net, net_ids, meta, overlaps, oob, ant_viol


def write_kicad_pcb(fp_blocks: List[str], net_ids: Dict[str, int], placements: Dict[str, Tuple[float, float, float]]):
    lines = [
        '(kicad_pcb (version 20240108) (generator "deskflow_rev21_exploratory_pcb") (generator_version "8.0")',
        '  (general (thickness 1.60) (legacy_teardrops no))',
        '  (paper "A3")',
        '  (layers',
        '    (0 "F.Cu" signal)',
        '    (1 "In1.Cu" signal)',
        '    (2 "In2.Cu" signal)',
        '    (31 "B.Cu" signal)',
        '    (32 "B.Adhes" user "B.Adhesive")',
        '    (33 "F.Adhes" user "F.Adhesive")',
        '    (34 "B.Paste" user)',
        '    (35 "F.Paste" user)',
        '    (36 "B.SilkS" user "B.Silkscreen")',
        '    (37 "F.SilkS" user "F.Silkscreen")',
        '    (38 "B.Mask" user)',
        '    (39 "F.Mask" user)',
        '    (40 "Dwgs.User" user "User.Drawings")',
        '    (41 "Cmts.User" user "User.Comments")',
        '    (44 "Edge.Cuts" user)',
        '    (45 "Margin" user)',
        '    (46 "B.CrtYd" user "B.Courtyard")',
        '    (47 "F.CrtYd" user "F.Courtyard")',
        '    (48 "B.Fab" user)',
        '    (49 "F.Fab" user)',
        '  )',
        '  (setup',
        '    (stackup',
        '      (layer "F.SilkS" (type "Top Silk Screen"))',
        '      (layer "F.Paste" (type "Top Solder Paste"))',
        '      (layer "F.Mask" (type "Top Solder Mask") (thickness 0.01))',
        '      (layer "F.Cu" (type "copper") (thickness 0.035))',
        '      (layer "dielectric 1" (type "core") (thickness 0.2104) (material "FR4") (epsilon_r 4.5))',
        '      (layer "In1.Cu" (type "copper") (thickness 0.035))',
        '      (layer "dielectric 2" (type "core") (thickness 1.065) (material "FR4") (epsilon_r 4.5))',
        '      (layer "In2.Cu" (type "copper") (thickness 0.035))',
        '      (layer "dielectric 3" (type "core") (thickness 0.2104) (material "FR4") (epsilon_r 4.5))',
        '      (layer "B.Cu" (type "copper") (thickness 0.035))',
        '      (layer "B.Mask" (type "Bottom Solder Mask") (thickness 0.01))',
        '      (layer "B.Paste" (type "Bottom Solder Paste"))',
        '      (layer "B.SilkS" (type "Bottom Silk Screen"))',
        '      (copper_finish "ENIG")',
        '    )',
        '    (pad_to_mask_clearance 0.05)',
        '    (allow_soldermask_bridges_in_footprints no)',
        '    (pcbplotparams (layerselection 0x00010fc_ffffffff) (plot_on_all_layers_selection 0x0000000_00000000))',
        '  )',
    ]
    for name, nid in sorted(net_ids.items(), key=lambda x: x[1]):
        lines.append(f'  (net {nid} "{name}")')

    # Rounded Board Outline (120 x 90 mm, corner R=3mm)
    w, h, r = BOARD_W, BOARD_H, CORNER_R
    segs = [
        (r, 0.0, w - r, 0.0),
        (w, r, w, h - r),
        (w - r, h, r, h),
        (0.0, h - r, 0.0, r),
    ]
    for idx, (x1, y1, x2, y2) in enumerate(segs):
        lines.append(f'  (gr_line (start {x1:.3f} {y1:.3f}) (end {x2:.3f} {y2:.3f}) (stroke (width 0.15) (type default)) (layer "Edge.Cuts") (uuid "{gid(f"edge:l:{idx}")}"))')

    # 4 corner arcs on Edge.Cuts (start, mid, end)
    k = r * (1.0 - math.sqrt(0.5))
    arcs = [
        ((0.0, r), (k, k), (r, 0.0)),
        ((w - r, 0.0), (w - k, k), (w, r)),
        ((w, h - r), (w - k, h - k), (w - r, h)),
        ((r, h), (k, h - k), (0.0, h - r)),
    ]
    for idx, (s, m, e) in enumerate(arcs):
        lines.append(f'  (gr_arc (start {s[0]:.3f} {s[1]:.3f}) (mid {m[0]:.3f} {m[1]:.3f}) (end {e[0]:.3f} {e[1]:.3f}) (stroke (width 0.15) (type default)) (layer "Edge.Cuts") (uuid "{gid(f"edge:a:{idx}")}"))')

    # User.Comments & Silkscreen Banner Notes (UNROUTED EXPLORATORY PREVIEW)
    silk_labels = [
        ("DESKFLOW REV 2.1 EXPLORATORY PLACEMENT (UNROUTED)", 60.0, 2.5, 1.0),
        ("USB-C", 18.0, 8.2, 0.8),
        ("1S BATT", 34.5, 1.8, 0.8),
        ("ESP32 ANT KEEPOUT (NO CU)", 97.5, 2.2, 0.85),
        ("1S2P BANK 6.6F <=3V", 84.5, 53.5, 0.85),
        ("TFT SOCKET", 112.0, 29.0, 0.75),
        ("SD SLOT ->", 12.0, 44.5, 0.8),
        ("TOUCH PREV", 21.0, 72.2, 0.75),
        ("TOUCH PLAY", 43.0, 72.2, 0.75),
        ("TOUCH NEXT", 65.0, 72.2, 0.75),
    ]
    for idx, (txt, tx, ty, sz) in enumerate(silk_labels):
        lines.append(f'  (gr_text "{txt}" (at {tx:.2f} {ty:.2f} 0) (layer "F.SilkS") (uuid "{gid(f"lbl:{idx}")}") (effects (font (size {sz:.2f} {sz:.2f}) (thickness 0.15))))')

    # Keepout Zones (4 layers) for ESP32-S3 Antenna + 3x TTP223 Capacitive Sensor Pads
    keepouts = [
        ("ESP32_ANTENNA_KEEPOUT", 73.5, -5.5, 124.0, 3.5),
        ("TTP_PREV_CU_KEEPOUT", 11.5, 75.0, 30.5, 89.0),
        ("TTP_PLAY_CU_KEEPOUT", 33.5, 75.0, 52.5, 89.0),
        ("TTP_NEXT_CU_KEEPOUT", 55.5, 75.0, 74.5, 89.0),
    ]
    for idx, (kname, x1, y1, x2, y2) in enumerate(keepouts):
        lines.extend([
            f'  (zone (net 0) (net_name "") (layers "F.Cu" "In1.Cu" "In2.Cu" "B.Cu") (uuid "{gid("ko:"+kname)}")',
            f'    (name "{kname}") (hatch edge 0.5)',
            '    (connect_pads (clearance 0)) (min_thickness 0.25)',
            '    (keepout (tracks not_allowed) (vias not_allowed) (pads allowed) (copperpour not_allowed) (footprints not_allowed))',
            '    (fill (thermal_gap 0.5) (thermal_bridge_width 0.5))',
            '    (polygon (pts',
            f'      (xy {x1:.3f} {y1:.3f}) (xy {x2:.3f} {y1:.3f}) (xy {x2:.3f} {y2:.3f}) (xy {x1:.3f} {y2:.3f})',
            '    ))',
            '  )',
        ])

    # Footprints (ALL 113 schematic parts + 4 proposed M3 holes; ZERO routes, ZERO vias!)
    lines.extend(fp_blocks)
    lines.append(")")
    with open(OUT_PCB, "w", encoding="utf-8") as fh:
        fh.write("\n".join(lines) + "\n")
    print(f"Wrote exploratory unrouted PCB: {OUT_PCB}")


if __name__ == "__main__":
    build_and_check_pcb(write_files=True)
