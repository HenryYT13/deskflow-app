# DeskFlow Rev 3.0 — Mainboard PCB Engineering Handover

> **Cuprio Connect Board ID:** `3f88a833-6bbf-4639-8590-7c587f87fdb3` (Short ID: `3F88A8`)  
> **Cuprio URL:** https://cuprio.dev/app/connect/3f88a833-6bbf-4639-8590-7c587f87fdb3  
> **Current Cuprio Revision:** `37` (4-layer, `94.0 × 70.0 × 1.6 mm`, single-sided Top SMT, `115` parts, `270/270` routed)  
> **Status:** All non-electrical industrial & KiCad parity refinements complete (`KiCad 10: ERC=0, DRC=0, Unconnected=0, Parity=0`; `Cuprio rev 37: 0 blockers, 0 JLCPCB DFM findings`). **Electrical safety approval & `SW4`/`SW5` Mode B power switches remain PENDING independent engineering review (Kerem). NO manufacturing orders or payments have been submitted.**

---

## Start Here

- **If you are an AI agent resuming on Debian Linux (`hp-probook`):** Read [`HANDOVER.md`](HANDOVER.md) first, then follow [`MIGRATION_GUIDE.md`](MIGRATION_GUIDE.md) and [`CUPRIO_MCP_GUIDE.md`](CUPRIO_MCP_GUIDE.md).
- **If you want a ready-to-paste prompt for a fresh Antigravity CLI session:** Copy [`RESUME_PROMPT.md`](RESUME_PROMPT.md).
- **If you are an electrical engineer reviewing the board (Kerem):** Read [`reports/ENGINEERING_REVIEW_KEREM.md`](reports/ENGINEERING_REVIEW_KEREM.md), [`CURRENT_STATUS.md`](CURRENT_STATUS.md), and [`KNOWN_ISSUES.md`](KNOWN_ISSUES.md).

---

## Directory Map

| Path | Purpose |
| :--- | :--- |
| [`HANDOVER.md`](HANDOVER.md) | Master self-contained handover document (architecture, requirements, verification, prioritized remaining work, resume steps). |
| [`RESUME_PROMPT.md`](RESUME_PROMPT.md) | Standalone continuation prompt to paste into a new Antigravity CLI conversation on `hp-probook`. |
| [`REQUIREMENTS.md`](REQUIREMENTS.md) | Full requirements specification, distinguishing original baseline targets vs. latest confirmed owner decisions. |
| [`DESIGN_DECISIONS.md`](DESIGN_DECISIONS.md) | Engineering rationale, rejected alternatives, and root-cause corrections (`MOSFET I²R`, `U7 XC6206`, `J1 NP1/NP2`, `SC1/SC2 DNP`, Green vs. Black). |
| [`CURRENT_STATUS.md`](CURRENT_STATUS.md) | Verified facts vs. estimates/pending approvals across Cuprio `rev 37`, KiCad 10, JLCPCB DFM, and Case Studio. |
| [`KNOWN_ISSUES.md`](KNOWN_ISSUES.md) | Open electrical, thermal, mechanical, and export issues (explicitly tracking fixed vs. still-pending items). |
| [`NEXT_STEPS.md`](NEXT_STEPS.md) | Prioritized post-handover roadmap with dependencies and acceptance criteria. |
| [`BOM.md`](BOM.md) | Complete verified `115`-part BOM summary (`113` Top SMT + `2` DNP local supercapacitors), LCSC tiers, and Mode B delta. |
| [`COST_ANALYSIS.md`](COST_ANALYSIS.md) | JLCPCB Economic PCBA cost breakdown (`$84.01` rev 37 baseline, `$88.47` Mode B target, 2L vs. 4L, factory vs. local headers, Green vs. Black). |
| [`FIRMWARE_COMPATIBILITY.md`](FIRMWARE_COMPATIBILITY.md) | Exact GPIO-to-connector verification against `firmware-esp32/deskflow_s3/s3_hardware_config.h` and `deskflow_s3.ino`. |
| [`CUPRIO_MCP_GUIDE.md`](CUPRIO_MCP_GUIDE.md) | Sanitized Cuprio Connect MCP operational manual, tool catalog, known quirks, and export boundaries. |
| [`MIGRATION_GUIDE.md`](MIGRATION_GUIDE.md) | Step-by-step Debian Linux (`hp-probook`, `/home/ttd/deskflow-app`) setup, KiCad CLI checks, and macOS path replacements. |
| [`CHANGELOG.md`](CHANGELOG.md) | Revision history from Cuprio `rev 1` through `rev 37` and the root-cause-fixed KiCad 10 package. |
| [`kicad/`](kicad/) | Complete fixed KiCad 10 project (`Cuprio.kicad_pro`, `Cuprio.kicad_sch`, `Cuprio.kicad_pcb`, `cuprio.kicad_sym`, `cuprio.pretty/`). |
| [`manufacturing/`](manufacturing/) | `BOM_JLCPCB.csv`, `BOM_KiCad.csv`, `BOM_Full_115_Parts.csv`, `CPL_KiCad.csv`, `DNP_List.csv`, and `DeskFlow_Rev3_Gerbers.zip`. |
| [`reports/`](reports/) | Verbatim KiCad 10 ERC/DRC/Parity JSONs, Cuprio `rev 37` ERC/DRC/Electrical/DFM/Enclosure reports, and Kerem's engineering review report. |
| [`screenshots/`](screenshots/) | Real Cuprio `rev 37` Top/Bottom/3D, KiCad 10 raytraced Top/Bottom/3D, `rev 25` backups, and Mode B industrial proposal renders. |
| [`scripts/`](scripts/) | Portable Python/bash verification and KiCad audit/render scripts (Linux + macOS compatible, zero hardcoded macOS paths). |
| [`exports/`](exports/) | Recoverable backups (`rev25_backup_manifest.json`, `DeskFlow_Rev3_Rev35_RawCuprio_Backup.zip`, `DeskFlow_Rev3_KiCad_Fixed_Project.zip`) + `EXPORT_LIMITATIONS.md`. |
