# DeskFlow Rev 3.0 — Manufacturing & Assembly Cost Analysis

> **Status:** Estimates derived from live JLCPCB SMT component API pricing and published JLCPCB Economic PCBA fee schedules (Dec 2026) for **5 bare PCBs + 2 assembled boards**. Excludes international courier shipping, customs/VAT, and locally sourced DNP supercapacitors (`SC1`/`SC2`). Always verify final totals in JLCPCB's live checkout cart before ordering.  
> **Live `connect_cost` Update (2026-12-25):** Cuprio's live JLCPCB quote estimator (`connect_cost(boards=2)`) returns **`\$90.45`** (`\$7.00` bare + `\$56.88` assembly [`15 × \$3.07` Extended] + `\$26.57` parts incl. actual MOQ/attrition), or **`\$122.54`** (`\$24.51`/brd) for 5 assembled boards. See the full factory-SMT optimization study and verified Basic `CJ431` (`C3113`, `-\$3.05`) drop-in in [`reports/COST_OPTIMIZATION_STUDY_REV37.md`](reports/COST_OPTIMIZATION_STUDY_REV37.md).

---

## 1. Current Verified `revision 37` vs. Post-Approval Mode B (`SW4`/`SW5`)

| Line Item | `rev 37` Baseline (Green Econ. PCBA) | Post-Approval Mode B (Green Econ. PCBA) | Mode B (Matte Black — If Forced to Std. PCBA) |
| :--- | :---: | :---: | :---: |
| 4-Layer Bare PCB (`94×70 mm`, 5 pcs, `1.6 mm`, HASL) | `\$7.00` | `\$7.00` | `\$7.00–\$9.00` |
| PCBA Setup Fee (Single-Sided Top) | `\$8.00` (Economic) | `\$8.00` (Economic) | `\$25.50` (Standard, `+\$17.50`) |
| Stencil Fee (Single-Sided Top) | `\$1.50` | `\$1.50` | `\$1.50` |
| Solder Joints (`\$0.0017`/joint, 2 boards) | `\$1.13` | `\$1.27` | `\$1.27` |
| Components (2 assembled boards, excl. 2 DNP supercaps) | `\$20.18` (`113` SMT/brd) | `\$21.50` (`126` SMT/brd) | `\$21.50` |
| Attrition / Reel Minimums (est.) | `\$1.20` | `\$1.20` | `\$1.20` |
| Paid Extended Feeder Fees (`\$3.00`/unique SKU) | `\$45.00` (`15` SKUs) | `\$48.00` (`16` SKUs) | `\$48.00` (`16` SKUs) |
| Preferred Extended Waivers (`SRV05-4`, `SMAJ5.0A`) | `\$0.00` (`2` SKUs) | `\$0.00` (`2` SKUs) | `\$0.00` (`2` SKUs) |
| **Estimated JLCPCB Manufacturing Subtotal** | **`\$84.01`** | **`\$88.47`** | **`\$105.97–\$107.97`** |

---

## 2. Why the Design Exceeds the Initial USD 50–60 Target (Trade-Off Record)

The initial planning brief targeted USD 50–60 and `<8` unique Extended Parts. Engineering analysis showed why reaching USD 50–60 would require compromising mandatory requirements, which the owner explicitly rejected:
1. **Mandatory Extended ICs & Connectors (`15` SKUs = `\$45.00` alone):**
   - `ESP32-S3-WROOM-1U-N16R8`, `USB-C`, `JST-PH`, `IP5306`, `1 µH` shared inductor, `TLV62569`, `TL431A-MS`, `TPS61023`, `TPS2116`, `SN74AHCT1G125`, `3 A PTC`, plus `4` consolidated SMT header SKUs (`1×8`, `1×5`, `1×6`, `1×3`) = `15` unique Extended SKUs (`\$45.00` feeder fees + `~\$20.18` for 2 boards of parts = `\$65.18` before PCB/setup/stencil!).
   - Every possible Basic substitution (`AO3401A`, `AO3400A`, `XC6206P332MR-G`, `1N4148WS`, `KT-0805G`, `KT-0603R`, `TS-1187A`, all R/C values) AND both verified live Preferred Extended waivers (`SRV05-4` `C7420376`, `SMAJ5.0A` `C2925443`, saving `\$6.00`) are ALREADY applied.
2. **2-Layer vs. 4-Layer Comparison:**
   - Bare 2-layer PCB (`5` pcs `<100×100 mm`) is `\$2.00` vs. `\$7.00` for 4-layer — only **`\$5.00` difference**.
   - **Owner approved 4-layer** because `\$5.00` buys unbroken `In1 GND` + `In2 3V3_MCU` planes, controlled `93 Ω` USB differential impedance, lower switching EMI, and effortless routing without double-sided SMT fees.
3. **Factory-Assembled SMT Headers vs. Local Technician Soldering:**
   - Dropping the `4` factory SMT header SKUs (`J2–J8`) saves `4 × \$3.00 = \$12.00` in Extended fees + `~\$1.50` parts (`-\$13.50` at JLCPCB), **but** adds local procurement (`~\$3–\$5`) + technician manual soldering/inspection labor (`~\$10–\$20+` for 2 boards × 37 pins each + rework risk).
   - **Owner approved keeping factory-assembled SMT headers** for reliability, cleanliness, and zero manual alignment risk.
4. **Green vs. Matte Black Solder Mask:**
   - Retaining **Green** guarantees 4-layer Economic PCBA (`\$8.00` setup) with `\$0` surcharge, saving `\$17.50–\$19.50` vs. 4-layer Black Standard PCBA (`\$25.50` setup).
