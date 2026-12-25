# Debian Linux Migration Guide (`hp-probook`)

This guide walks through migrating DeskFlow Rev 3.0 PCB development from macOS to the Debian Linux workstation (`hp-probook`).

---

## 1. Destination Environment

- **Host:** `hp-probook`
- **OS:** Debian Linux
- **User:** `ttd`
- **Workspace Path:** `/home/ttd/deskflow-app`
- **AI Environment:** Antigravity CLI + Antigravity Remote Control
- **Handover Branch:** `handover/deskflow-rev3-pcb` (branched cleanly from `origin/main` `ee06bad`)

---

## 2. Required Debian Packages & Tools

```bash
sudo apt update
sudo apt install -y \
  git \
  python3 \
  python3-pil \
  zip \
  unzip \
  kicad
```

Verify `kicad-cli` and Python are available:
```bash
kicad-cli --version
python3 --version
```

> **KiCad Version Note:** All `ERC=0, DRC=0, Unconnected=0, Parity=0` checks in this handover were verified with **KiCad 10.0.8** (`kicad-cli`). On Debian stable/backports, install KiCad 8/9/10 (or Flatpak `org.kicad.KiCad` if Debian apt ships an older version than KiCad 8, since `Cuprio.kicad_pcb` uses modern KiCad S-expression syntax). If using Flatpak KiCad, set `KICAD_CLI="flatpak run --command=kicad-cli org.kicad.KiCad"`.

---

## 3. Clone or Update the Repository on `hp-probook`

### Option A — Fresh Clone
```bash
git clone https://github.com/henryyt13/deskflow-app.git /home/ttd/deskflow-app
cd /home/ttd/deskflow-app
git fetch origin
git checkout -b handover/deskflow-rev3-pcb origin/handover/deskflow-rev3-pcb
```

### Option B — Update Existing Clone at `/home/ttd/deskflow-app`
```bash
cd /home/ttd/deskflow-app
git fetch origin
git checkout handover/deskflow-rev3-pcb 2>/dev/null || git checkout -b handover/deskflow-rev3-pcb origin/handover/deskflow-rev3-pcb
git pull --ff-only origin handover/deskflow-rev3-pcb
```

*(Once you review the handover branch on GitHub, you may merge `handover/deskflow-rev3-pcb` into `main` via a normal PR if desired.)*

---

## 4. Connect Cuprio Connect MCP in Antigravity CLI

1. Configure/authenticate the **`cuprio-connect`** MCP server in Antigravity CLI on `hp-probook` (do **not** copy raw `~/.gemini` session databases or credentials from macOS — sign in freshly on Debian).
2. Confirm connectivity by having Antigravity call:
   ```text
   connect_read(board_id="3f88a833-6bbf-4639-8590-7c587f87fdb3", include_design=false)
   ```
3. Verify it returns `revision: 37`, `parts: 115`, `routed: 270/270`, `blockers: 0`.

---

## 5. Locate PCB Files & Run Portable Verification Scripts

All DeskFlow Rev 3.0 PCB files live strictly inside the Git repository under:
```text
/home/ttd/deskflow-app/hardware/deskflow-rev3/
```

Run the portable KiCad ERC + DRC + Schematic Parity verification script on Debian:
```bash
cd /home/ttd/deskflow-app
python3 hardware/deskflow-rev3/scripts/verify_kicad.py
```

Expected output (with KiCad 9/10 `kicad-cli`):
```text
KICAD_VERIFY_OK: ERC=0 | DRC=0 | Unconnected=0 | Parity=0
```

To re-apply the automated KiCad parity/DNP/courtyard fixes to any **future** raw Cuprio web export ZIP (`Cuprio.zip`) you download on Linux:
```bash
python3 hardware/deskflow-rev3/scripts/fix_and_verify_kicad.py \
  ~/Downloads/Cuprio.zip \
  hardware/deskflow-rev3/kicad
```

---

## 6. macOS-Specific Paths Replaced & External File Dependencies

| Former macOS Path | Portable Replacement on `hp-probook` |
| :--- | :--- |
| `/Users/vinhkhuong/deskflow-app` | `/home/ttd/deskflow-app` (scripts auto-resolve via `Path(__file__).resolve()`) |
| `/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli` | Auto-detected via `KICAD_CLI` env var, `shutil.which("kicad-cli")`, or macOS fallback |
| `~/Downloads/DeskFlow_Rev3_Final/` | Committed cleanly under `hardware/deskflow-rev3/` (`kicad/`, `manufacturing/`, `reports/`, `screenshots/`, `exports/`) |
| `~/.gemini/antigravity/brain/...` (ephemeral artifacts) | **No longer required!** All essential engineering docs, renders, scripts, and backups are now self-contained inside `hardware/deskflow-rev3/`. |

### Remaining External Files NOT Tracked in Git
- **Official Cuprio Web-Exported `DeskFlow-Rev-3-0-CPL.csv` (JLCPCB-calibrated rotations):** Download directly from https://cuprio.dev/app/connect/3f88a833-6bbf-4639-8590-7c587f87fdb3 when preparing the final JLCPCB order.
- **Mechanical 3D Enclosure SCAD/STL Archives:** Earlier enclosure CAD files exist in `hardware/enclosure/` (repo) and personal archives; verify `>= 22–24 mm` internal Z headroom against `reports/Enclosure_Clearance_Report_Rev37.txt`.
- **ESP32-S3 Firmware Build (`arduino-cli`):** If recompiling firmware on Debian, see `MEMORY.md` Section 8 (`./firmware-esp32/scripts/build_s3.sh`).
