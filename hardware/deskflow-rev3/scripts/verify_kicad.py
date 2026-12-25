#!/usr/bin/env python3
"""
Portable KiCad verification utility for DeskFlow Rev 3.0 (Linux & macOS).
Runs kicad-cli ERC, DRC (with schematic parity & all 5 courtyard rules), and
checks J1 physical NPTH hole preservation + SC1/SC2 DNP/BOM synchronization.
"""
from __future__ import annotations

import json
import os
import shlex
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path


def resolve_kicad_cli() -> list[str]:
    env_cli = os.environ.get("KICAD_CLI", "").strip()
    if env_cli:
        return shlex.split(env_cli)
    found = shutil.which("kicad-cli")
    if found:
        return [found]
    mac_default = "/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli"
    if os.path.exists(mac_default):
        return [mac_default]
    sys.exit("ERROR: kicad-cli not found. Install KiCad or set KICAD_CLI env var.")


def main() -> int:
    repo_rev3 = Path(__file__).resolve().parent.parent
    kicad_dir = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else (repo_rev3 / "kicad")

    pro_path = kicad_dir / "Cuprio.kicad_pro"
    sch_path = kicad_dir / "Cuprio.kicad_sch"
    pcb_path = kicad_dir / "Cuprio.kicad_pcb"
    for p in (pro_path, sch_path, pcb_path):
        if not p.exists():
            sys.exit(f"ERROR: Missing required KiCad file: {p}")

    # 1. Verify all 5 courtyard checks are enabled (never ignored)
    pro = json.loads(pro_path.read_text(encoding="utf-8"))
    sevs = pro.get("board", {}).get("design_settings", {}).get("rule_severities", {})
    for key in ("courtyards_overlap", "malformed_courtyard", "missing_courtyard", "npth_inside_courtyard", "pth_inside_courtyard"):
        if sevs.get(key) == "ignore":
            sys.exit(f"ERROR: Courtyard DRC rule '{key}' is still ignored in {pro_path}")

    # 2. Verify J1 physical NPTH holes remain intact
    pcb_txt = pcb_path.read_text(encoding="utf-8")
    if pcb_txt.count('(pad "" np_thru_hole circle (at -2.9 -1.206') != 1 or pcb_txt.count('(pad "" np_thru_hole circle (at 2.9 -1.206') != 1:
        sys.exit("ERROR: J1 physical 0.6 mm NPTH mounting holes missing or altered in Cuprio.kicad_pcb")

    # 3. Verify SC1/SC2 schematic DNP + in_bom no synchronization
    sch_txt = sch_path.read_text(encoding="utf-8")
    for ref in ("SC1", "SC2"):
        idx = sch_txt.find(f'(property "Reference" "{ref}"')
        start = sch_txt.rfind("(symbol (lib_id", 0, idx)
        hdr = sch_txt[start:idx]
        if "(in_bom no)" not in hdr or "(dnp yes)" not in hdr:
            sys.exit(f"ERROR: {ref} schematic flags not synced to (in_bom no) (dnp yes)")

    # 4. Run kicad-cli ERC & DRC with schematic parity
    kcli = resolve_kicad_cli()
    with tempfile.TemporaryDirectory(prefix="deskflow_kicad_verify_") as tmp:
        erc_json = Path(tmp) / "erc.json"
        drc_json = Path(tmp) / "drc.json"
        subprocess.run(kcli + ["sch", "erc", "--severity-all", "--format", "json", "-o", str(erc_json), str(sch_path)], check=False)
        subprocess.run(kcli + ["pcb", "drc", "--schematic-parity", "--severity-all", "--format", "json", "-o", str(drc_json), str(pcb_path)], check=False)

        erc = json.loads(erc_json.read_text(encoding="utf-8"))
        drc = json.loads(drc_json.read_text(encoding="utf-8"))
        erc_v = sum(len(s.get("violations", [])) for s in erc.get("sheets", []))
        drc_v = len(drc.get("violations", []))
        unconn = len(drc.get("unconnected_items", []))
        parity = len(drc.get("schematic_parity", []))

        print(f"KICAD_VERIFY_OK: ERC={erc_v} | DRC={drc_v} | Unconnected={unconn} | Parity={parity}")
        if erc_v or drc_v or unconn or parity:
            for v in drc.get("violations", []) + drc.get("schematic_parity", []):
                print("  ISSUE:", v.get("severity"), v.get("type"), "-", v.get("description"))
            return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
