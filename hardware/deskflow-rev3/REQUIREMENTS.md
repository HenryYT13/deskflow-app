# DeskFlow Rev 3.0 — Requirements Specification & Evolution

This document preserves **both** original baseline constraints and all subsequent owner-approved decisions. Where older draft targets conflict with newer owner approvals, the **Latest Confirmed Requirement** governs.

---

## 1. Non-Negotiable Hardware & Firmware Invariants

1. **Existing Cuprio Board Only:** Continue on Cuprio Connect board `3f88a833-6bbf-4639-8590-7c587f87fdb3` (`3F88A8`). Never create a replacement board.
2. **Mandatory MCU:** `ESP32-S3-WROOM-1U-N16R8` (`C3013946`, 16 MB Flash, 8 MB OPI PSRAM, external U.FL antenna connector).
3. **Zero Firmware GPIO Drift:** Preserve all GPIO assignments verified in `firmware-esp32/deskflow_s3/s3_hardware_config.h` (ST7789 SPI + PWM backlight, 3× TTP223 touch, MicroSD SPI, MAX98357A I2S + `SD_MODE`, WS2812B 5 V level-shifted data, Buzzer, UART0/I2C, `GPIO1` VBAT ADC, `GPIO38` `PWR_FAIL_N`).
4. **Preserved `J3` Connector:** Keep `J3` (3× TTP223 touch) as a **1×5** header (`C55218896`); do not alter without explicit approval.
5. **Mandatory Brownout Backup:** Preserve 1S2P supercapacitor backup (`SC1`/`SC2` DNP, locally sourced `3.0 V 3.3 F` installed by a qualified technician) + `U7` (`XC6206P332MR-G`) + `U8` (`TL431A-MS` `2.75 V` clamp, retained until independently reviewed) + `U4` (`TPS61023DRLR`) + `U5` (`TPS2116DRLR`).
6. **Preserved Existing Controls:** Keep `SW1` (`RST`), `SW2` (`BOOT`), and `SW3` (`IP5306 KEY`).
7. **Safety & Manufacturing Gate:** Never approve fabrication, click Sign off in Cuprio, or submit orders/payments without independent qualified engineering approval (Kerem) AND explicit owner authorization. Never suppress KiCad ERC/DRC/courtyard/parity errors to obtain a passing result.

---

## 2. Requirements Evolution Table (Baseline vs. Latest Confirmed)

| Area | Original Early Target | Latest Confirmed Owner Decision | Status in `rev 37` / `kicad/` |
| :--- | :--- | :--- | :--- |
| **PCB Stackup & Assembly** | Compare 2L vs 4L; double-sided SMT allowed; board size flexible | **4-layer PCB, single-sided Top SMT**, JLCPCB Economic PCBA (`94.0 × 70.0 × 1.6 mm`, zero bottom SMD) | **Implemented & verified** |
| **Order Quantity** | 5 PCBs fabricated, 2 assembled | **Preserved:** 5 bare 4-layer PCBs, 2 assembled boards | **Preserved** |
| **Manufacturing Cost Target** | Initial target USD 50–60; `<8` Extended SKUs where feasible | Owner accepted `\$80.99` (later reconciled to **`\$84.01`** on `rev 37` with live JLCPCB Preferred waivers) and targets **near USD 90 (`\$88.47` est.)** with post-approval Mode B switches; never sacrifice protection/brownout backup to cut cost | **Verified (`\$84.01` baseline / `\$88.47` Mode B est.)** |
| **Headers (`J2–J8`)** | Compare factory SMT vs. local technician soldering | **Keep factory-assembled Top SMT headers** with SKU consolidation (`1×6` shared across `J4/J5/J8`, `1×3` shared across `J6/J7`, `J3` preserved `1×5`) | **Implemented & verified** |
| **IP5306 Variant** | Compare standard vs. I2C; do not assume I2C | **Standard non-I2C `IP5306` (`C181692`)** — verified zero I2C PMIC driver in `deskflow_s3.ino` | **Implemented & verified** |
| **Solder Mask** | Prefer Matte Black if compatible with Economic PCBA without extra fees | **Retain Green solder mask** (JLCPCB 4L Economic PCBA restricts mask to Green without `+\$17.50` Standard PCBA fee) | **Implemented (`mask: green`)** |
| **Industrial Design** | Commercial science-fair aesthetic; minimalist silkscreen | **Implemented in `rev 37`:** `DeskFlow` + centered `REV 3.0`, hidden passive refs (`R1–R39`, `C1–C40`, `L1–L3`, `Q1–Q3`, `D2`, `U1`) preserved in CAD/BOM/assembly, `POWER`/`CORE`/`BACKUP`/`PERIPHERALS` zones, enlarged pinouts, bottom branding & `SC1/SC2` `+`/`-` polarity | **Implemented & verified** |
| **KiCad Quality** | Clean KiCad export | **Fixed in `kicad/`:** `J1 NP1/NP2` parity fixed (NPTH preserved), `SC1/SC2` DNP & `in_bom no` synced, all 5 courtyard rules enabled (`ERC=0, DRC=0, Parity=0`) | **Implemented & verified** |
| **Power Switches (`SW4` BAT + `SW5` MASTER Mode B)** | Requested after `rev 25`: `SW4` dedicated battery isolation (USB-only kept), `SW5` Mode B disables system & charging when OFF, aligned on top edge with `J1` | **Architecture specified & approved visually; electrical implementation HELD pending Kerem's independent engineering review** | **Pending Kerem sign-off (NOT on `rev 37`)** |
| **Physical Module Pinouts (`J2–J7`)** | Do not assume unverified peripheral pinouts | **Draft status maintained** until physical breakout modules are bench-verified | **Pending physical measurement** |
