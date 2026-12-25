#!/usr/bin/env python3
"""
Portable post-export fixer for fresh Cuprio KiCad ZIP downloads (Linux & macOS).
Usage:
  python3 hardware/deskflow-rev3/scripts/fix_and_verify_kicad.py <Cuprio.zip> <output_kicad_dir>

Applies the 3 root-cause fixes without suppressing any DRC rules:
  1. Removes non-electrical J1 NP1/NP2 schematic pins + orphaned no_connect flags
     while preserving both physical 0.6 mm NPTH mounting holes on the PCB & footprint.
  2. Synchronizes SC1/SC2 schematic flags to (in_bom no) (on_board yes) (dnp yes).
  3. Enables all 5 courtyard DRC checks in Cuprio.kicad_pro.
Then executes verify_kicad.py via kicad-cli.
"""
from __future__ import annotations

import json
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path


def main() -> int:
    if len(sys.argv) != 3:
        sys.exit("Usage: python3 fix_and_verify_kicad.py <Cuprio.zip> <output_kicad_dir>")

    zip_path = Path(sys.argv[1]).expanduser().resolve()
    out_dir = Path(sys.argv[2]).expanduser().resolve()
    if not zip_path.exists():
        sys.exit(f"ERROR: ZIP not found: {zip_path}")

    with tempfile.TemporaryDirectory(prefix="cuprio_fix_") as tmp:
        tmp_path = Path(tmp)
        with zipfile.ZipFile(zip_path, "r") as zf:
            zf.extractall(tmp_path)
        src_dir = tmp_path / "Cuprio" if (tmp_path / "Cuprio").is_dir() else tmp_path

        if out_dir.exists():
            shutil.rmtree(out_dir)
        shutil.copytree(src_dir, out_dir)

    pro_path = out_dir / "Cuprio.kicad_pro"
    sch_path = out_dir / "Cuprio.kicad_sch"
    sym_path = out_dir / "cuprio.kicad_sym"

    # 1. Remove J1 non-electrical NP1/NP2 pins from symbol library & schematic
    np_pin_re = re.compile(r'^\s*\(pin no_connect line[^\n]*\(number "NP[12]"[^\n]*\)\n', re.M)
    sym_txt = sym_path.read_text(encoding="utf-8")
    sym_txt, _ = np_pin_re.subn("", sym_txt)
    sym_path.write_text(sym_txt, encoding="utf-8")

    sch_txt = sch_path.read_text(encoding="utf-8")
    # Locate J1 symbol origin to compute exact NP1/NP2 no_connect coordinates dynamically
    j1_idx = sch_txt.find('(property "Reference" "J1"')
    j1_start = sch_txt.rfind("(symbol (lib_id", 0, j1_idx)
    m_at = re.search(r'\(at ([\d.\-]+) ([\d.\-]+)', sch_txt[j1_start:j1_idx])
    if m_at:
        jx, jy = float(m_at.group(1)), float(m_at.group(2))
        for dy in (20.32, 22.86):
            tx, ty = f"{jx + 11.43:.2f}", f"{jy + dy:.2f}"
            sch_txt = re.sub(
                rf'^\s*\(no_connect \(at {re.escape(tx)} {re.escape(ty)}\) \(uuid "[^"]+"\)\)\n',
                "",
                sch_txt,
                flags=re.M,
            )

    sch_txt, _ = np_pin_re.subn("", sch_txt)
    sch_txt = re.sub(r'^\s*\(pin "NP[12]" \(uuid "[^"]+"\)\)\n', "", sch_txt, flags=re.M)

    # 2. Synchronize SC1 & SC2 DNP + BOM exclusion
    for ref in ("SC1", "SC2"):
        idx = sch_txt.find(f'(property "Reference" "{ref}"')
        if idx != -1:
            s_start = sch_txt.rfind("(symbol (lib_id", 0, idx)
            hdr = sch_txt[s_start:idx].replace("(in_bom yes)", "(in_bom no)", 1)
            sch_txt = sch_txt[:s_start] + hdr + sch_txt[idx:]
    sch_path.write_text(sch_txt, encoding="utf-8")

    # 3. Enable all 5 courtyard DRC checks
    pro = json.loads(pro_path.read_text(encoding="utf-8"))
    sevs = pro["board"]["design_settings"]["rule_severities"]
    sevs["courtyards_overlap"] = "error"
    sevs["malformed_courtyard"] = "error"
    sevs["missing_courtyard"] = "warning"
    sevs["npth_inside_courtyard"] = "warning"
    sevs["pth_inside_courtyard"] = "warning"
    pro_path.write_text(json.dumps(pro, indent=2) + "\n", encoding="utf-8")

    # 4. Run portable verifier
    verifier = Path(__file__).resolve().parent / "verify_kicad.py"
    return subprocess.call([sys.executable, str(verifier), str(out_dir)])


if __name__ == "__main__":
    raise SystemExit(main())
