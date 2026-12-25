# DeskFlow Rev 3.0 — Revision & Handover Changelog

## `revision 37` + KiCad 10 Fixed Package (2026-12-24 / 2026-12-25) — **CURRENT BASELINE**
- **Cuprio `rev 36–37` (Non-Electrical Industrial Polish):** Added bottom-side commercial branding (`DeskFlow` + `REV 3.0 ESP32-S3 4-LAYER`), added bottom-side `+` / `-` THT soldering polarity marks for `SC1`/`SC2`, and hid remaining nonessential discrete top-silkscreen refs (`L1–L3`, `Q1–Q3`, `D2`) while preserving all references in CAD/BOM/assembly drawings. Retained Green solder mask for JLCPCB 4-layer Economic PCBA (`\$0` surcharge). Verified `0` blockers, `270/270` routed, `0` JLCPCB DFM findings, `0` Case Studio errors.
- **KiCad 10 Root-Cause Fixes (`hardware/deskflow-rev3/kicad/`):**
  - Resolved `J1` `NP1`/`NP2` schematic-to-footprint parity warnings by removing non-electrical `NP1`/`NP2` pins & orphaned `no_connect` flags while preserving both physical `Ø0.6 mm` NPTH holes `(at ±2.9 -1.206)`.
  - Synchronized `SC1`/`SC2` schematic flags to `(in_bom no) (on_board yes) (dnp yes)` matching PCB attributes.
  - Enabled all 5 previously ignored courtyard DRC rules (`courtyards_overlap: error`, `malformed_courtyard: error`, `missing_courtyard: warning`, `npth_inside_courtyard: warning`, `pth_inside_courtyard: warning`).
  - Synced `cuprio.pretty/*.kicad_mod` strokes with `Cuprio.kicad_pcb`.
  - Verified via `kicad-cli 10.0.8`: **`ERC=0`, `DRC=0`, `Unconnected=0`, `Parity=0`**.
  - Generated real raytraced 3D/Top/Bottom PNGs, Gerbers+Drills ZIP, BOM CSVs, CPL CSV, DNP CSV, and Kerem's Engineering Review Report.
- **GitHub Handover Package (`handover/deskflow-rev3-pcb`):** Packaged complete self-contained handover under `hardware/deskflow-rev3/` for Debian Linux (`hp-probook`) migration.

## `revision 30–35` (2026-12-24) — Minimalist Top Silkscreen Redesign
- Hid `79` passive reference designators (`R1–R39`, `C1–C40`) + redundant `U1` on visible top silkscreen (preserved in CAD/BOM/assembly).
- Standardized connector labels and full pinout legends (`MOSI`/`MISO`, `1S2P 3.0V 3.3F DNP`), added minimalist corner perimeter framing (`board_corners`) and subtle hairline zone dividers (`POWER`, `CORE`, `PERIPHERALS`), centered `DeskFlow` (`2.6 mm`) + `REV 3.0` (`1.2 mm`).
- Archived raw Cuprio `rev 35` KiCad export as recoverable backup (`exports/DeskFlow_Rev3_Rev35_RawCuprio_Backup.zip`).

## `revision 26–29` (2026-12-24) — Non-Electrical Aesthetic Alignment & Draft Review Bundle
- Aligned `REV 3.0` beneath `DeskFlow` top branding, added `POWER`/`CORE`/`BACKUP`/`PERIPHERALS` zone labels, expanded `J2`/`J4`/`J5` pinouts with zero copper or BOM modifications.
- Verified `connect_case` (`0` errors / `0` warnings) and documented enclosure internal Z-height requirement (`>= 22–24 mm` upright `SC1/SC2` or `>= 16 mm` bent flat).

## `revision 25` (2026-12-24) — **PRESERVED ROUTED BACKUP**
- Completed 4-layer single-sided Top SMT layout (`94.0 × 70.0 × 1.6 mm`, `115` parts, `270/270` routed, `USB_DP_MCU/DM_MCU` `Z_diff = 93 Ω`, `0` ERC/DRC blockers, `0` JLCPCB DFM findings).
- All silkscreen labels `>= 1.0 mm`, `BROWNOUT BACKUP` + `+`/`-` polarity on `SC1`/`SC2` and `J9`.
- Archived restoration manifest (`exports/rev25_backup_manifest.json`) and visual snapshots (`screenshots/rev25_backup/`).

## `revision 1–24` (2026-12-24) — Initial Rev 3.0 Architecture, BOM Optimization & Routing
- Audited `firmware-esp32/deskflow_s3/s3_hardware_config.h` and `deskflow_s3.ino` (confirmed standard non-I2C `IP5306`, preserved all GPIOs and `J3 1×5`).
- Audited live JLCPCB SMT API, adopted live Preferred Extended waivers (`SRV05-4` `C7420376`, `SMAJ5.0A` `C2925443`), replaced out-of-stock parts (`KT-0805G` `C2297`, `TL431A-MS` `C19272793`), consolidated headers (`1×6` ×3, `1×3` ×2) and `1 µH` power inductors (`SWPA4030S1R0NT` ×3).
- Placed and routed `270/270` connections across 4 layers with unbroken `In1 GND` and `In2 3V3_MCU` planes.

## Mode B Power Switch Proposal (`SW4` BAT + `SW5` MASTER) — **UNIMPLEMENTED / PENDING KEREM APPROVAL**
- Specified dual `SS-3235S-L1` (`C500055`, 1 shared Extended SKU `+\$3.00`) logic-gated MOSFET architecture (`Q1A//Q1B` + `Q4A//Q4B` 4× Basic `AO3401A`, `Q5`, `Q6`, `D4` `SS34`, `D5/D6` `1N4148WS`, `R41–R43` + `R7` reuse).
- Explicitly corrected prior `2×` MOSFET $P = I^2 R$ arithmetic error and resolved `U7` documentation mismatch (`XC6206P332MR-G`, NOT `MCP73831`).
- Held strictly out of `revision 37` pending Kerem's independent engineering review.
