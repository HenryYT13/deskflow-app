# DeskFlow Rev 3.0 — Prioritized Next Steps

Do **not** skip ahead to PCB modification or ordering until P0 gates are explicitly closed by the user and Kerem.

---

## P0 — Blocking Engineering & Hardware Verification Gates

### Task 1: Obtain Independent Electrical Engineering Review Sign-Off (Kerem)
- **Status:** Pending (review package delivered at `reports/ENGINEERING_REVIEW_KEREM.md`).
- **Why Necessary:** Automated ERC/DRC cannot guarantee battery safety, MOSFET SOA, back-feed prevention, or brownout hold-up stability.
- **Dependencies:** User sends `reports/ENGINEERING_REVIEW_KEREM.md` + `exports/DeskFlow_Rev3_KiCad_Fixed_Project.zip` to Kerem.
- **Relevant Files:** `reports/ENGINEERING_REVIEW_KEREM.md`, `KNOWN_ISSUES.md`, `kicad/`.
- **Acceptance Criteria:** Written approval (or specific schematic redlines) from Kerem covering:
  1. `rev 37` baseline power & `U7`/`R13–R15` (`66 Ω` series)/`U8` (`2.75 V`)/`U4`/`U5` brownout backup.
  2. Go / No-Go / modifications for the `SW4` (BAT) + `SW5` (MASTER Mode B) power-switch proposal.

### Task 2: Physically Measure Peripheral Breakout Pinouts (`J2–J7`)
- **Status:** Pending physical measurement by owner.
- **Why Necessary:** Off-the-shelf ST7789, MicroSD, MAX98357A, WS2812B, TTP223, and buzzer breakouts vary by vendor; a single swapped `VCC`/`GND` pin will destroy a module or the PCB.
- **Relevant Files:** `FIRMWARE_COMPATIBILITY.md`.
- **Acceptance Criteria:** Owner confirms exact Pin 1 → Pin N silkscreen markings on all 6 physical breakout modules match `J2–J7` (or lists exact pin swaps to apply before release).

---

## P1 — Post-Approval PCB Implementation & Enclosure Sync

### Task 3: Apply Approved Power / Pinout Updates on Cuprio Board `3F88A8`
- **Status:** Held (do NOT execute until Tasks 1 & 2 are closed).
- **Why Necessary:** Implements Kerem-approved `SW4`/`SW5` Mode B controls (plus any redlines from Tasks 1–2) directly on the live Cuprio Connect board (`3f88a833-6bbf-4639-8590-7c587f87fdb3`).
- **Suggested Approach:**
  1. Archive a pre-edit backup snapshot of `revision 37` before mutating Cuprio.
  2. Use `connect_patch_layout` (`validate_only: true` first) to apply only the Kerem-approved delta (`SW4`, `SW5` `C500055`; `Q1B`, `Q4A/B`, `Q5`, `Q6` `C15127`; `D4` `C8678`; `D5/D6` `C2128`; `R41–R43` `C25803`; `R7` reused; `J7` relocated to lower-left `(5.0, 56.0)`; `J1 + SW4 + SW5` aligned along top edge at `11.5 mm` pitch).
  3. Re-route open nets via `connect_route`, preserving `In1 GND` / `In2 3V3_MCU` planes, `93 Ω` USB diff pair, and all `ESP32-S3` GPIOs.
  4. Re-apply minimalist silkscreen (`SW4 BAT ON|OFF`, `SW5 MASTER ON|OFF`, relocated `J7 BUZZER`) and run `connect_checks`, `connect_electrical`, `connect_manufacturing`, and `connect_case`.
- **Acceptance Criteria:** `0` Cuprio blockers, `0` opens, `0` JLCPCB DFM findings, `USB_DP_MCU/DM_MCU` `~90–95 Ω`, `0` Case Studio errors.

### Task 4: Update Enclosure CAD for Internal Z-Height & Switch Slots
- **Status:** Pending final PCB revision.
- **Why Necessary:** Current `9.5 mm` Case Studio ceiling leaves only `1.0 mm` over `8.5 mm` `J2–J8` headers and does not clear upright `20.5 mm` `SC1/SC2` supercaps or plugged wire harnesses.
- **Relevant Files:** `reports/Enclosure_Clearance_Report_Rev37.txt`, `hardware/enclosure/` (or external SCAD).
- **Acceptance Criteria:** Enclosure internal headroom `>= 22–24 mm` (or `>= 16 mm` with `SC1/SC2` bent flat), `4× M3` posts aligned to `(4.5, 4.5)`, `(89.5, 4.5)`, `(4.5, 65.5)`, `(89.5, 65.5)`, plus top-wall cutouts for `J1` (and `SW4`/`SW5` if implemented).

---

## P2 — Final Release Verification & JLCPCB Quote Check

### Task 5: Manual Cuprio Web Export, KiCad Re-Fix & Live JLCPCB Quote Check
- **Status:** Pending Tasks 1–4.
- **Why Necessary:** Cuprio MCP cannot download export files; official Cuprio web export provides JLCPCB-calibrated `CPL.csv` rotations.
- **Suggested Approach:**
  1. Owner manually downloads the final Cuprio web export ZIP (`Gerbers`, `KiCad ZIP`, `BOM.csv`, `CPL.csv`, `DNP.csv`).
  2. Run `python3 hardware/deskflow-rev3/scripts/fix_and_verify_kicad.py <cuprio_export.zip>` to re-apply `J1 NP1/NP2` + `SC1/SC2 DNP` + courtyard checks and assert `ERC=0, DRC=0, Unconnected=0, Parity=0`.
  3. Upload Gerbers + BOM + calibrated CPL to JLCPCB's live quote tool (DO NOT PAY yet):
     - Confirm Green Economic PCBA subtotal (`~\$84.01` baseline / `~\$88.47` Mode B) — or test whether Matte Black qualifies for Economic PCBA without the `+\$17.50` Standard PCBA fee.
     - Visually inspect EVERY IC, diode, MOSFET, and connector orientation in JLCPCB's 3D SMT preview.
- **Acceptance Criteria:** Verified JLCPCB 3D placement preview with zero rotated parts, confirmed live subtotal near budget target, and explicit owner go-ahead before placing any order.
