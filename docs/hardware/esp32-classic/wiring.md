# DeskFlow ESP32 Classic (`ESP32-WROOM-32`) — Wiring Diagrams & Guide

**Source of Truth:** [`firmware-esp32/khkt/hardware_config.h`](../../../firmware-esp32/khkt/hardware_config.h) & [`firmware-esp32/khkt/khkt.ino`](../../../firmware-esp32/khkt/khkt.ino)

---

## 1. Simplified Hardware Overview

![DeskFlow ESP32 Classic Overview](overview.png)

*Editable vector source: [`overview.svg`](overview.svg)*

---

## 2. Detailed Pin-to-Pin Wiring Diagram

![DeskFlow ESP32 Classic Detailed Wiring Diagram](wiring.png)

*Editable vector source: [`wiring.svg`](wiring.svg)*

---

## 3. Passive Components & Electrical Checklist (Verified Against Docs & Firmware)

| Circuit | Component / Connection | Why Required |
|---|---|---|
| **MicroSD `CS` (`GPIO5`)** | External **`10 kΩ` pull-up** from `GPIO5` to `3.3 V` *(no pull-down)* | `GPIO5` is a strapping pin (`VSPI CS0`); keeps SD deselected (`HIGH`) during cold boot and avoids bus contention with `ST7789`. Use a passive `3.3 V` SD module without `TXS0108E` pull-downs. |
| **MicroSD `MISO` (`GPIO13`)** | External **`10 kΩ` pull-up** to `3.3 V` (recommended) | `SPI.begin()` overrides internal pull-ups on GPIO Matrix MISO; external pull-up ensures reliable SPI card initialization (`0xFF` idle). |
| **MicroSD Power (`3.3 V`)** | **`10 µF` + `100 nF`** decoupling across module `VCC`/`GND` | Stabilizes `3.3 V` rail during SD init/write bursts. |
| **Speaker Amp `SD_MODE` (`GPIO17`)** | External **`100 kΩ` pull-down** from `GPIO17` to `GND` | Holds `MAX98357A` in `< 0.16 V` shutdown while `GPIO17` is high-Z during ESP32 reset, preventing startup pops. |
| **Speaker Amp Power (`5 V`)** | **`100–470 µF` bulk + `100 nF` ceramic** across `MAX98357A VIN`/`GND` | Prevents `5 V` brownout dips during bass transients into a `4 Ω` speaker load. Power from `5 V`, never the `3.3 V` LDO; keep external `5 V` isolated from PC USB VBUS unless your DevKit has a blocking diode (share `GND` only). |
| **Battery Monitor (`GPIO34`)** | **`2:1` equal-value divider** (`R1 = R2`, **`1S Li-Ion <= 4.20 V` only**) | `readBatteryVoltage()` computes `(adcMv / 1000.0f) * 2.0f` (`ADC_11db`), putting `<= 2.10 V` on `GPIO34`. Keep star GND away from speaker return currents. |
| **Buzzer (`GPIO32`)** | Passive/active stage (`HIGH` idle, `tone()` active) | Drive inductive buzzer coils via a transistor + flyback diode rather than sinking coil inductance directly into `GPIO32`. |
| **Tactile Buttons (`14, 27, 26`)** | Momentary switches between GPIO and `GND` | Firmware configures `INPUT_PULLUP`; pressing pulls `LOW`. |
| **WS2812B LED Ring (`GPIO2`)** | Optional `330–470 Ω` series resistor on `DIN`, `5 V` + `GND` | Protects data line; keep `GPIO2` un-pulled `HIGH` during boot (strapping pin). |

---

## 4. Resolved Pin Reassignments from Initial Audit

1. **MicroSD `MISO`:** Initial proposal `GPIO19` conflicted with `TFT_DC` (`GPIO19`) → moved to **`GPIO13`**.
2. **I2S `BCLK`:** Initial proposal `GPIO26` conflicted with `BTN_PREV` (`GPIO26`) → moved to **`GPIO33`**.
3. **Speaker `AMP_EN`:** Initial proposal `GPIO21` conflicted with `TFT_CS` (`GPIO21`) → moved to **`GPIO17`**.
