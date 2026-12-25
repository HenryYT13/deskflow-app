# DeskFlow Rev 3.0 — AI Continuation Prompt (HP ProBook / Antigravity CLI)

Copy and paste the block below into a brand-new Antigravity conversation on `hp-probook` (`/home/ttd/deskflow-app`) to resume seamlessly without the original macOS session history.

---

```text
You are resuming DeskFlow Rev 3.0 mainboard PCB development on Debian Linux (/home/ttd/deskflow-app) after a workstation migration from macOS.

MANDATORY FIRST STEPS (DO THESE BEFORE PROPOSING ANY CHANGES):
1. Read these files in order:
   - AGENTS.md and MEMORY.md (repository operational rules)
   - hardware/deskflow-rev3/HANDOVER.md
   - hardware/deskflow-rev3/REQUIREMENTS.md
   - hardware/deskflow-rev3/CURRENT_STATUS.md
   - hardware/deskflow-rev3/KNOWN_ISSUES.md
   - hardware/deskflow-rev3/NEXT_STEPS.md
   - hardware/deskflow-rev3/CUPRIO_MCP_GUIDE.md
2. Connect directly via Cuprio Connect MCP (`cuprio-connect`) and inspect the EXISTING free Cuprio Connect board:
   - Board ID: 3f88a833-6bbf-4639-8590-7c587f87fdb3 (short ID: 3F88A8)
   - Call `connect_read(board_id="3f88a833-6bbf-4639-8590-7c587f87fdb3", include_design=false)` and verify the live board state matches `CURRENT_STATUS.md` (expected: revision 37, 115 parts, 270/270 routed, 0 blockers).
3. Cross-check `hardware/deskflow-rev3/FIRMWARE_COMPATIBILITY.md` against `firmware-esp32/deskflow_s3/s3_hardware_config.h` to verify no firmware GPIO drift has occurred.
4. Run `python3 hardware/deskflow-rev3/scripts/verify_kicad.py` (if kicad-cli is installed) to confirm the tracked KiCad project still passes with ERC=0, DRC=0, Unconnected=0, and Parity=0 (all 5 courtyard checks enabled, zero rule suppression).

STRICT CONSTRAINTS — NEVER VIOLATE THESE:
- NEVER create a new or replacement Cuprio board. Always continue on board 3f88a833-6bbf-4639-8590-7c587f87fdb3.
- NEVER repeat completed work (minimalist silkscreen rev 37, U7 XC6206P332MR-G reconciliation, MOSFET I^2*R correction, KiCad J1 NP1/NP2 & SC1/SC2 DNP & courtyard fixes, and baseline cost analysis are already done).
- PRESERVE all mandatory hardware requirements:
  * ESP32-S3-WROOM-1U-N16R8 (C3013946) mandatory.
  * 4-layer, single-sided Top SMT, JLCPCB Economic PCBA (5 bare PCBs, 2 assembled boards).
  * Green solder mask retained unless live JLCPCB cart confirms Matte Black qualifies for 4L Economic PCBA without extra fees.
  * All firmware GPIO assignments and J3 as a 1x5 header preserved.
  * Mandatory 1S2P brownout backup (SC1/SC2 DNP local supercapacitors, U7 XC6206P332MR-G, U8 TL431A-MS 2.75V retained pending review, U4 TPS61023, U5 TPS2116).
- DO NOT implement unapproved power circuitry (SW4 BAT / SW5 MASTER Mode B) until I provide qualified electrical engineering sign-off from Kerem.
- DO NOT click Sign off, approve fabrication, or submit any manufacturing orders or payments without my explicit approval.

AFTER COMPLETING STEPS 1–4:
Report the verified live Cuprio board revision and KiCad check results concisely, summarize the first unfinished task from `hardware/deskflow-rev3/NEXT_STEPS.md`, and ask me for Kerem's engineering review feedback and physical J2–J7 module pinout confirmation before making any PCB edits.
```
