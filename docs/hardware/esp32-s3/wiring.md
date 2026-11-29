# DeskFlow ESP32-S3 (`N16R8`) — Wiring Diagrams & Guide

> **PROPOSED / NOT PHYSICAL HARDWARE-VALIDATED**  
> Source of Truth: [`firmware-esp32/deskflow_s3/s3_hardware_config.h`](../../../firmware-esp32/deskflow_s3/s3_hardware_config.h) & [`firmware-esp32/deskflow_s3/deskflow_s3.ino`](../../../firmware-esp32/deskflow_s3/deskflow_s3.ino)

---

## 1. Simplified Hardware Overview

![DeskFlow ESP32-S3 N16R8 Overview](overview.png)

*Editable vector source: [`overview.svg`](overview.svg)*

---

## 2. Detailed Pin-to-Pin Wiring Diagram

![DeskFlow ESP32-S3 N16R8 Detailed Wiring Diagram](wiring.png)

*Editable vector source: [`wiring.svg`](wiring.svg)*

---

## 3. Passive Components & Electrical Checklist

| Circuit | Component / Connection | Engineering Reason |
|---|---|---|
| **MicroSD `MISO` (`GPIO13`)** | External **`10 kΩ` pull-up** to `3.3 V` *(recommended)* | Keeps `FSPIQ` idle `HIGH` cleanly during SD SPI initialization (`SD.begin`). |
| **MicroSD `CS` (`GPIO16`)** | Dedicated non-strapping GPIO | Eliminates Classic `GPIO5` boot-strapping risks; optional `10 kΩ` pull-up keeps card deselected before `setup()` runs. |
| **MicroSD Power (`3.3 V`)** | **`10 µF` + `100 nF`** decoupling across `VCC`/`GND` | Prevents local `3.3 V` droop during SD card write bursts. |
| **Speaker Amp `SD_MODE` (`GPIO18`)** | External **`100 kΩ` pull-down** from `GPIO18` to `GND` | Holds `MAX98357A` in `< 0.16 V` shutdown while `GPIO18` is high-Z during MCU reset; firmware actively locks `GPIO18` `LOW` at boot via `ensureAmpPinSafeLow()`. |
| **Speaker Amp Power (`5 V`)** | **`100–470 µF` bulk + `100 nF` ceramic** across `VIN`/`GND` | Absorbs `4 Ω` Class-D current spikes on the `5 V` rail; star-ground return away from `GPIO1` ADC divider. |
| **TFT Backlight (`GPIO2`)** | Optional `TFT_BLK` PWM or tied to `3.3 V` | Firmware drives `GPIO2 HIGH` in `setup()`. **Only use `GPIO2` if your display breakout has an onboard backlight FET/transistor (`<= 20 mA` GPIO limit)**; otherwise tie `BLK` directly to `3.3 V` and set `#define TFT_BLK -1`. |
| **USB-C & Back-Power Guard** | Native `USB` (`GPIO19/20`) vs `UART` (`43/44`) + 5V isolation | Dual-USB-C DevKits expose both ports; `USBMode=hwcdc,CDCOnBoot=cdc` uses the native `USB` port. Keep external `5 V` LED/speaker power isolated from PC USB VBUS unless your DevKit includes a VBUS blocking diode (share common `GND` only). |
| **Battery ADC (`GPIO1`)** | **`2:1` equal-value divider** (`1S <= 4.20 V` Li-Ion only) | Keeps `GPIO1` (`<= 2.1 V`) inside `3.3 V` ADC1 limits; `ADC1_CH0` is never blocked by Wi-Fi. |
| **RGB LED Variant (`GPIO38`/`48`)** | Both `GPIO38` (`v1.1`) and `GPIO48` (`v1.0`) kept unused | Official `ESP32-S3-DevKitC-1 v1.1` wires the onboard RGB LED to `GPIO38` (`v1.0` uses `GPIO48`), and `N16R8` clones vary. `TOUCH_INT_PIN` is assigned to `GPIO42` (`SD_CD_PIN = -1`) so both onboard LED pins stay unattached and guarded by `#error`; I2C touch polling (`GPIO8/9`) also works without `INT`. |
| **Strapping & Memory Guardrails** | Leave `GPIO0, 3, 26–38, 45–48` unattached to peripherals | `GPIO26–37` are internal Flash + `8 MB` OPI PSRAM (`GPIO35–37` are exposed on `J3` but MUST NOT be wired); `GPIO38` is `v1.1` onboard RGB; `GPIO47–48` switch to `1.8 V` on `-R16V` modules (`GPIO48` is `v1.0` RGB). |
