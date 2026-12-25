# DeskFlow Rev 3.0 — Engineering Review Report (For Kerem)

> **DESIGN & APPROVAL GATE**
> - **Cuprio Board (`3f88a833-6bbf-4639-8590-7c587f87fdb3`, `revision 37`):** All non-electrical industrial & KiCad parity refinements are complete and validated.
> - **Electrical Safety Approval:** **PENDING INDEPENDENT ENGINEERING REVIEW.** Existing electrical design is preserved unchanged (`115` parts, `270/270` routed); requested **`SW4` (BAT) and `SW5` (MASTER Mode B)** power switches are documented below as **pending approval** and are **not implemented** on this revision.
> - **Manufacturing Orders:** **NONE SUBMITTED.** No fabrication approval or payment has been executed.
> - **Recoverable Backups:** Both Cuprio `revision 25` (`../exports/rev25_backup_manifest.json`) and pre-edit `revision 35` (`../exports/DeskFlow_Rev3_Rev35_RawCuprio_Backup.zip`) are preserved intact.

---

## 1. Real PCB Views (Generated Directly from Actual PCB Data)

### 1.1 Assembled 3D & 2D Views (Cuprio `revision 37` — Actual Board)
- Top 3D: ![DeskFlow Rev 3.0 Rev 37 — Assembled 3D Top](../screenshots/rev37_cuprio/DeskFlow_Rev3_Rev37_Cuprio_3D.png)
- Bottom 3D: ![DeskFlow Rev 3.0 Rev 37 — Assembled 3D Bottom](../screenshots/rev37_cuprio/DeskFlow_Rev3_Rev37_Cuprio_3D_Bottom.png)
- Top 2D: ![DeskFlow Rev 3.0 Rev 37 — Top Copper & Silkscreen](../screenshots/rev37_cuprio/DeskFlow_Rev3_Rev37_Cuprio_Top.png)
- Bottom 2D: ![DeskFlow Rev 3.0 Rev 37 — Bottom Copper & Branding](../screenshots/rev37_cuprio/DeskFlow_Rev3_Rev37_Cuprio_Bottom.png)

### 1.2 Raytraced Bare-Board 3D, Top & Bottom Views (KiCad 10.0.8 — Actual `.kicad_pcb`)
- 3D Top Hero: ![DeskFlow Rev 3.0 — Raytraced 3D Top](../screenshots/kicad_raytraced/DeskFlow_Rev3_KiCad_3D_Hero.png)
- 3D Bottom: ![DeskFlow Rev 3.0 — Raytraced 3D Bottom](../screenshots/kicad_raytraced/DeskFlow_Rev3_KiCad_3D_Bottom.png)
- Top 2D: ![DeskFlow Rev 3.0 — Raytraced Top](../screenshots/kicad_raytraced/DeskFlow_Rev3_KiCad_Top.png)
- Bottom 2D: ![DeskFlow Rev 3.0 — Raytraced Bottom](../screenshots/kicad_raytraced/DeskFlow_Rev3_KiCad_Bottom.png)

---

## 2. KiCad Issues Fixed at Root Cause (Zero Rule Suppression)

| Issue | Baseline KiCad 10 Audit | Root-Cause Fix Applied (`../kicad/`) | Final KiCad 10 Result |
| :--- | :--- | :--- | :--- |
| **`J1` `NP1`/`NP2` Parity** | 2× `net_conflict` parity warnings | Removed non-electrical `NP1`/`NP2` pins & orphaned `no_connect` markers from `cuprio.kicad_sym` & `Cuprio.kicad_sch`; **preserved both physical `Ø0.6 mm` NPTH holes** `(at ±2.9 -1.206)` | **`0` parity warnings**; physical NPTH bosses intact |
| **`SC1`/`SC2` DNP & BOM Sync** | 2× `footprint_symbol_mismatch` parity warnings | Updated `SC1`/`SC2` in `Cuprio.kicad_sch` to `(in_bom no) (on_board yes) (dnp yes)` matching PCB attributes | **`0` parity warnings**; BOM & CPL exclude `SC1`/`SC2` |
| **Courtyard DRC Checks** | 5 courtyard rules set to `"ignore"` | Enabled all 5 rules (`courtyards_overlap: error`, `malformed_courtyard: error`, `missing_courtyard: warning`, `npth_inside_courtyard: warning`, `pth_inside_courtyard: warning`) | **`0` courtyard violations** |
| **Library Footprint Sync** | 7× `lib_footprint_mismatch` warnings | Synchronized `cuprio.pretty/*.kicad_mod` strokes with `Cuprio.kicad_pcb` | **`0` DRC warnings** |

