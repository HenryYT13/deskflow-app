# DeskFlow Rev 3.0 — Factory-SMT Cost-Optimization Study (`revision 37`)

> **Date:** 2026-12-25  
> **Scope:** Read-only empirical BOM & JLCPCB Economic PCBA cost analysis for **5 bare 4-layer PCBs + 2 assembled Top SMT boards** (board `3F88A8`, `revision 37`).  
> **Non-Negotiable Constraints Preserved:** Factory Top SMT assembly, mandatory `ESP32-S3-WROOM-1U-N16R8` (`C3013946`), mandatory 1S2P supercapacitor brownout backup (`U7`, `U8` OVP clamp, `U4`, `U5`, `SC1`/`SC2` DNP), full USB/battery protection (`D1`, `D3`, `F1`, `F2`, `Q1`), preserved `J3` as `1×5`, and 4-layer Green HASL Economic PCBA. **No PCB modifications were made.**

---

## 1. Live Baseline Cost Reconciliation (`$90.45` Live vs. `$84.01` Handover)

Live `connect_cost` execution on `2026-12-25T06:08:56Z` revealed a **`+$6.44` gap** vs. the earlier manual estimate in [../COST_ANALYSIS.md](../COST_ANALYSIS.md):

| Cost Component | Handover Estimate (`COST_ANALYSIS.md`) | Live `connect_cost` (`2` Assembled / `5` Bare) | Live `connect_cost` (`5` Assembled / `5` Bare) | Delta Cause |
| :--- | :---: | :---: | :---: | :--- |
| Bare 4L Green PCB (`94×70 mm`, 5 pcs) | `$7.00` | `$7.00` | `$7.00` | Identical |
| Economic PCBA Setup + Stencil (Top) | `$9.50` | `$9.71` (`$8.18 + $1.53`) | `$9.71` | Live FX / fee schedule |
| Solder Joints (`350` joints/brd) | `$1.13` | `$1.12` (`$0.0016`/joint) | `$2.80` | Identical |
| Extended Part Loading (`15` SKUs) | `$45.00` (`$3.00` ea) | **`$46.05`** (`$3.07` ea) | `$46.05` | `+$0.07`/SKU FX rounding |
| Components + MOQ / Attrition | `$21.38` (`$20.18 + $1.20`) | **`$26.57`** | `$56.98` | Real JLCPCB MOQ/attrition (`36× C45783`, `5× U4`, `5× U6`, `5× U7`, `8× Q1/Q2`, `10× L1–L3`) |
| **Estimated Manufacturing Subtotal** | **`$84.01`** | **`$90.45`** (`$45.23`/brd) | **`$122.54`** (`$24.51`/brd) | Excludes shipping, VAT/duties, and local `SC1`/`SC2` |

*(Adding the pending Mode B `SW4`/`SW5` proposal adds `1` Extended SKU `$3.07` + `~$1.50` Basic parts/joints → **`~$95.00` live** for 2 assembled boards.)*

---

## 2. Exhaustive Audit of All 15 Paid Extended SKUs Against JLCPCB's Full Economic Catalog

To avoid assuming `rev 37` is already at its minimum cost, all **15 Paid Extended SKUs** were cross-checked against (a) the complete **JLCPCB Economic Parts database** (`2,004` total / `1,556` active in-stock **Basic + Preferred Extended** SKUs synced `2026-12-18`) and (b) live **`connect_search_parts`** queries (`2026-12-25`):

