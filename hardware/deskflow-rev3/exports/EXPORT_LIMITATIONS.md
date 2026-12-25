# Cuprio Export Limitations & Manual Download Checklist

## What IS Included in This Repository (Verified & Complete)
1. **Complete Root-Cause-Fixed KiCad 10 Project (`../kicad/` & `DeskFlow_Rev3_KiCad_Fixed_Project.zip`):**
   - Derived from the real Cuprio `revision 35` KiCad export (`DeskFlow_Rev3_Rev35_RawCuprio_Backup.zip`), synchronized with `revision 37` silkscreen, with `J1 NP1/NP2` parity fixed, `SC1/SC2` DNP/BOM synchronized, and all 5 courtyard checks enabled (`ERC=0, DRC=0, Unconnected=0, Parity=0`).
2. **4-Layer Gerbers & Excellon Drills (`../manufacturing/DeskFlow_Rev3_Gerbers.zip`):**
   - Exported directly from `../kicad/Cuprio.kicad_pcb` via `kicad-cli 10.0.8`.
3. **BOM, CPL & DNP CSVs (`../manufacturing/`):**
   - `DeskFlow_Rev3_BOM_JLCPCB.csv` (`113` factory Top SMT parts grouped by LCSC SKU)
   - `DeskFlow_Rev3_BOM_KiCad.csv` & `DeskFlow_Rev3_BOM_Full_115_Parts.csv`
   - `DeskFlow_Rev3_CPL_KiCad.csv` (`113` Top SMT placements — raw KiCad footprint rotations)
   - `DeskFlow_Rev3_DNP_List.csv` (`SC1`, `SC2` locally sourced supercapacitors)
4. **Recoverable Backups (`./`):**
   - `rev25_backup_manifest.json`
   - `DeskFlow_Rev3_Rev35_RawCuprio_Backup.zip` (raw unmodified Cuprio `rev 35` KiCad ZIP)

## What Cuprio Connect MCP CANNOT Export Automatically
Cuprio Connect MCP does **not** expose a binary/archive file-download endpoint (`connect_manufacturing` validates DFM and lists export filenames only). The following **official Cuprio web-generated** artifacts require manual download by the owner from https://cuprio.dev/app/connect/3f88a833-6bbf-4639-8590-7c587f87fdb3 (free owner draft exports on every Connect board — do **not** click Sign off or place orders until approved):

1. **Official Cuprio-Exported `DeskFlow-Rev-3-0-CPL.csv`** *(IMPORTANT: Cuprio's web exporter applies JLCPCB-calibrated component rotation offsets, whereas `DeskFlow_Rev3_CPL_KiCad.csv` uses raw KiCad footprint rotations. Always use Cuprio's calibrated CPL or visually verify every IC/diode/connector rotation in JLCPCB's 3D SMT placement preview!)*
2. **Official Cuprio-Exported `DeskFlow-Rev-3-0-gerbers.zip`, `DeskFlow-Rev-3-0-BOM.csv`, and `DeskFlow-Rev-3-0-DNP.csv` for `revision 37` (or any post-Kerem revision)**
3. **Optional Cuprio Auxiliary Fabrication Documents:** `DeskFlow-Rev-3-0-ibom.html`, `DeskFlow-Rev-3-0-assembly.pdf`, `DeskFlow-Rev-3-0-fabrication.pdf`, `DeskFlow-Rev-3-0-layers.pdf`, `DeskFlow-Rev-3-0-ipc2581.xml`, `DeskFlow-Rev-3-0-odb.tgz`, `DeskFlow-Rev-3-0-outline.dxf`.