---

## 3. Complete Validation Matrix

| Check Suite | Tool & Revision | Errors | Warnings / Findings | Notes |
| :--- | :--- | :---: | :---: | :--- |
| **KiCad Schematic ERC** | `kicad-cli 10.0.8 sch erc --severity-all` | **`0`** | **`0`** | `reports/KiCad10_ERC_Report.json` |
| **KiCad PCB DRC + Parity + Courtyards** | `kicad-cli 10.0.8 pcb drc --schematic-parity --severity-all` | **`0`** | **`0`** | `reports/KiCad10_DRC_Parity_Report.json` |
| **Cuprio Routing & ERC/DRC** | `connect_checks` (`rev 37`) | **`0`** | `9` advisory | `270/270` routed (`0` opens); `reports/ERC_DRC_Report_Rev37.txt` |
| **Cuprio Electrical / Diff Pairs** | `connect_electrical` (`rev 37`) | **`0`** | — | `USB_DP_MCU / USB_DM_MCU`: **`Z_diff = 93 Ω`**, `1.34 mm` skew |
| **JLCPCB Manufacturing DFM** | `connect_manufacturing` (`rev 37`) | **`0`** | **`0`** | **JLCPCB: PASS (`0` findings)** |
| **Enclosure & Connector Access** | `connect_case` (`rev 37`) | **`0`** | **`0`** | `99 × 75 × 18.5 mm` baseline; see Z-headroom note (`>= 22–24 mm` upright `SC1/SC2`) |

---

## 4. Items Requiring Kerem's Independent Electrical Engineering Approval

### A. Current `revision 37` Baseline Electrical Safety Audit
- [ ] **1. Battery & USB Protection:** Verify `F1`/`F2` (`3 A 16 V` PTCs), `Q1` (`AO3401A` reverse polarity), `D1` (`SRV05-4`), `D3` (`SMAJ5.0A`), and `U2` (`IP5306` standard non-I2C variant) charging/boost thermals and current limits.
- [ ] **2. Supercapacitor Brownout Backup:** Verify `U7` (`XC6206P332MR-G` `3.30 V` LDO) + `R13/R14/R15` (**wired in series = `66 Ω` total**, `~41 mA` peak inrush, `~20 min` full charge — confirm acceptable vs. lower resistance), `U8` (`TL431A-MS` `2.75 V` shunt) steady-state power dissipation, `U4` (`TPS61023`) hold-up duration, and `U5` (`TPS2116` `PWR_FAIL_N` on `GPIO38`) switchover glitch immunity.
- [ ] **3. Physical Peripheral Pinouts (`J2–J7`):** Confirm physical breakout module pin orders match `../FIRMWARE_COMPATIBILITY.md`.

### B. Pending Power-Switch Proposal (`SW4` BAT + `SW5` MASTER Mode B — NOT YET IMPLEMENTED)
- [ ] **4. `SW4` (`BAT ON/OFF`) Paralleled Back-to-Back Isolation:** Review `Q1A//Q1B` + `Q4A//Q4B` (4× Basic `AO3401A`, corrected $P = I^2 R$: `0.153 W/FET` @ `3 A, 25°C`, `0.236 W/FET` @ `3 A, 3.0 V` hot, `0.441 W/FET` @ `4.1 A` abs. peak) for transient current sharing & hot-plug SOA (or specify a lower-$R_{\text{DS(on)}}$ dual P-MOSFET upgrade).
- [ ] **5. `IP5306` + `D4` (`SS34`) USB-Only Bypass:** Confirm bench safety of bypassing `IP5306` via `D4` (`~4.5–4.6 V`) when `SW4 = OFF` with no battery attached, and verify `WS2812B` / `MAX98357A` margins at `~4.5 V`.
- [ ] **6. `SW5` (`MASTER ON/OFF` Mode B):** Verify `Q6` (`AO3401A` upstream `VBUS_5V → VBUS_SW` cutoff, zero USB-C back-feed), `Q5` (`AO3401A` `5V_SYS` cutoff), `D5`/`D6` (`1N4148WS` gate isolation), `R8/R9` ADC tap relocation to `VBAT_PMIC` (`<1 µA` shelf drain), and `SW5` Pole B pulling `U4` (`TPS61023 EN`) to `GND` when `OFF`.
- [ ] **7. Unified Top-Edge Mechanical Relocation:** Approve relocating `J7` (`BUZZER`) to lower-left `(5.0, 56.0)` so `J1` USB-C, `SW4` BAT, and `SW5` MASTER align along `y = 0` at `11.5 mm` pitch (`3.2 mm` actuator protrusion).