| # | Ref(s) | Current Extended SKU | Live Stock | Basic / Preferred Extended (`$0` Fee) Exists? | Verified Live Finding & Engineering Trade-Off |
| :-: | :--- | :--- | :---: | :---: | :--- |
| 1 | `U8` | `TL431A-MS` (`C19272793`) | `330,534` | **YES — `BASIC`!** | **`CJ431` (`C3113`, `BASIC`, `350,727` stk, `$0.0339`, `MOQ=1`, `SOT-23`)** has **identical pinout (`1=R, 2=K, 3=A`)** and specs (`±0.5%`, `100 mA`). **Verified zero-compromise saving: `-$3.05`.** |
| 2 | `U3` | `TLV62569DBVR` (`C141836`) | `516,802` | **YES (`Preferred`), NOT net-cheaper** | `TPS54331DR` (`C9865`, `Preferred`, `$0.28`, `425k` stk) & `XL1509-ADJE1` (`C74192`, `Preferred`, `$0.27`) are non-synchronous (`570 kHz` / `150 kHz`) and require a `4.7–22 µH` inductor (`L2`), adding a **new `$3.07` Extended inductor SKU** (breaking `L1–L3` `1 µH` sharing) and canceling the saving. `AMS1117-3.3` (`C6186`, Basic) fails thermally (`1.36 W` @ `0.8 A`) and drops out at `4.5 V`. **Keep `TLV62569DBVR`.** |
| 3 | `U6` | `SN74AHCT1G125DBVR` (`C7484`) | `13,116` | **TRAP on IC / Possible via Basic discretes** | `SN74LVC4245APWR` (`C7859`) is `Preferred` (`$0` fee) **but requires `MOQ = 22` (`$9.24` parts → `+$5.50` MORE expensive!)**. `74HC14D` (`C5605`, Basic) has `V_IH = 3.5 V` at `5 V` (marginal for `3.3 V` ESP32). Only viable `$0`-fee alternative is a **Basic discrete shifter** (`2N7002` `C8545` Basic `4.3M` stk or `MMBT3904` `C20526` Basic + existing `1 kΩ`/`330 Ω` resistors → **`-$3.55` net**), **ONLY if Kerem verifies `800 kHz` WS2812B rise-time margin**. |
| 4 | `U1` | `ESP32-S3-WROOM-1U-N16R8` (`C3013946`) | `20,153` | **None (0 in catalog)** | Mandatory MCU; fixed (`$11.66` parts + `$3.07` Extended = `$14.73`). |
| 5 | `J1` | `TYPE-C-31-M-12` (`C165948`) | `191,034` | **None (0 USB-C in catalog)** | `C2765186`/`C393939`/`C2927038`/`C2988369` are all Extended; unit-price delta is only `-$0.23` for 2 boards (not worth footprint change). |
| 6 | `F1, F2` | `1812L300/16GR` (`C18198349`) | `75,693` | **None (0 PTCs in catalog)** | Already consolidated across USB & battery (`1` SKU for 2 fuses). |
| 7 | `J9` | `WAFER-PH2.0-2PWB` (`C3029440`) | `244,122` | **None (0 wire-to-board in catalog)** | No Basic/Preferred alternative. *(Note: `ZX-XH2.54-2PWT` `C7429671` is Extended at same `$0.06` price if Kerem upgrades `J9` from `2 A` to `3 A` per finding `T1`.)* |
| 8 | `U2` | `IP5306` (`C181692`) | `28,894` | **None (0 charger+boost in catalog)** | Only `TP4056`/`TP4054`/`TP4057` exist in Preferred (charger-only, no `5 V / 2.1 A` boost). |
| 9 | `L1–L3` | `SWPA4030S1R0NT` (`C42193`) | `6,436` | **None (0 power inductors `>=1 A`)** | All 13 Basic/Preferred inductors are `<= 400 mA` signal chip inductors. `L1–L3` are already maximally consolidated into `1` shared SKU! |
| 10 | `U4` | `TPS61023DRLR` (`C919459`) | `5,484` | **None (0 `<1 V` boosts in catalog)** | Only `TPS61040` (`1.8 V` min, `400 mA` sw) exists — cannot extract deep supercap energy down to `0.7 V`. |
| 11 | `U5` | `TPS2116DRLR` (`C3235557`) | `32,100` | **None (0 power muxes in catalog)** | Required for glitch-free priority muxing + `PWR_FAIL_N` early warning. |
| 12 | `J2` | `1×8` Female SMT (`C48641756`) | `5,618` | **None (0 headers in catalog)** | Candidate for header SKU consolidation (see Section 3). |
| 13 | `J3` | `1×5` Female SMT (`C55218896`) | `1,004` | **None** | **Mandatory `1×5` preserved** per requirements. |
| 14 | `J4, J5, J8` | `1×6` Female SMT (`C55218897`) | **`415`** *(low)* | **None** | Already consolidated across 3 headers; low stock watch (`415` pcs). |
| 15 | `J6, J7` | `1×3` Female SMT (`C55218894`) | **`683`** *(low)* | **None** | Candidate to merge `J6` + `J7` into a single `1×6` (`3+3` pins) sharing `J4/J5/J8` (`-$3.07` + clears `C55218894`). |

*(Note: Both currently used Preferred Extended waivers — `D1 SRV05-4` `C7420376` and `D3 SMAJ5.0A` `C2925443` — were verified live as `library: "preferred"` with `$0.00` fee, already saving `$6.14`!)*

---

## 3. Ranked Factory-SMT Cost-Reduction Options (Zero Safety Compromise)

| Option | Change Description | Net Saving (2 Assembled) | Resulting Live Subtotal | Safety / Engineering Impact | Approval Required |
| :--- | :--- | :---: | :---: | :--- | :--- |
| **Baseline (`rev 37`)** | Current verified BOM (`15` Paid Extended SKUs) | `$0.00` | **`$90.45`** | Verified baseline | — |
| **Opt 1 — `U8 → CJ431` (`C3113`)** | Swap Extended `TL431A-MS` (`C19272793`) → **Basic `CJ431` (`C3113`)** | **`-$3.05`** | **`$87.40`** | **Zero compromise** — identical SOT-23 pinout (`1=R, 2=K, 3=A`), `±0.5%`, `100 mA`, `350k` stock. | Kerem + Owner |
| **Opt 2 — Merge `J6` + `J7` into `1×6`** | Combine 3-pin WS2812B (`J6`) + 3-pin Buzzer (`J7`) into one `1×6` SMT female header (sharing `J4/J5/J8` SKU; `J3` stays `1×5`) | **`-$3.30`** | **`$84.10`** *(cumul.)* | **Low risk** — both `J6` and `J7` are wired harnesses; eliminates `C55218894` (`683` stk). Requires clear silkscreen divider (`1–3 LED | 4–6 BUZ`) and swap to high-stock `1×6` SKU if `C55218897` runs low. | Owner |
| **Opt 3 — `U6` Basic Discrete Shifter** | Replace `SN74AHCT1G125` (`C7484`, Extended `$3.07 + $0.67`) with Basic `2N7002` (`C8545`) or `MMBT3904` (`C20526`) shifter | **`-$3.55`** | **`$80.55`** *(cumul.)* | **Moderate engineering risk** — open-drain pull-up rise time vs. `6.5 ns` push-pull on `800 kHz` WS2812B. **Only adopt if Kerem approves timing margin.** | Kerem + Owner |
| **Opt 4 — Consolidate `J4/J5/J8` onto `1×8`** | Use `C48641756` (`1×8`, `5,618` stk) for `J2, J4, J5, J8` (2 spare `NC`/keyed pins on `J4/J5/J8`) | **`-$3.07`** *(or `-$6.14` w/ Opt 2)* | **`~$77.50`** *(w/ Opts 1–3)* | **Mechanical UX trade-off** — `2` unused pins on `J4/J5/J8` increase mis-plugging risk unless blocked with key plugs; eliminates `415`-pc `C55218897` stock risk. | Owner |
| **Opt 5 — Order 5 Assembled Boards** | Amortize `$62.76` fixed fees across `5` boards instead of `2` | `-$20.72`/brd (`+$32.09` total) | **`$122.54`** (`$24.51`/brd) | Cuts per-unit cost by **`46%`** with zero design changes. | Owner |

---

## 4. Why `$50–$60` Is Provably Unreachable Under Factory-SMT Economic PCBA

Even after exhausting every verified Basic and Preferred Extended part in JLCPCB's entire 1,556-part Economic catalog:
- **Irreducible Fixed Floor (5 bare 4L PCBs + 2 assembled Top SMT):**
  - Bare 4L Green PCB (5 pcs): `$7.00`
  - Economic PCBA setup + stencil + joints: `$10.83`
  - Mandatory non-Basic/non-Preferred core Extended SKUs (`U1`, `J1`, `F1/F2`, `J9`, `U2`, `L1–L3`, `U3`, `U4`, `U5` = **`9` irreducible SKUs**): `9 × $3.07 = $27.63`
  - Mandatory `J3` (`1×5`) + minimum `1` consolidated factory SMT header SKU (`2` header SKUs): `2 × $3.07 = $6.14`
  - Live component cost + MOQ/attrition (`U1` alone is `$11.66` for 2 pcs): `~$25.00`
  - **Mathematical Minimum Factory-SMT Floor (`11` Extended SKUs, Opts 1–4 all applied):** **`~$76.60`** (`~$84.10` with safe Opts 1–2 only; `~$87.40` with zero-trade-off Opt 1 only).
- **Conclusion:** The original `$50–$60` budget target cannot be reached while preserving factory SMT assembly, `ESP32-S3-WROOM-1U-N16R8`, 4-layer Economic PCBA, full protection, and brownout backup. **Recommended low-risk path:** apply **Opt 1 (`CJ431` `C3113`, `-$3.05`)** during the post-Kerem revision (and optionally **Opt 2** if the owner accepts combining `J6+J7` onto `1×6`), keeping `rev 37` around **`$84–$87` live** (or **`~$89–$92` live** if Mode B `SW4`/`SW5` is approved).
