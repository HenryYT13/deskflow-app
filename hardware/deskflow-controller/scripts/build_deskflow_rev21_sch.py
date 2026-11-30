#!/usr/bin/env python3
"""Generate DeskFlow Controller Rev 2.1 (Module-First Architecture) KiCad 8 Schematics,
run strict KiCad-compliant ERC (explicit junctions only, zero collinear pass-throughs),
export split JLCPCB SMT vs External/Manual Module BOM CSVs, and render multi-page vector PDF.

HARD BOUNDARY: Never creates or modifies .kicad_pcb, Gerbers, drill files, or JLCPCB CPL.
"""

from __future__ import annotations

import csv
import json
import math
import os
import uuid
from dataclasses import dataclass, field
from typing import Dict, List, Optional, Set, Tuple

import cairo

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
DOCS_DIR = os.path.join(ROOT, "docs")


def snap(val: float) -> float:
    return round(round(val / 1.27) * 1.27, 4)


def pt_key(x: float, y: float) -> Tuple[float, float]:
    return (round(x, 2), round(y, 2))


def gid(seed: str) -> str:
    return str(uuid.uuid5(uuid.NAMESPACE_URL, f"deskflow-rev21:{seed}"))


@dataclass
class SymPin:
    num: str
    name: str
    etype: str  # power_in, power_out, input, output, bidirectional, open_collector, passive, no_connect
    x: float    # symbol space (+Y up)
    y: float
    angle: int  # 0=right, 90=up, 180=left, 270=down
    length: float = 2.54
    style: str = "line"
    hide: bool = False


@dataclass
class SymShape:
    kind: str  # rect, poly, circle
    pts: List[Tuple[float, float]] = field(default_factory=list)
    fill: str = "background"
    radius: float = 0.0
    center: Tuple[float, float] = (0.0, 0.0)


@dataclass
class SymDef:
    name: str
    ref_prefix: str
    default_val: str
    footprint: str = ""
    datasheet: str = "~"
    descr: str = ""
    is_power: bool = False
    hide_pin_names: bool = False
    hide_pin_numbers: bool = False
    shapes: List[SymShape] = field(default_factory=list)
    pins: List[SymPin] = field(default_factory=list)


def make_two_pin_passive(name: str, ref: str, val: str, fp: str, descr: str, kind: str) -> SymDef:
    s = SymDef(name=name, ref_prefix=ref, default_val=val, footprint=fp, descr=descr, hide_pin_names=True, hide_pin_numbers=True)
    if kind == "R":
        s.shapes.append(SymShape("rect", [(-1.016, 2.54), (1.016, -2.54)], fill="none"))
        s.pins = [SymPin("1", "~", "passive", 0, 3.81, 270, 1.27), SymPin("2", "~", "passive", 0, -3.81, 90, 1.27)]
    elif kind == "C":
        s.shapes.append(SymShape("poly", [(-2.032, 0.762), (2.032, 0.762)], fill="none"))
        s.shapes.append(SymShape("poly", [(-2.032, -0.762), (2.032, -0.762)], fill="none"))
        s.pins = [SymPin("1", "~", "passive", 0, 3.81, 270, 3.048), SymPin("2", "~", "passive", 0, -3.81, 90, 3.048)]
    elif kind == "CP":
        s.shapes.append(SymShape("rect", [(-2.032, 0.762), (2.032, 0.254)], fill="outline"))
        s.shapes.append(SymShape("poly", [(-2.032, -0.762), (2.032, -0.762)], fill="none"))
        s.shapes.append(SymShape("poly", [(-1.651, 2.032), (-1.143, 2.032)], fill="none"))
        s.shapes.append(SymShape("poly", [(-1.397, 2.286), (-1.397, 1.778)], fill="none"))
        s.pins = [SymPin("1", "+", "passive", 0, 3.81, 270, 3.048), SymPin("2", "-", "passive", 0, -3.81, 90, 3.048)]
    elif kind == "F":
        s.shapes.append(SymShape("rect", [(-1.016, 2.54), (1.016, -2.54)], fill="none"))
        s.shapes.append(SymShape("poly", [(0, 2.54), (0, -2.54)], fill="none"))
        s.pins = [SymPin("1", "~", "passive", 0, 3.81, 270, 1.27), SymPin("2", "~", "passive", 0, -3.81, 90, 1.27)]
    elif kind == "D":
        # Pin 1 = K (top, +3.81), Pin 2 = A (bottom, -3.81) -> matches SOD-123 / SOD-323 / SMA K=1, A=2
        s.shapes.append(SymShape("poly", [(-1.27, 1.27), (1.27, 1.27)], fill="none"))
        s.shapes.append(SymShape("poly", [(-1.27, -1.27), (1.27, -1.27), (0, 1.27), (-1.27, -1.27)], fill="none"))
        s.pins = [SymPin("1", "K", "passive", 0, 3.81, 270, 2.54), SymPin("2", "A", "passive", 0, -3.81, 90, 2.54)]
    elif kind == "DZ":
        # Zener diode: Pin 1 = K (top, +3.81), Pin 2 = A (bottom, -3.81) w/ Zener wing bar
        s.shapes.append(SymShape("poly", [(-1.524, 1.524), (-1.27, 1.27), (1.27, 1.27), (1.524, 1.016)], fill="none"))
        s.shapes.append(SymShape("poly", [(-1.27, -1.27), (1.27, -1.27), (0, 1.27), (-1.27, -1.27)], fill="none"))
        s.pins = [SymPin("1", "K", "passive", 0, 3.81, 270, 2.54), SymPin("2", "A", "passive", 0, -3.81, 90, 2.54)]
    elif kind == "LED":
        s.shapes.append(SymShape("poly", [(-1.27, -1.27), (1.27, -1.27)], fill="none"))
        s.shapes.append(SymShape("poly", [(-1.27, 1.27), (1.27, 1.27), (0, -1.27), (-1.27, 1.27)], fill="none"))
        s.pins = [SymPin("2", "A", "passive", 0, 3.81, 270, 2.54), SymPin("1", "K", "passive", 0, -3.81, 90, 2.54)]
    elif kind == "L":
        s.shapes.append(SymShape("rect", [(-1.016, 2.54), (1.016, -2.54)], fill="outline"))
        s.pins = [SymPin("1", "1", "passive", 0, 3.81, 270, 1.27), SymPin("2", "2", "passive", 0, -3.81, 90, 1.27)]
    elif kind == "SW":
        s.shapes.append(SymShape("circle", center=(-1.524, 0), radius=0.508, fill="none"))
        s.shapes.append(SymShape("circle", center=(1.524, 0), radius=0.508, fill="none"))
        s.shapes.append(SymShape("poly", [(-1.524, 0.508), (1.524, 1.778)], fill="none"))
        s.pins = [SymPin("1", "1", "passive", -3.81, 0, 0, 1.778), SymPin("2", "2", "passive", 3.81, 0, 180, 1.778)]
    elif kind == "SJ2_OPEN":
        s.shapes.append(SymShape("rect", [(-2.032, 1.016), (2.032, -1.016)], fill="none"))
        s.pins = [SymPin("1", "A", "passive", -3.81, 0, 0, 1.778), SymPin("2", "B", "passive", 3.81, 0, 180, 1.778)]
    elif kind == "SJ2_BR":
        s.shapes.append(SymShape("rect", [(-2.032, 1.016), (2.032, -1.016)], fill="none"))
        s.shapes.append(SymShape("poly", [(-1.524, 0), (1.524, 0)], fill="none"))
        s.pins = [SymPin("1", "A", "passive", -3.81, 0, 0, 1.778), SymPin("2", "B", "passive", 3.81, 0, 180, 1.778)]
    return s


def make_box_ic(
    name: str,
    ref: str,
    val: str,
    fp: str,
    ds: str,
    descr: str,
    left: List[Tuple[str, str, str]],
    right: List[Tuple[str, str, str]],
    bottom: Optional[List[Tuple[str, str, str]]] = None,
    body_half_w: float = 12.7,
    step: float = 2.54,
) -> SymDef:
    bottom = bottom or []
    rows = max(len(left), len(right), 2)
    extra_b = 3.81 if bottom else 1.27
    body_half_h = snap((rows + 1) * step / 2.0 + extra_b / 2.0)
    pin_len = 2.54
    s = SymDef(name=name, ref_prefix=ref, default_val=val, footprint=fp, datasheet=ds, descr=descr)
    s.shapes.append(SymShape("rect", [(-body_half_w, body_half_h), (body_half_w, -body_half_h)], fill="background"))

    start_y_l = snap((len(left) - 1) * step / 2.0)
    for i, (num, pname, etype) in enumerate(left):
        py = snap(start_y_l - i * step)
        s.pins.append(SymPin(num, pname, etype, snap(-body_half_w - pin_len), py, 0, pin_len))

    start_y_r = snap((len(right) - 1) * step / 2.0)
    for i, (num, pname, etype) in enumerate(right):
        py = snap(start_y_r - i * step)
        s.pins.append(SymPin(num, pname, etype, snap(body_half_w + pin_len), py, 180, pin_len))

    if bottom:
        start_x_b = snap(-(len(bottom) - 1) * step / 2.0)
        for i, (num, pname, etype) in enumerate(bottom):
            px = snap(start_x_b + i * step)
            s.pins.append(SymPin(num, pname, etype, px, snap(-body_half_h - pin_len), 90, pin_len))
    return s


def make_power_sym(name: str, is_gnd: bool = False, is_flag: bool = False) -> SymDef:
    s = SymDef(name=name, ref_prefix="#PWR" if not is_flag else "#FLG", default_val=name, is_power=True, hide_pin_names=True, hide_pin_numbers=True)
    if is_flag:
        s.shapes.append(SymShape("poly", [(0, 0), (-1.27, 2.54), (1.27, 2.54), (0, 0)], fill="none"))
        s.pins = [SymPin("1", "pwr", "power_out", 0, 0, 90, 0)]
    elif is_gnd:
        s.shapes.append(SymShape("poly", [(0, 0), (0, -1.27), (1.27, -1.27), (0, -2.54), (-1.27, -1.27), (0, -1.27)], fill="none"))
        s.pins = [SymPin("1", name, "power_in", 0, 0, 270, 0)]
    else:
        s.shapes.append(SymShape("poly", [(0, 0), (0, 2.54)], fill="none"))
        s.shapes.append(SymShape("poly", [(-1.27, 2.54), (1.27, 2.54)], fill="none"))
        s.pins = [SymPin("1", name, "power_in", 0, 0, 90, 0)]
    return s


def make_conn(n: int) -> SymDef:
    step = 2.54
    half_h = snap((n + 1) * step / 2.0)
    s = SymDef(
        name=f"Conn_01x{n:02d}",
        ref_prefix="J",
        default_val=f"Conn_01x{n:02d}",
        footprint=f"Connector_PinHeader_2.54mm:PinHeader_1x{n:02d}_P2.54mm_Vertical",
        descr=f"Generic 1x{n} modular 2.54mm header/receptacle",
    )
    s.shapes.append(SymShape("rect", [(-2.54, half_h), (2.54, -half_h)], fill="background"))
    start_y = snap((n - 1) * step / 2.0)
    for i in range(n):
        py = snap(start_y - i * step)
        s.pins.append(SymPin(str(i + 1), f"Pin_{i+1}", "passive", -5.08, py, 0, 2.54))
    return s


def build_symbol_catalog() -> Dict[str, SymDef]:
    cat: Dict[str, SymDef] = {}
    for sym in [
        make_two_pin_passive("R", "R", "10k", "Resistor_SMD:R_0603_1608Metric", "Resistor SMD 0603", "R"),
        make_two_pin_passive("C", "C", "100nF", "Capacitor_SMD:C_0603_1608Metric", "Ceramic Capacitor SMD", "C"),
        make_two_pin_passive("C_Pol", "C", "220uF", "Capacitor_THT:CP_Radial_D6.3mm_P2.50mm", "Polarized Electrolytic Capacitor", "CP"),
        make_two_pin_passive("L", "L", "1.0uH", "Inductor_SMD:L_Sunlord_SWPA4030S", "Shielded Power Inductor 4x4mm", "L"),
        make_two_pin_passive("Fuse", "PTC", "RXEF250 2.5A PPTC", "Capacitor_THT:C_Disc_D7.5mm_W4.4mm_P5.00mm", "Resettable PPTC Fuse 2.5A/5A (THT)", "F"),
        make_two_pin_passive("D", "D", "B5819W", "Diode_SMD:D_SOD-123", "Schottky / General Diode", "D"),
        make_two_pin_passive("D_Zener", "DZ", "BZT52C2V7", "Diode_SMD:D_SOD-123", "2.7V OVP Clamp Zener (C10682)", "DZ"),
        make_two_pin_passive("LED", "D", "LED_GREEN", "LED_SMD:LED_0603_1608Metric", "Indicator LED 0603", "LED"),
        make_two_pin_passive("SW_Push", "SW", "TS-1187A", "Button_Switch_SMD:SW_SPST_TS-1187A", "Tactile Push Switch 5.1x5.1mm", "SW"),
        make_two_pin_passive("SolderJumper_2_Open", "JP", "JP_OPEN", "Jumper:SolderJumper-2_P1.3mm_Open_Pad1.0x1.5mm", "2-Pad Solder Jumper (Open)", "SJ2_OPEN"),
        make_two_pin_passive("SolderJumper_2_Bridged", "JP", "JP_BR", "Jumper:SolderJumper-2_P1.3mm_Bridged_Pad1.0x1.5mm", "2-Pad Solder Jumper (Bridged)", "SJ2_BR"),
    ]:
        cat[sym.name] = sym

    tp = SymDef("TestPoint", "TP", "TestPoint", "TestPoint:TestPoint_Pad_D1.5mm", descr="1.5mm Test Pad (PCB copper only, EXCLUDE from JLCPCB BOM)", hide_pin_names=True, hide_pin_numbers=True)
    tp.shapes.append(SymShape("circle", center=(0, 2.54), radius=0.889, fill="none"))
    tp.pins = [SymPin("1", "1", "passive", 0, 0, 90, 1.651)]
    cat["TestPoint"] = tp

    sj3_open = SymDef("SolderJumper_3_Open", "JP", "JP_3OPEN", "Jumper:SolderJumper-3_P1.3mm_Open_Pad1.0x1.5mm", descr="3-Pad Solder Jumper (Default All Open)", hide_pin_numbers=False)
    sj3_open.shapes.append(SymShape("rect", [(-2.54, 3.81), (2.54, -3.81)], fill="none"))
    sj3_open.pins = [
        SymPin("1", "A", "passive", -5.08, 2.54, 0, 2.54),
        SymPin("2", "C", "passive", 5.08, 0, 180, 2.54),
        SymPin("3", "B", "passive", -5.08, -2.54, 0, 2.54),
    ]
    cat["SolderJumper_3_Open"] = sj3_open

    sj3 = SymDef("SolderJumper_3_Bridged12", "JP", "JP_3SEL", "Jumper:SolderJumper-3_P1.3mm_Bridged12_Pad1.0x1.5mm", descr="3-Pad Solder Jumper (Default 1-2)", hide_pin_numbers=False)
    sj3.shapes.append(SymShape("rect", [(-2.54, 3.81), (2.54, -3.81)], fill="none"))
    sj3.shapes.append(SymShape("poly", [(-2.54, 2.54), (2.54, 0)], fill="none"))
    sj3.pins = [
        SymPin("1", "A", "passive", -5.08, 2.54, 0, 2.54),
        SymPin("2", "C", "passive", 5.08, 0, 180, 2.54),
        SymPin("3", "B", "passive", -5.08, -2.54, 0, 2.54),
    ]
    cat["SolderJumper_3_Bridged12"] = sj3

    for mname, val, lcsc in [("AO3400A", "AO3400A", "C20917"), ("AO3401A", "AO3401A", "C15127")]:
        m = SymDef(mname, "Q", val, "Package_TO_SOT_SMD:SOT-23", descr=f"{val} MOSFET (LCSC {lcsc})")
        m.shapes.append(SymShape("circle", center=(0, 0), radius=3.556, fill="none"))
        m.pins = [
            SymPin("1", "G", "input", -5.08, 0, 0, 2.54),
            SymPin("2", "S", "passive", 0, -5.08, 90, 2.54),
            SymPin("3", "D", "passive", 0, 5.08, 270, 2.54),
        ]
        cat[mname] = m

    for n in [2, 3, 4, 5, 6, 7, 8]:
        cat[f"Conn_01x{n:02d}"] = make_conn(n)

    # Core MCU
    cat["ESP32-S3-WROOM-1-N16R8"] = make_box_ic(
        name="ESP32-S3-WROOM-1-N16R8",
        ref="U",
        val="ESP32-S3-WROOM-1-N16R8",
        fp="RF_Module:ESP32-S3-WROOM-1",
        ds="https://www.espressif.com/sites/default/files/documentation/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf",
        descr="ESP32-S3 16MB Flash 8MB OPI PSRAM Module (LCSC C2913202)",
        left=[
            ("2", "3V3", "power_in"),
            ("3", "EN", "input"),
            ("4", "IO4", "bidirectional"),
            ("5", "IO5", "bidirectional"),
            ("6", "IO6", "bidirectional"),
            ("7", "IO7", "bidirectional"),
            ("8", "IO15", "bidirectional"),
            ("9", "IO16", "bidirectional"),
            ("10", "IO17", "bidirectional"),
            ("11", "IO18", "bidirectional"),
            ("12", "IO8", "bidirectional"),
            ("13", "IO19_USB_DN", "bidirectional"),
            ("14", "IO20_USB_DP", "bidirectional"),
            ("15", "IO3_STRAP", "bidirectional"),
            ("16", "IO46_STRAP", "bidirectional"),
            ("17", "IO9", "bidirectional"),
            ("18", "IO10_FSPICS0", "bidirectional"),
            ("19", "IO11_FSPID", "bidirectional"),
            ("20", "IO12_FSPICLK", "bidirectional"),
            ("21", "IO13_FSPIQ", "bidirectional"),
            ("22", "IO14", "bidirectional"),
        ],
        right=[
            ("39", "IO1_ADC1", "bidirectional"),
            ("38", "IO2", "bidirectional"),
            ("37", "IO43_TXD0", "bidirectional"),
            ("36", "IO44_RXD0", "bidirectional"),
            ("35", "IO42_MTMS", "bidirectional"),
            ("34", "IO41_MTDI", "bidirectional"),
            ("33", "IO40_MTDO", "bidirectional"),
            ("32", "IO39_MTCK", "bidirectional"),
            ("31", "IO38", "bidirectional"),
            ("30", "IO37_PSRAM", "no_connect"),
            ("29", "IO36_PSRAM", "no_connect"),
            ("28", "IO35_PSRAM", "no_connect"),
            ("27", "IO0_BOOT", "bidirectional"),
            ("26", "IO45_STRAP", "bidirectional"),
            ("25", "IO48", "bidirectional"),
            ("24", "IO47", "bidirectional"),
            ("23", "IO21", "bidirectional"),
        ],
        bottom=[
            ("1", "GND", "power_in"),
            ("40", "GND", "power_in"),
            ("41", "EPAD", "power_in"),
        ],
        body_half_w=20.32,
        step=2.54,
    )

    # USB-C + ESD + Level Shifter + TPS2116
    cat["TYPE-C-31-M-12"] = make_box_ic(
        name="TYPE-C-31-M-12",
        ref="J",
        val="TYPE-C-31-M-12",
        fp="Connector_USB:USB_C_Receptacle_HRO_TYPE-C-31-M-12",
        ds="https://www.lcsc.com/datasheet/lcsc_datasheet_1810221810_Korean-Hroparts-Elec-TYPE-C-31-M-12_C165948.pdf",
        descr="16-Pin USB-C Receptacle (LCSC C165948)",
        left=[],
        right=[
            ("A4", "VBUS", "power_out"),
            ("B4", "VBUS", "power_out"),
            ("A9", "VBUS", "power_out"),
            ("B9", "VBUS", "power_out"),
            ("A5", "CC1", "bidirectional"),
            ("B5", "CC2", "bidirectional"),
            ("A6", "DP1", "bidirectional"),
            ("B6", "DP2", "bidirectional"),
            ("A7", "DN1", "bidirectional"),
            ("B7", "DN2", "bidirectional"),
            ("A8", "SBU1", "no_connect"),
            ("B8", "SBU2", "no_connect"),
        ],
        bottom=[
            ("A1", "GND", "power_in"),
            ("B1", "GND", "power_in"),
            ("A12", "GND", "power_in"),
            ("B12", "GND", "power_in"),
            ("S1", "SHIELD", "passive"),
        ],
        body_half_w=12.7,
    )

    cat["USBLC6-2SC6"] = make_box_ic(
        name="USBLC6-2SC6",
        ref="D",
        val="USBLC6-2SC6",
        fp="Package_TO_SOT_SMD:SOT-23-6",
        ds="https://www.st.com/resource/en/datasheet/usblc6-2.pdf",
        descr="Low-Capacitance USB ESD Array (LCSC C2827654)",
        left=[
            ("1", "IO1_DP", "bidirectional"),
            ("3", "IO2_DN", "bidirectional"),
            ("2", "GND", "power_in"),
        ],
        right=[
            ("6", "IO1_DP", "bidirectional"),
            ("4", "IO2_DN", "bidirectional"),
            ("5", "VBUS", "power_in"),
        ],
        body_half_w=10.16,
    )

    cat["TPS2116DRLR"] = make_box_ic(
        name="TPS2116DRLR",
        ref="U",
        val="TPS2116DRLR",
        fp="Package_TO_SOT_SMD:Package_SOT-583_TPS2116",
        ds="https://www.ti.com/lit/ds/symlink/tps2116.pdf",
        descr="2.5A 1.6-5.5V Priority Power Mux w/ PR1 (LCSC C3235557)",
        left=[
            ("3", "VIN1", "power_in"),
            ("6", "VIN2", "power_in"),
            ("5", "MODE", "input"),
            ("4", "PR1", "input"),
        ],
        right=[
            ("2", "VOUT", "power_out"),
            ("7", "VOUT", "power_out"),
            ("8", "~{ST}", "open_collector"),
        ],
        bottom=[("1", "GND", "power_in")],
        body_half_w=11.43,
    )

    cat["SN74AHCT1G125DBVR"] = make_box_ic(
        name="SN74AHCT1G125DBVR",
        ref="U",
        val="SN74AHCT1G125DBVR",
        fp="Package_TO_SOT_SMD:SOT-23-5",
        ds="https://www.ti.com/lit/ds/symlink/sn74ahct1g125.pdf",
        descr="3.3V-to-5V TTL-Input Buffer Level Shifter (LCSC C7484)",
        left=[
            ("5", "VCC", "power_in"),
            ("1", "~{OE}", "input"),
            ("2", "A", "input"),
        ],
        right=[("4", "Y", "output")],
        bottom=[("3", "GND", "power_in")],
        body_half_w=10.16,
    )

    # Provisional Ready-Made Module Placeholders [PROVISIONAL MODULE - NOT FINAL FOOTPRINT]
    cat["MOD_IP5306_PROV"] = make_box_ic(
        name="MOD_IP5306_PROV",
        ref="MOD",
        val="IP5306_MH-CD42 [PROVISIONAL]",
        fp="DeskFlow_Provisional:Provisional_Module_IP5306_MH_CD42_2.54mm_NOT_FINAL",
        ds="~",
        descr="[PROVISIONAL - NOT FINAL] Ready-made IP5306/MH-CD42 5V 2.1A PMIC module (owner soldered)",
        left=[
            ("1", "VIN", "power_in"),
            ("2", "BAT", "bidirectional"),
            ("3", "KEY", "input"),
        ],
        right=[
            ("4", "VOUT_5V", "power_out"),
        ],
        bottom=[("5", "GND", "power_in")],
        body_half_w=13.97,
    )

    cat["MOD_BUCK_3V3_PROV"] = make_box_ic(
        name="MOD_BUCK_3V3_PROV",
        ref="MOD",
        val="BUCK_3V3_MOD [PROVISIONAL]",
        fp="DeskFlow_Provisional:Provisional_Module_Buck3V3_1x04_2.54mm_NOT_FINAL",
        ds="~",
        descr="[PROVISIONAL - NOT FINAL] Ready-made 5V->3.3V synchronous buck converter module (owner soldered)",
        left=[
            ("1", "VIN", "power_in"),
            ("2", "GND_IN", "power_in"),
        ],
        right=[
            ("3", "VOUT_3V3", "power_out"),
            ("4", "GND_OUT", "power_in"),
        ],
        body_half_w=13.97,
    )

    cat["MOD_MAX98357A_PROV"] = make_box_ic(
        name="MOD_MAX98357A_PROV",
        ref="MOD",
        val="MAX98357A_MOD [PROVISIONAL]",
        fp="DeskFlow_Provisional:Provisional_Module_MAX98357A_1x07_2.54mm_NOT_FINAL",
        ds="~",
        descr="[PROVISIONAL - NOT FINAL] Ready-made MAX98357A I2S 3W amp breakout (owner soldered; speaker directly on module terminal)",
        left=[
            ("1", "VIN", "power_in"),
            ("2", "GND", "power_in"),
            ("3", "SD_MODE", "input"),
            ("4", "GAIN", "input"),
            ("5", "DIN", "input"),
            ("6", "BCLK", "input"),
            ("7", "LRC", "input"),
        ],
        right=[],
        body_half_w=13.97,
    )

    cat["MOD_MICROSD_PROV"] = make_box_ic(
        name="MOD_MICROSD_PROV",
        ref="MOD",
        val="MICROSD_SPI_MOD [PROVISIONAL]",
        fp="DeskFlow_Provisional:Provisional_Module_MicroSD_1x06_2.54mm_NOT_FINAL",
        ds="~",
        descr="[PROVISIONAL - NOT FINAL] Ready-made 6-pin SPI MicroSD module (check VCC level-shifter vs bare 3.3V!)",
        left=[
            ("1", "CS", "input"),
            ("2", "SCK", "input"),
            ("3", "MOSI", "input"),
            ("4", "MISO", "output"),
            ("5", "VCC", "power_in"),
            ("6", "GND", "power_in"),
        ],
        right=[],
        body_half_w=13.97,
    )

    cat["MOD_TTP223_PROV"] = make_box_ic(
        name="MOD_TTP223_PROV",
        ref="MOD",
        val="TTP223_MOD [PROVISIONAL]",
        fp="DeskFlow_Provisional:Provisional_Module_TTP223_1x03_2.54mm_NOT_FINAL",
        ds="~",
        descr="[PROVISIONAL - NOT FINAL] Ready-made TTP223 touch module (A=0, B=0 active-HIGH momentary)",
        left=[
            ("1", "VCC", "power_in"),
            ("2", "I/O", "output"),
            ("3", "GND", "power_in"),
        ],
        right=[],
        body_half_w=11.43,
    )

    cat["TPS61023DRLR"] = make_box_ic(
        name="TPS61023DRLR",
        ref="U",
        val="TPS61023DRLR",
        fp="Package_TO_SOT_SMD:SOT-563",
        ds="https://www.ti.com/lit/ds/symlink/tps61023.pdf",
        descr="3.7A Switch 0.5-5.5V Synchronous Boost Converter (LCSC C919459)",
        left=[
            ("3", "VIN", "power_in"),
            ("2", "EN", "input"),
            ("5", "SW", "passive"),
        ],
        right=[
            ("6", "VOUT", "power_out"),
            ("1", "FB", "input"),
        ],
        bottom=[("4", "GND", "power_in")],
        body_half_w=10.16,
    )

    cat["XC6206P332MR"] = make_box_ic(
        name="XC6206P332MR",
        ref="U",
        val="XC6206P332MR",
        fp="Package_TO_SOT_SMD:SOT-23",
        ds="https://www.torexsemi.com/file/xc6206/XC6206.pdf",
        descr="3.3V 200mA Low-Iq LDO Regulator (LCSC C5446 Basic)",
        left=[("3", "VIN", "power_in")],
        right=[("2", "VOUT", "power_out")],
        bottom=[("1", "VSS", "power_in")],
        body_half_w=10.16,
    )

    # Explicit Rev 2.1 Power Symbols (ZERO ambiguous +3V3 or +5V!)
    for pwr in [
        "+5V_USB",
        "VBAT_CONN",
        "VBAT_IP5306",
        "+5V_IP5306",
        "V_SCAP",
        "+3V3_SCAP",
        "+3V3_BUCK",
        "+3V3_MCU",
        "+3V3_PERIPH",
    ]:
        cat[pwr] = make_power_sym(pwr, is_gnd=False)
    cat["GND"] = make_power_sym("GND", is_gnd=True)
    cat["PWR_FLAG"] = make_power_sym("PWR_FLAG", is_flag=True)
    return cat


@dataclass
class SymInst:
    sym_name: str
    ref: str
    val: str
    x: float
    y: float
    angle: int = 0
    footprint: str = ""
    mpn: str = ""
    lcsc: str = ""
    assembly: str = "SMT-Basic"  # SMT-Basic | SMT-Extended | MANUAL-MODULE | MANUAL-OWNED | MANUAL-THT | EXCLUDE-BOM | VIRTUAL
    notes: str = ""
    uuid_str: str = ""


@dataclass
class Wire:
    x1: float
    y1: float
    x2: float
    y2: float


@dataclass
class Label:
    kind: str  # label, hierarchical_label
    text: str
    x: float
    y: float
    angle: int = 0
    shape: str = "bidirectional"


@dataclass
class TextNote:
    text: str
    x: float
    y: float
    size: float = 1.6


@dataclass
class SheetPin:
    name: str
    shape: str
    x: float
    y: float
    angle: int


@dataclass
class SheetBox:
    name: str
    filename: str
    x: float
    y: float
    w: float
    h: float
    pins: List[SheetPin] = field(default_factory=list)


class Sheet:
    def __init__(self, filename: str, title: str, page_size: str = "A3"):
        self.filename = filename
        self.title = title
        self.page_size = page_size
        self.instances: List[SymInst] = []
        self.wires: List[Wire] = []
        self.junctions: List[Tuple[float, float]] = []
        self.no_connects: List[Tuple[float, float]] = []
        self.labels: List[Label] = []
        self.notes: List[TextNote] = []
        self.sheets: List[SheetBox] = []
        self._pwr_idx = 0

    def add_sym(
        self, sym: str, ref: str, val: str, x: float, y: float, angle: int = 0,
        mpn: str = "", lcsc: str = "", assembly: str = "SMT-Basic", footprint: str = "", notes: str = ""
    ) -> SymInst:
        x, y = snap(x), snap(y)
        inst = SymInst(sym, ref, val, x, y, angle, footprint=footprint, mpn=mpn, lcsc=lcsc, assembly=assembly, notes=notes,
                       uuid_str=gid(f"{self.filename}:{ref}:{x}:{y}:{len(self.instances)}"))
        self.instances.append(inst)
        return inst

    def add_pwr(self, net: str, x: float, y: float, angle: int = 0) -> SymInst:
        self._pwr_idx += 1
        prefix = "#FLG" if net == "PWR_FLAG" else "#PWR"
        return self.add_sym(net, f"{prefix}{self.filename[:2]}{self._pwr_idx:03d}", net, x, y, angle=angle, assembly="VIRTUAL")

    def add_pwr_with_flag(self, net: str, x: float, y: float, dx: float = 5.08) -> None:
        """Place power symbol at (x, y) and tie PWR_FLAG at (x+dx, y) on a stub with no pin overlap."""
        x, y = snap(x), snap(y)
        fx = snap(x + dx)
        self.add_pwr(net, x, y)
        self.wire(x, y, fx, y)
        self.add_pwr("PWR_FLAG", fx, y)

    def wire(self, x1: float, y1: float, x2: float, y2: float) -> None:
        x1, y1, x2, y2 = snap(x1), snap(y1), snap(x2), snap(y2)
        if (x1, y1) != (x2, y2):
            self.wires.append(Wire(x1, y1, x2, y2))

    def wire_pts(self, *pts: Tuple[float, float]) -> None:
        for a, b in zip(pts, pts[1:]):
            self.wire(a[0], a[1], b[0], b[1])

    def junc(self, x: float, y: float) -> None:
        pt = (snap(x), snap(y))
        if pt not in self.junctions:
            self.junctions.append(pt)

    def nc(self, x: float, y: float) -> None:
        self.no_connects.append((snap(x), snap(y)))

    def label(self, text: str, x: float, y: float, angle: int = 0) -> None:
        self.labels.append(Label("label", text, snap(x), snap(y), angle))

    def hlabel(self, text: str, shape: str, x: float, y: float, angle: int = 0) -> None:
        self.labels.append(Label("hierarchical_label", text, snap(x), snap(y), angle, shape))

    def note(self, text: str, x: float, y: float, size: float = 1.6) -> None:
        self.notes.append(TextNote(text, snap(x), snap(y), size))


def pin_world_pos(cat: Dict[str, SymDef], inst: SymInst, pin_num: str) -> Tuple[float, float]:
    sd = cat[inst.sym_name]
    p = next(pp for pp in sd.pins if pp.num == pin_num)
    px, py = p.x, p.y
    a = inst.angle % 360
    if a == 0:
        dx, dy = px, -py
    elif a == 90:
        dx, dy = -py, -px
    elif a == 180:
        dx, dy = -px, py
    elif a == 270:
        dx, dy = py, px
    else:
        raise ValueError(a)
    return snap(inst.x + dx), snap(inst.y + dy)


def wire_to_label(sh: Sheet, cat: Dict[str, SymDef], inst: SymInst, pin: str, text: str, kind: str = "hlabel",
                  shape: str = "bidirectional", stub: float = 12.70, side: str = "auto") -> Tuple[float, float]:
    px, py = pin_world_pos(cat, inst, pin)
    if side == "left" or (side == "auto" and px < inst.x - 1.0):
        lx, ly, ang = snap(px - stub), py, 180
    elif side == "right" or (side == "auto" and px > inst.x + 1.0):
        lx, ly, ang = snap(px + stub), py, 0
    elif side == "up":
        lx, ly, ang = px, snap(py - stub), 90
    else:
        lx, ly, ang = px, snap(py + stub), 270
    sh.wire(px, py, lx, ly)
    if kind == "hlabel":
        sh.hlabel(text, shape, lx, ly, ang)
    else:
        sh.label(text, lx, ly, ang)
    return lx, ly


def tie_pwr_pin(sh: Sheet, cat: Dict[str, SymDef], inst: SymInst, pin: str, net: str, dx: float = 0.0, dy: float = 0.0, angle: Optional[int] = None) -> None:
    px, py = pin_world_pos(cat, inst, pin)
    tx, ty = snap(px + dx), snap(py + dy)
    if (tx, ty) != (px, py):
        if dx != 0 and dy != 0:
            sh.wire_pts((px, py), (tx, py), (tx, ty))
        else:
            sh.wire(px, py, tx, ty)
    if angle is None:
        angle = 180 if (net == "GND" and dy < -0.5) else 0
    sh.add_pwr(net, tx, ty, angle=angle)


def tie_nc_pin(sh: Sheet, cat: Dict[str, SymDef], inst: SymInst, pin: str) -> None:
    px, py = pin_world_pos(cat, inst, pin)
    sh.nc(px, py)


# --- Construct Rev 2.1 Sub-Sheets + Root Sheet ---

def build_sheets(cat: Dict[str, SymDef]) -> List[Sheet]:
    sheets: List[Sheet] = []

    # =========================================================================
    # SHEET 01: 01_MCU.kicad_sch — ESP32-S3-WROOM-1-N16R8 Core + Reset/Boot + Power Decoupling
    # =========================================================================
    s1 = Sheet("01_MCU.kicad_sch", "01 - ESP32-S3-WROOM-1-N16R8 Core, Decoupling & Reset/Boot", "A3")
    u1 = s1.add_sym("ESP32-S3-WROOM-1-N16R8", "U1", "ESP32-S3-WROOM-1-N16R8", 203.2, 139.7,
                    mpn="ESP32-S3-WROOM-1-N16R8", lcsc="C2913202", assembly="SMT-Extended",
                    notes="Octal PSRAM + 16MB QSPI Flash")

    # +3V3_MCU bus at Pin 2 (2x 10uF 0805 Basic + 100nF 0603 Basic avoids $3 Extended cap fee!)
    p2x, p2y = pin_world_pos(cat, u1, "2")
    bus3_y = snap(p2y - 25.40)
    s1.wire_pts((p2x, p2y), (p2x - 10.16, p2y), (p2x - 10.16, bus3_y))
    s1.wire(p2x - 10.16, bus3_y, p2x - 17.78, bus3_y)
    s1.junc(p2x - 17.78, bus3_y)
    s1.wire(p2x - 17.78, bus3_y, p2x - 30.48, bus3_y)
    s1.junc(p2x - 30.48, bus3_y)
    s1.wire(p2x - 30.48, bus3_y, p2x - 43.18, bus3_y)
    s1.junc(p2x - 43.18, bus3_y)
    s1.wire(p2x - 43.18, bus3_y, p2x - 55.88, bus3_y)
    s1.add_pwr("+3V3_MCU", p2x - 55.88, bus3_y)

    for ref, val, fp, offx, lcsc in [
        ("C1", "10uF 16V", "Capacitor_SMD:C_0805_2012Metric", 17.78, "C15850"),
        ("C2", "10uF 16V", "Capacitor_SMD:C_0805_2012Metric", 30.48, "C15850"),
        ("C3", "100nF 16V", "Capacitor_SMD:C_0603_1608Metric", 43.18, "C14663"),
    ]:
        cx = snap(p2x - offx)
        cy = snap(bus3_y + 10.16)
        c = s1.add_sym("C", ref, val, cx, cy, footprint=fp, mpn=val, lcsc=lcsc, assembly="SMT-Basic")
        c1x, c1y = pin_world_pos(cat, c, "1")
        c2x, c2y = pin_world_pos(cat, c, "2")
        s1.wire(c1x, bus3_y, c1x, c1y)
        s1.wire(c2x, c2y, c2x, c2y + 5.08)
        s1.add_pwr("GND", c2x, c2y + 5.08)

    # GND pins bottom of U1 (1, 40, 41) cleanly segmented with explicit junction at 40
    gx1, gy1 = pin_world_pos(cat, u1, "1")
    gx40, gy40 = pin_world_pos(cat, u1, "40")
    gx41, gy41 = pin_world_pos(cat, u1, "41")
    gnd_bus_y = snap(gy1 + 7.62)
    s1.wire(gx1, gy1, gx1, gnd_bus_y)
    s1.wire(gx40, gy40, gx40, gnd_bus_y)
    s1.wire(gx41, gy41, gx41, gnd_bus_y)
    s1.wire(gx1, gnd_bus_y, gx40, gnd_bus_y)
    s1.wire(gx40, gnd_bus_y, gx41, gnd_bus_y)
    s1.junc(gx40, gnd_bus_y)
    s1.wire(gx40, gnd_bus_y, gx40, gnd_bus_y + 5.08)
    s1.add_pwr("GND", gx40, gnd_bus_y + 5.08)

    # EN Circuit (Pin 3): R1 10k PU to +3V3_MCU, C4 1uF to GND, SW1 RESET
    p3x, p3y = pin_world_pos(cat, u1, "3")
    en_bus_x = snap(p3x - 63.50)
    c4_x = snap(en_bus_x - 12.70)
    sw1_x = snap(en_bus_x - 27.94)
    r1 = s1.add_sym("R", "R1", "10k 1%", en_bus_x, p3y - 10.16, mpn="0603WAF1002T5E", lcsc="C25804", assembly="SMT-Basic")
    c4 = s1.add_sym("C", "C4", "1uF 16V", c4_x, p3y + 10.16, mpn="CL10B105KO8NNNC", lcsc="C15849", assembly="SMT-Basic")
    sw1 = s1.add_sym("SW_Push", "SW1", "TS-1187A RESET", sw1_x, p3y, mpn="TS-1187A-B-A-B", lcsc="C318884", assembly="SMT-Basic")
    c4_1x, c4_1y = pin_world_pos(cat, c4, "1")
    sw1_2x, sw1_2y = pin_world_pos(cat, sw1, "2")
    s1.wire(p3x, p3y, en_bus_x, p3y)
    s1.junc(en_bus_x, p3y)
    s1.wire(pin_world_pos(cat, r1, "2")[0], pin_world_pos(cat, r1, "2")[1], en_bus_x, p3y)
    s1.wire(pin_world_pos(cat, r1, "1")[0], pin_world_pos(cat, r1, "1")[1], en_bus_x, p3y - 17.78)
    s1.add_pwr("+3V3_MCU", en_bus_x, p3y - 17.78)
    s1.wire(en_bus_x, p3y, c4_1x, p3y)
    s1.junc(c4_1x, p3y)
    s1.wire(c4_1x, p3y, c4_1x, c4_1y)
    s1.wire(c4_1x, p3y, sw1_2x, sw1_2y)
    s1.wire(pin_world_pos(cat, c4, "2")[0], pin_world_pos(cat, c4, "2")[1], c4_1x, pin_world_pos(cat, c4, "2")[1] + 5.08)
    s1.add_pwr("GND", c4_1x, pin_world_pos(cat, c4, "2")[1] + 5.08)
    sw1_1x, sw1_1y = pin_world_pos(cat, sw1, "1")
    s1.wire_pts((sw1_1x, sw1_1y), (sw1_1x - 5.08, sw1_1y), (sw1_1x - 5.08, sw1_1y + 10.16))
    s1.add_pwr("GND", sw1_1x - 5.08, sw1_1y + 10.16)

    # BOOT Button (Pin 27 GPIO0)
    p27x, p27y = pin_world_pos(cat, u1, "27")
    boot_x = snap(p27x + 53.34)
    c5_x = snap(boot_x + 12.70)
    sw2_x = snap(boot_x + 27.94)
    r2 = s1.add_sym("R", "R2", "10k 1%", boot_x, p27y - 10.16, mpn="0603WAF1002T5E", lcsc="C25804", assembly="SMT-Basic")
    c5 = s1.add_sym("C", "C5", "100nF 16V", c5_x, p27y + 10.16, mpn="CL10B104KO8NNNC", lcsc="C14663", assembly="SMT-Basic")
    sw2 = s1.add_sym("SW_Push", "SW2", "TS-1187A BOOT", sw2_x, p27y, mpn="TS-1187A-B-A-B", lcsc="C318884", assembly="SMT-Basic")
    c5_1x, c5_1y = pin_world_pos(cat, c5, "1")
    sw2_1x, sw2_1y = pin_world_pos(cat, sw2, "1")
    s1.wire(p27x, p27y, boot_x, p27y)
    s1.junc(boot_x, p27y)
    s1.wire(pin_world_pos(cat, r2, "2")[0], pin_world_pos(cat, r2, "2")[1], boot_x, p27y)
    s1.wire(pin_world_pos(cat, r2, "1")[0], pin_world_pos(cat, r2, "1")[1], boot_x, p27y - 17.78)
    s1.add_pwr("+3V3_MCU", boot_x, p27y - 17.78)
    s1.wire(boot_x, p27y, c5_1x, p27y)
    s1.junc(c5_1x, p27y)
    s1.wire(c5_1x, p27y, c5_1x, c5_1y)
    s1.wire(c5_1x, p27y, sw2_1x, sw2_1y)
    s1.wire(pin_world_pos(cat, c5, "2")[0], pin_world_pos(cat, c5, "2")[1], c5_1x, pin_world_pos(cat, c5, "2")[1] + 5.08)
    s1.add_pwr("GND", c5_1x, pin_world_pos(cat, c5, "2")[1] + 5.08)
    sw2_2x, sw2_2y = pin_world_pos(cat, sw2, "2")
    s1.wire_pts((sw2_2x, sw2_2y), (sw2_2x + 5.08, sw2_2y), (sw2_2x + 5.08, sw2_2y + 10.16))
    s1.add_pwr("GND", sw2_2x + 5.08, sw2_2y + 10.16)

    # Hierarchical Labels aligned 1:1 with deskflow_s3/s3_hardware_config.h + Rev 2.1 PWR_FAIL_N
    mcu_left_labels = {
        "4": ("TOUCH_PLAY", "input"),
        "5": ("TOUCH_NEXT", "input"),
        "6": ("TOUCH_PREV", "input"),
        "7": ("LED_DATA_3V3", "output"),
        "8": ("TFT_RST", "output"),
        "9": ("SD_CS", "output"),
        "10": ("BUZZER_PWM", "output"),
        "11": ("I2S_AMP_EN", "output"),
        "12": ("I2C_SDA", "bidirectional"),
        "13": ("USB_DM_MCU", "bidirectional"),
        "14": ("USB_DP_MCU", "bidirectional"),
        "17": ("I2C_SCL", "output"),
        "18": ("TFT_CS", "output"),
        "19": ("SPI_MOSI", "output"),
        "20": ("SPI_SCK", "output"),
        "21": ("SPI_MISO", "input"),
        "22": ("TFT_DC", "output"),
    }
    mcu_right_labels = {
        "39": ("VBAT_ADC", "input"),
        "38": ("TFT_BLK", "output"),
        "37": ("UART0_TX", "output"),
        "36": ("UART0_RX", "input"),
        "35": ("TOUCH_INT", "input"),
        "34": ("I2S_DOUT", "output"),
        "33": ("I2S_LRCLK", "output"),
        "31": ("PWR_FAIL_N", "input"),
        "23": ("I2S_BCLK", "output"),
    }
    for pnum, (lname, lshape) in mcu_left_labels.items():
        wire_to_label(s1, cat, u1, pnum, lname, "hlabel", lshape, stub=12.70, side="left")
    for pnum, (lname, lshape) in mcu_right_labels.items():
        wire_to_label(s1, cat, u1, pnum, lname, "hlabel", lshape, stub=12.70, side="right")

    # Unused / Restricted N16R8 Pins explicitly NC:
    # 15(IO3 strap), 16(IO46 strap), 24(IO47 VDD_SPI), 25(IO48 VDD_SPI), 26(IO45 strap),
    # 28(IO35 PSRAM), 29(IO36 PSRAM), 30(IO37 PSRAM), 32(IO39 MTCK glitch)
    for ncp in ["15", "16", "24", "25", "26", "28", "29", "30", "32"]:
        tie_nc_pin(s1, cat, u1, ncp)

    s1.note(
        "REV 2.1 ESP32-S3-WROOM-1-N16R8 NOTES:\n"
        "1. Pads 28-30 (IO35/36/37): INTERNAL OCTAL PSRAM - STRICT NO-CONNECT!\n"
        "2. Pads 15,16,26 (IO3/46/45): Strapping pins unloaded for clean 3.3V VDD_SPI + USB JTAG boot.\n"
        "3. Pads 24,25,32 (IO47/48/39): Reserved unused (no_connect).\n"
        "4. Pad 31 (IO38): Connected to PWR_FAIL_N (TPS2116 ~ST w/ 10k PU to +3V3_MCU).\n"
        "5. USB CDC Boot: Pull IO0 (SW2 BOOT) LOW + tap SW1 RESET for manual UF2/ROM download.",
        22.86, 254.0, size=1.75,
    )
    sheets.append(s1)

    # =========================================================================
    # SHEET 02: 02_USB_C.kicad_sch — USB-C Receptacle, CC Resistors, ESD & Series 22R
    # =========================================================================
    s2 = Sheet("02_USB_C.kicad_sch", "02 - USB-C Receptacle, ESD Protection & 22R Data Termination", "A3")
    j_usb = s2.add_sym("TYPE-C-31-M-12", "J_USB", "TYPE-C-31-M-12", 50.80, 106.68,
                       mpn="TYPE-C-31-M-12", lcsc="C165948", assembly="SMT-Extended",
                       notes="Verify 4 oval shell + 2 NPTH pegs in PCB!")

    # GND bus on J_USB (A1, B1, A12, B12, S1) - cleanly segmented with junctions at B1, A12, B12
    g_pins = [pin_world_pos(cat, j_usb, gp) for gp in ["A1", "B1", "A12", "B12", "S1"]]
    gy_bus = snap(g_pins[0][1] + 5.08)
    for px, py in g_pins:
        s2.wire(px, py, px, gy_bus)
    for a, b in zip(g_pins, g_pins[1:]):
        s2.wire(a[0], gy_bus, b[0], gy_bus)
    for mx, _ in g_pins[1:-1]:
        s2.junc(mx, gy_bus)
    gx_tap, _ = g_pins[2]  # A12
    s2.wire(gx_tap, gy_bus, gx_tap, gy_bus + 5.08)
    s2.add_pwr_with_flag("GND", gx_tap, gy_bus + 5.08, dx=7.62)

    # VBUS bus (A4, B4, A9, B9) -> +5V_USB
    v_pins = [pin_world_pos(cat, j_usb, vp) for vp in ["A4", "B4", "A9", "B9"]]
    vx = snap(v_pins[0][0] + 10.16)
    for px, py in v_pins:
        s2.wire(px, py, vx, py)
    for a, b in zip(v_pins, v_pins[1:]):
        s2.wire(vx, a[1], vx, b[1])
    for _, my in v_pins[1:-1]:
        s2.junc(vx, my)
    vbus_y = v_pins[0][1]
    s2.junc(vx, vbus_y)

    # Shunt caps + TVS cleanly spaced along +5V_USB
    c6 = s2.add_sym("C", "C6", "10uF 16V", vx + 15.24, vbus_y + 10.16, footprint="Capacitor_SMD:C_0805_2012Metric", mpn="CL21A106KOQNNNE", lcsc="C15850", assembly="SMT-Basic")
    c7 = s2.add_sym("C", "C7", "100nF 16V", vx + 30.48, vbus_y + 10.16, mpn="CL10B104KO8NNNC", lcsc="C14663", assembly="SMT-Basic")
    d_tvs = s2.add_sym("D", "D_TVS", "SMAJ6.0A/TR13", vx + 45.72, vbus_y + 10.16, footprint="Diode_SMD:D_SMA", mpn="SMAJ6.0A/TR13", lcsc="C118308", assembly="SMT-Extended")
    bus_nodes_x = [vx, vx + 15.24, vx + 30.48, vx + 45.72, vx + 60.96]
    for xa, xb in zip(bus_nodes_x, bus_nodes_x[1:]):
        s2.wire(xa, vbus_y, xb, vbus_y)
    for comp in [c6, c7, d_tvs]:
        p1x, p1y = pin_world_pos(cat, comp, "1")
        p2x, p2y = pin_world_pos(cat, comp, "2")
        s2.junc(p1x, vbus_y)
        s2.wire(p1x, vbus_y, p1x, p1y)
        s2.wire(p2x, p2y, p2x, p2y + 5.08)
        s2.add_pwr("GND", p2x, p2y + 5.08)
    s2.add_pwr_with_flag("+5V_USB", vx + 60.96, vbus_y, dx=10.16)

    # CC1 (A5) & CC2 (B5): 5.1k Rd to GND cleanly fanned down below USB data lines
    # Put D_ESD well right at x=215.90 so CC resistors (x=104..122) never intersect data wires!
    for cc_pin, rref, offx, offy in [("A5", "R3", 30.48, 33.02), ("B5", "R4", 45.72, 33.02)]:
        px, py = pin_world_pos(cat, j_usb, cc_pin)
        cx = snap(px + offx)
        ry = snap(py + offy)
        r = s2.add_sym("R", rref, "5.1k 1%", cx, ry, mpn="0603WAF5101T5E", lcsc="C23186", assembly="SMT-Basic")
        r1x, r1y = pin_world_pos(cat, r, "1")
        r2x, r2y = pin_world_pos(cat, r, "2")
        s2.wire_pts((px, py), (cx, py), (cx, r1y))
        s2.wire(r2x, r2y, r2x, r2y + 5.08)
        s2.add_pwr("GND", r2x, r2y + 5.08)

    # USB DP1+DP2 (A6/B6) -> D_ESD, DN1+DN2 (A7/B7) -> D_ESD
    dp1x, dp1y = pin_world_pos(cat, j_usb, "A6")
    dp2x, dp2y = pin_world_pos(cat, j_usb, "B6")
    dn1x, dn1y = pin_world_pos(cat, j_usb, "A7")
    dn2x, dn2y = pin_world_pos(cat, j_usb, "B7")

    u_esd = s2.add_sym("USBLC6-2SC6", "D_ESD", "USBLC6-2SC6", 203.20, 106.68,
                       mpn="USBLC6-2SC6", lcsc="C2827654", assembly="SMT-Extended")
    esd_dp_in_x, esd_dp_in_y = pin_world_pos(cat, u_esd, "1")
    esd_dn_in_x, esd_dn_in_y = pin_world_pos(cat, u_esd, "3")
    esd_dp_out_x, esd_dp_out_y = pin_world_pos(cat, u_esd, "6")
    esd_dn_out_x, esd_dn_out_y = pin_world_pos(cat, u_esd, "4")

    dp_join_x = snap(dp1x + 63.50)
    s2.wire_pts((dp1x, dp1y), (dp_join_x, dp1y), (dp_join_x, dp2y))
    s2.wire(dp2x, dp2y, dp_join_x, dp2y)
    s2.junc(dp_join_x, dp2y)
    s2.wire_pts((dp_join_x, dp2y), (esd_dp_in_x - 10.16, dp2y), (esd_dp_in_x - 10.16, esd_dp_in_y), (esd_dp_in_x, esd_dp_in_y))

    dn_join_x = snap(dn1x + 68.58)
    s2.wire_pts((dn1x, dn1y), (dn_join_x, dn1y), (dn_join_x, dn2y))
    s2.wire(dn2x, dn2y, dn_join_x, dn2y)
    s2.junc(dn_join_x, dn2y)
    s2.wire_pts((dn_join_x, dn2y), (esd_dn_in_x - 5.08, dn2y), (esd_dn_in_x - 5.08, esd_dn_in_y), (esd_dn_in_x, esd_dn_in_y))

    tie_pwr_pin(s2, cat, u_esd, "2", "GND", dx=-12.70, dy=15.24)
    tie_pwr_pin(s2, cat, u_esd, "5", "+5V_USB", dx=10.16, dy=10.16)

    # SBU1/SBU2 NC
    tie_nc_pin(s2, cat, j_usb, "A8")
    tie_nc_pin(s2, cat, j_usb, "B8")

    # Series 22R resistors on D+/D- -> hierarchical labels USB_DP_MCU / USB_DM_MCU
    r_dp = s2.add_sym("R", "R5", "22R 1%", esd_dp_out_x + 17.78, esd_dp_out_y - 7.62, angle=90, mpn="0603WAF220JT5E", lcsc="C23345", assembly="SMT-Basic")
    r_dn = s2.add_sym("R", "R6", "22R 1%", esd_dn_out_x + 17.78, esd_dn_out_y, angle=90, mpn="0603WAF220JT5E", lcsc="C23345", assembly="SMT-Basic")
    s2.wire_pts((esd_dp_out_x, esd_dp_out_y), (esd_dp_out_x + 7.62, esd_dp_out_y), (esd_dp_out_x + 7.62, pin_world_pos(cat, r_dp, "1")[1]), pin_world_pos(cat, r_dp, "1"))
    s2.wire(esd_dn_out_x, esd_dn_out_y, pin_world_pos(cat, r_dn, "1")[0], pin_world_pos(cat, r_dn, "1")[1])
    wire_to_label(s2, cat, r_dp, "2", "USB_DP_MCU", "hlabel", "bidirectional", stub=12.70, side="right")
    wire_to_label(s2, cat, r_dn, "2", "USB_DM_MCU", "hlabel", "bidirectional", stub=12.70, side="right")

    # Clean non-BOM PCB test pads on a stub
    tp_usb = s2.add_sym("TestPoint", "TP_VBUS", "+5V_USB", vx + 60.96, vbus_y + 10.16, assembly="EXCLUDE-BOM", notes="Copper pad only")
    s2.junc(vx + 60.96, vbus_y)
    s2.wire(vx + 60.96, vbus_y, pin_world_pos(cat, tp_usb, "1")[0], pin_world_pos(cat, tp_usb, "1")[1])

    s2.note(
        "REV 2.1 USB-C INPUT NOTES:\n"
        "1. 16-Pin TYPE-C-31-M-12 (C165948) serves BOTH native USB-C programming (GPIO19/20) & 5V power.\n"
        "2. Separate CC1/CC2 5.1k Rd resistors (R3/R4) request standard 5V @ up to 3A USB-C sink power.\n"
        "3. TP_VBUS excluded from JLCPCB BOM (EXCLUDE-BOM copper pad only).",
        25.4, 236.22, size=1.75,
    )
    sheets.append(s2)

    # =========================================================================
    # SHEET 03: 03_BATT_IP5306_PMIC.kicad_sch — Reverse Battery Guard, Fuse, IP5306 Module & VBAT ADC
    # =========================================================================
    s3 = Sheet("03_BATT_IP5306_PMIC.kicad_sch", "03 - Battery Reverse Guard, IP5306 Module [PROVISIONAL] & ADC Sense", "A3")

    j_batt = s3.add_sym("Conn_01x02", "J_BATT", "JST-PH 1S PROTECTED", 43.18, 91.44,
                        footprint="Connector_JST:JST_PH_B2B-PH-K_1x02_P2.00mm_Vertical",
                        mpn="B2B-PH-K", lcsc="", assembly="MANUAL-THT",
                        notes="Owner hand-solders! MUST use protected 18650 w/ BMS+NTC")
    jb1x, jb1y = pin_world_pos(cat, j_batt, "1")
    jb2x, jb2y = pin_world_pos(cat, j_batt, "2")
    s3.wire(jb2x, jb2y, jb2x - 10.16, jb2y)
    s3.add_pwr_with_flag("GND", jb2x - 10.16, jb2y, dx=-7.62)

    # VBAT_CONN -> PTC_BAT (THT Resettable 3A/6A PPTC) -> VBAT_FUSED -> Q_REV AO3401A
    s3.wire_pts((jb1x, jb1y), (jb1x + 12.70, jb1y))
    s3.add_pwr_with_flag("VBAT_CONN", jb1x + 12.70, jb1y, dx=5.08)

    f_bat = s3.add_sym("Fuse", "PTC_BAT", "RXEF250 2.5A PPTC", 76.20, 76.20, angle=90,
                       footprint="Capacitor_THT:C_Disc_D7.5mm_W4.4mm_P5.00mm",
                       mpn="RXEF250", lcsc="", assembly="MANUAL-THT",
                       notes="2.5A hold / 5.0A trip secondary fault guard; protected cell BMS is primary fast SCP!")
    q_rev = s3.add_sym("AO3401A", "Q_REV", "AO3401A (REV GUARD)", 104.14, 76.20, angle=90,
                       mpn="AO3401A", lcsc="C15127", assembly="SMT-Basic")
    # Check Q_REV angle=90 transform:
    # Base AO3401A: G=(-5.08,0), S=(0,-5.08), D=(0,+5.08).
    # At angle=90: xform(px,py) = (inst.x - py, inst.y - px)
    #   Pin 3 (D, (0,+5.08)) -> (x - 5.08, y) [LEFT]  -> VBAT_FUSED
    #   Pin 2 (S, (0,-5.08)) -> (x + 5.08, y) [RIGHT] -> VBAT_IP5306
    #   Pin 1 (G, (-5.08,0)) -> (x, y + 5.08) [DOWN]  -> 100k R_REV -> GND
    s3.wire_pts((jb1x + 12.70, jb1y), (jb1x + 12.70, 76.20), pin_world_pos(cat, f_bat, "1"))
    s3.junc(jb1x + 12.70, jb1y)
    s3.wire(pin_world_pos(cat, f_bat, "2")[0], pin_world_pos(cat, f_bat, "2")[1],
            pin_world_pos(cat, q_rev, "3")[0], pin_world_pos(cat, q_rev, "3")[1])

    gx, gy = pin_world_pos(cat, q_rev, "1")
    r_rev = s3.add_sym("R", "R_REV", "100k 1%", gx, gy + 10.16, mpn="0603WAF1003T5E", lcsc="C25803", assembly="SMT-Basic")
    s3.wire(gx, gy, pin_world_pos(cat, r_rev, "1")[0], pin_world_pos(cat, r_rev, "1")[1])
    s3.wire(pin_world_pos(cat, r_rev, "2")[0], pin_world_pos(cat, r_rev, "2")[1], gx, pin_world_pos(cat, r_rev, "2")[1] + 5.08)
    s3.add_pwr("GND", gx, pin_world_pos(cat, r_rev, "2")[1] + 5.08)

    # Protected VBAT_IP5306 rail -> C_BAT 10uF + MOD_IP5306.BAT + ADC divider
    qsx, qsy = pin_world_pos(cat, q_rev, "2")
    bus_bat_x = snap(qsx + 17.78)
    c_bat = s3.add_sym("C", "C_BAT", "10uF 16V", bus_bat_x, qsy + 12.70, footprint="Capacitor_SMD:C_0805_2012Metric", mpn="CL21A106KOQNNNE", lcsc="C15850", assembly="SMT-Basic")
    s3.wire(qsx, qsy, bus_bat_x, qsy)
    s3.junc(bus_bat_x, qsy)
    s3.wire(bus_bat_x, qsy, pin_world_pos(cat, c_bat, "1")[0], pin_world_pos(cat, c_bat, "1")[1])
    s3.wire(pin_world_pos(cat, c_bat, "2")[0], pin_world_pos(cat, c_bat, "2")[1], bus_bat_x, pin_world_pos(cat, c_bat, "2")[1] + 5.08)
    s3.add_pwr("GND", bus_bat_x, pin_world_pos(cat, c_bat, "2")[1] + 5.08)

    # ADC1 Battery Voltage Divider (VBAT_IP5306 / 2 -> GPIO1)
    adc_x = snap(bus_bat_x + 25.40)
    r_bt = s3.add_sym("R", "R_BAT_TOP", "100k 1%", adc_x, qsy + 12.70, mpn="0603WAF1003T5E", lcsc="C25803", assembly="SMT-Basic")
    r_bb = s3.add_sym("R", "R_BAT_BOT", "100k 1%", adc_x, qsy + 30.48, mpn="0603WAF1003T5E", lcsc="C25803", assembly="SMT-Basic")
    c_ba = s3.add_sym("C", "C_BAT_ADC", "100nF 16V", adc_x + 12.70, qsy + 30.48, mpn="CL10B104KO8NNNC", lcsc="C14663", assembly="SMT-Basic")
    s3.wire(bus_bat_x, qsy, adc_x, qsy)
    s3.junc(adc_x, qsy)
    s3.wire(adc_x, qsy, pin_world_pos(cat, r_bt, "1")[0], pin_world_pos(cat, r_bt, "1")[1])
    mid_y = snap((pin_world_pos(cat, r_bt, "2")[1] + pin_world_pos(cat, r_bb, "1")[1]) / 2.0)
    s3.wire(adc_x, pin_world_pos(cat, r_bt, "2")[1], adc_x, mid_y)
    s3.wire(adc_x, mid_y, adc_x, pin_world_pos(cat, r_bb, "1")[1])
    s3.junc(adc_x, mid_y)
    s3.wire_pts((adc_x, mid_y), (adc_x + 12.70, mid_y), pin_world_pos(cat, c_ba, "1"))
    s3.junc(adc_x + 12.70, mid_y)
    s3.wire(adc_x + 12.70, mid_y, adc_x + 22.86, mid_y)
    s3.hlabel("VBAT_ADC", "output", adc_x + 22.86, mid_y, 0)
    s3.wire(adc_x, pin_world_pos(cat, r_bb, "2")[1], adc_x, pin_world_pos(cat, r_bb, "2")[1] + 5.08)
    s3.add_pwr("GND", adc_x, pin_world_pos(cat, r_bb, "2")[1] + 5.08)
    s3.wire(adc_x + 12.70, pin_world_pos(cat, c_ba, "2")[1], adc_x + 12.70, pin_world_pos(cat, c_ba, "2")[1] + 5.08)
    s3.add_pwr("GND", adc_x + 12.70, pin_world_pos(cat, c_ba, "2")[1] + 5.08)

    # IP5306 Ready-Made Module [PROVISIONAL - NOT FINAL]
    mod_ip = s3.add_sym("MOD_IP5306_PROV", "MOD_IP5306", "IP5306 / MH-CD42 [PROVISIONAL]", 241.30, 81.28,
                        mpn="MH-CD42_IP5306_MODULE", lcsc="", assembly="MANUAL-MODULE",
                        notes="[PROVISIONAL - NOT FINAL] Verify physical pin pitch & height before PCB!")
    # VIN via cuttable SolderJumper_2_Bridged (JP_USB_VIN) so user can isolate if using module onboard USB
    vinx, viny = pin_world_pos(cat, mod_ip, "1")
    jp_vin = s3.add_sym("SolderJumper_2_Bridged", "JP_USB_VIN", "USB->IP5306 VIN", vinx - 20.32, viny,
                        assembly="EXCLUDE-BOM", notes="Cut trace if powering MH-CD42 via its onboard port")
    s3.wire(pin_world_pos(cat, jp_vin, "2")[0], pin_world_pos(cat, jp_vin, "2")[1], vinx, viny)
    s3.wire(pin_world_pos(cat, jp_vin, "1")[0], pin_world_pos(cat, jp_vin, "1")[1], pin_world_pos(cat, jp_vin, "1")[0] - 7.62, viny)
    s3.add_pwr("+5V_USB", pin_world_pos(cat, jp_vin, "1")[0] - 7.62, viny)

    # BAT pin -> VBAT_IP5306
    batx, baty = pin_world_pos(cat, mod_ip, "2")
    s3.wire_pts((adc_x, qsy), (batx - 10.16, qsy), (batx - 10.16, baty), (batx, baty))
    s3.junc(adc_x + 10.16, qsy)
    s3.wire(adc_x + 10.16, qsy, adc_x + 10.16, qsy - 10.16)
    s3.add_pwr_with_flag("VBAT_IP5306", adc_x + 10.16, qsy - 10.16, dx=7.62)

    # KEY pin -> SW3 (TS-1187A) to GND for wake / double-click OFF
    keyx, keyy = pin_world_pos(cat, mod_ip, "3")
    sw3 = s3.add_sym("SW_Push", "SW3", "TS-1187A PWR_KEY", keyx - 22.86, keyy + 12.70, mpn="TS-1187A-B-A-B", lcsc="C318884", assembly="SMT-Basic")
    sw3_2x, sw3_2y = pin_world_pos(cat, sw3, "2")
    sw3_1x, sw3_1y = pin_world_pos(cat, sw3, "1")
    s3.wire_pts((keyx, keyy), (sw3_2x, keyy), (sw3_2x, sw3_2y))
    s3.wire(sw3_1x, sw3_1y, sw3_1x - 7.62, sw3_1y)
    s3.add_pwr("GND", sw3_1x - 7.62, sw3_1y)

    # MOD_IP5306 GND (pin 5)
    tie_pwr_pin(s3, cat, mod_ip, "5", "GND", dy=7.62)

    # MOD_IP5306 VOUT -> +5V_IP5306 + 10uF + 100nF
    voutx, vouty = pin_world_pos(cat, mod_ip, "4")
    c_ip1 = s3.add_sym("C", "C_IP1", "10uF 16V", voutx + 15.24, vouty + 12.70, footprint="Capacitor_SMD:C_0805_2012Metric", mpn="CL21A106KOQNNNE", lcsc="C15850", assembly="SMT-Basic")
    c_ip2 = s3.add_sym("C", "C_IP2", "100nF 16V", voutx + 30.48, vouty + 12.70, mpn="CL10B104KO8NNNC", lcsc="C14663", assembly="SMT-Basic")
    ip_bus_xs = [voutx, voutx + 15.24, voutx + 30.48, voutx + 45.72]
    for xa, xb in zip(ip_bus_xs, ip_bus_xs[1:]):
        s3.wire(xa, vouty, xb, vouty)
    for comp in [c_ip1, c_ip2]:
        c1x, c1y = pin_world_pos(cat, comp, "1")
        c2x, c2y = pin_world_pos(cat, comp, "2")
        s3.junc(c1x, vouty)
        s3.wire(c1x, vouty, c1x, c1y)
        s3.wire(c2x, c2y, c2x, c2y + 5.08)
        s3.add_pwr("GND", c2x, c2y + 5.08)
    s3.add_pwr("+5V_IP5306", voutx + 45.72, vouty)

    s3.note(
        "REV 2.1 BATTERY & IP5306 MODULE NOTES:\n"
        "1. [PROVISIONAL MODULE - NOT FINAL]: MOD_IP5306 footprint pending physical MH-CD42 pin spacing check.\n"
        "2. Reverse Guard Q_REV (Drain=VBAT_FUSED, Source=VBAT_IP5306) blocks reversed battery w/ USB unplugged.\n"
        "   Keyed JST-PH connector (J_BATT) prevents reversal while USB connected. Use ONLY BMS-protected 18650.\n"
        "3. IP5306 ~45mA / 32s Auto-Shutoff: Active DeskFlow load (~150-350mA) stays above threshold. Use SW3 (KEY)\n"
        "   single tap to wake or double-click to shut OFF boost.\n"
        "4. IP5306 ~1-50ms VOUT droop on USB plug/unplug is bridged by Sheet 04 supercapacitor + TPS2116 backup!",
        22.86, 226.06, size=1.70,
    )
    sheets.append(s3)

    # =========================================================================
    # SHEET 04: 04_SUPERCAP_BACKUP.kicad_sch — 1S2P Charger, TPS61023 Boost & TPS2116 Mux
    # =========================================================================
    s4 = Sheet("04_SUPERCAP_BACKUP.kicad_sch", "04 - 1S2P (6.6F 3V) Supercap Charger, TPS61023 Boost & TPS2116 3.3V Mux", "A3")

    # Section A (Top Left): Regulated 1S2P Charger
    # +5V_IP5306 -> U_SC_LDO (XC6206P332MR 3.30V) -> D_SC_CHG (1N4148WS) -> R_SC_CHG1+2+3 (3x 22R series = 66R) -> V_SCAP
    u_ldo = s4.add_sym("XC6206P332MR", "U_SC_LDO", "XC6206P332MR (3.3V)", 60.96, 63.50,
                       mpn="XC6206P332MR", lcsc="C5446", assembly="SMT-Basic")
    ldo_inx, ldo_iny = pin_world_pos(cat, u_ldo, "3")
    ldo_ox, ldo_oy = pin_world_pos(cat, u_ldo, "2")
    tie_pwr_pin(s4, cat, u_ldo, "1", "GND", dy=7.62)

    s4.wire(ldo_inx, ldo_iny, ldo_inx - 20.32, ldo_iny)
    s4.add_pwr("+5V_IP5306", ldo_inx - 20.32, ldo_iny)
    c_sl1 = s4.add_sym("C", "C_SCL1", "1uF 16V", ldo_inx - 10.16, ldo_iny + 10.16, mpn="CL10A105KB8NNNC", lcsc="C15849", assembly="SMT-Basic")
    s4.junc(ldo_inx - 10.16, ldo_iny)
    s4.wire(ldo_inx - 10.16, ldo_iny, pin_world_pos(cat, c_sl1, "1")[0], pin_world_pos(cat, c_sl1, "1")[1])
    s4.wire(pin_world_pos(cat, c_sl1, "2")[0], pin_world_pos(cat, c_sl1, "2")[1], ldo_inx - 10.16, pin_world_pos(cat, c_sl1, "2")[1] + 5.08)
    s4.add_pwr("GND", ldo_inx - 10.16, pin_world_pos(cat, c_sl1, "2")[1] + 5.08)

    # LDO VOUT -> C_SCL2 (1uF) -> D_SC_CHG (1N4148WS) -> 3x 22R series (66R) -> V_SCAP
    c_sl2 = s4.add_sym("C", "C_SCL2", "1uF 16V", ldo_ox + 7.62, ldo_oy + 10.16, mpn="CL10A105KB8NNNC", lcsc="C15849", assembly="SMT-Basic")
    d_chg = s4.add_sym("D", "D_SC_CHG", "1N4148WS", ldo_ox + 20.32, ldo_oy, angle=270, mpn="1N4148WS", lcsc="C2128", assembly="SMT-Basic")
    r_c1 = s4.add_sym("R", "R_SC_CHG1", "22R 1%", ldo_ox + 35.56, ldo_oy, angle=90, mpn="0603WAF220JT5E", lcsc="C23345", assembly="SMT-Basic")
    r_c2 = s4.add_sym("R", "R_SC_CHG2", "22R 1%", ldo_ox + 48.26, ldo_oy, angle=90, mpn="0603WAF220JT5E", lcsc="C23345", assembly="SMT-Basic")
    r_c3 = s4.add_sym("R", "R_SC_CHG3", "22R 1%", ldo_ox + 60.96, ldo_oy, angle=90, mpn="0603WAF220JT5E", lcsc="C23345", assembly="SMT-Basic")

    s4.wire(ldo_ox, ldo_oy, ldo_ox + 7.62, ldo_oy)
    s4.junc(ldo_ox + 7.62, ldo_oy)
    s4.wire(ldo_ox + 7.62, ldo_oy, pin_world_pos(cat, c_sl2, "1")[0], pin_world_pos(cat, c_sl2, "1")[1])
    s4.wire(pin_world_pos(cat, c_sl2, "2")[0], pin_world_pos(cat, c_sl2, "2")[1], ldo_ox + 7.62, pin_world_pos(cat, c_sl2, "2")[1] + 5.08)
    s4.add_pwr("GND", ldo_ox + 7.62, pin_world_pos(cat, c_sl2, "2")[1] + 5.08)

    s4.wire(ldo_ox + 7.62, ldo_oy, pin_world_pos(cat, d_chg, "2")[0], pin_world_pos(cat, d_chg, "2")[1])
    s4.wire(pin_world_pos(cat, d_chg, "1")[0], pin_world_pos(cat, d_chg, "1")[1], pin_world_pos(cat, r_c1, "1")[0], pin_world_pos(cat, r_c1, "1")[1])
    s4.wire(pin_world_pos(cat, r_c1, "2")[0], pin_world_pos(cat, r_c1, "2")[1], pin_world_pos(cat, r_c2, "1")[0], pin_world_pos(cat, r_c2, "1")[1])
    s4.wire(pin_world_pos(cat, r_c2, "2")[0], pin_world_pos(cat, r_c2, "2")[1], pin_world_pos(cat, r_c3, "1")[0], pin_world_pos(cat, r_c3, "1")[1])
    r3_2x, r3_2y = pin_world_pos(cat, r_c3, "2")
    s4.wire(r3_2x, r3_2y, r3_2x + 12.70, r3_2y)
    s4.add_pwr_with_flag("V_SCAP", r3_2x + 12.70, r3_2y, dx=7.62)

    # 1S2P Parallel Bank (SC1 // SC2 = 6.6F nominal @ <= 3.0V) + Bleed Bias + Secondary OVP Zener
    # Both + terminals connected to V_SCAP; both - terminals connected to GND (NO series balancing!)
    bank_top_y = snap(104.14)
    bank_bot_y = snap(132.08)
    cols = [snap(45.72), snap(66.04), snap(86.36), snap(101.60), snap(121.92)]  # SC1, SC2, R_BL1, R_BL2, DZ_OVP

    sc1 = s4.add_sym("C_Pol", "SC1", "3.3F 3.0V (1S2P #1)", cols[0], (bank_top_y + bank_bot_y) / 2.0,
                     footprint="Capacitor_THT:CP_Radial_D8.0mm_P3.50mm", mpn="TV0820-3R0335-R", lcsc="", assembly="MANUAL-THT",
                     notes="1S2P PARALLEL BANK (6.6F nominal, max 3.0V)")
    sc2 = s4.add_sym("C_Pol", "SC2", "3.3F 3.0V (1S2P #2)", cols[1], (bank_top_y + bank_bot_y) / 2.0,
                     footprint="Capacitor_THT:CP_Radial_D8.0mm_P3.50mm", mpn="TV0820-3R0335-R", lcsc="", assembly="MANUAL-THT")
    r_bl1 = s4.add_sym("R", "R_SC_BLEED1", "10k 1%", cols[2], (bank_top_y + bank_bot_y) / 2.0, mpn="0603WAF1002T5E", lcsc="C25804", assembly="SMT-Basic")
    r_bl2 = s4.add_sym("R", "R_SC_BLEED2", "10k 1%", cols[3], (bank_top_y + bank_bot_y) / 2.0, mpn="0603WAF1002T5E", lcsc="C25804", assembly="SMT-Basic")
    dz_ovp = s4.add_sym("D_Zener", "DZ_OVP", "BZT52C2V7 (OVP)", cols[4], (bank_top_y + bank_bot_y) / 2.0, mpn="BZT52C2V7", lcsc="C10682", assembly="SMT-Basic",
                        notes="Secondary OVP clamp only (NOT series cell balancing)")

    s4.add_pwr("V_SCAP", cols[0], bank_top_y - 10.16)
    s4.wire(cols[0], bank_top_y - 10.16, cols[0], bank_top_y)
    s4.junc(cols[0], bank_top_y)
    for ca, cb in zip(cols, cols[1:]):
        s4.wire(ca, bank_top_y, cb, bank_top_y)
        if cb != cols[-1]:
            s4.junc(cb, bank_top_y)
    for comp, col_x in zip([sc1, sc2, r_bl1, r_bl2, dz_ovp], cols):
        p1x, p1y = pin_world_pos(cat, comp, "1")
        p2x, p2y = pin_world_pos(cat, comp, "2")
        s4.wire(col_x, bank_top_y, p1x, p1y)
        s4.wire(p2x, p2y, col_x, bank_bot_y)
    for ca, cb in zip(cols, cols[1:]):
        s4.wire(ca, bank_bot_y, cb, bank_bot_y)
        if ca != cols[0]:
            s4.junc(ca, bank_bot_y)
    s4.junc(cols[2], bank_bot_y)
    s4.wire(cols[2], bank_bot_y, cols[2], bank_bot_y + 5.08)
    s4.add_pwr("GND", cols[2], bank_bot_y + 5.08)

    # Section B (Center): 1S2P -> +3V3_SCAP (3.39V) Step-Up Boost (TPS61023DRLR C919459)
    u_bst = s4.add_sym("TPS61023DRLR", "U_SC_BST", "TPS61023DRLR (3.39V)", 190.50, 96.52,
                       mpn="TPS61023DRLR", lcsc="C919459", assembly="SMT-Extended")
    b_vinx, b_viny = pin_world_pos(cat, u_bst, "3")
    b_enx, b_eny = pin_world_pos(cat, u_bst, "2")
    b_swx, b_swy = pin_world_pos(cat, u_bst, "5")
    b_vox, b_voy = pin_world_pos(cat, u_bst, "6")
    b_fbx, b_fby = pin_world_pos(cat, u_bst, "1")
    tie_pwr_pin(s4, cat, u_bst, "4", "GND", dy=7.62)

    # VIN & EN tied to V_SCAP + C_BST_IN (10uF) + Inductor L_SCAP (1.0uH SWPA4030S1R0NT) to SW
    vscap_b_x = snap(b_vinx - 27.94)
    s4.wire_pts((b_vinx, b_viny), (b_vinx - 10.16, b_viny), (b_vinx - 10.16, b_eny), (b_enx, b_eny))
    s4.junc(b_vinx - 10.16, b_viny)
    s4.wire(b_vinx - 10.16, b_viny, vscap_b_x, b_viny)
    s4.add_pwr("V_SCAP", vscap_b_x, b_viny)

    c_bi = s4.add_sym("C", "C_BST_IN", "10uF 16V", b_vinx - 17.78, b_viny + 12.70, footprint="Capacitor_SMD:C_0805_2012Metric", mpn="CL21A106KOQNNNE", lcsc="C15850", assembly="SMT-Basic")
    s4.junc(b_vinx - 17.78, b_viny)
    s4.wire(b_vinx - 17.78, b_viny, pin_world_pos(cat, c_bi, "1")[0], pin_world_pos(cat, c_bi, "1")[1])
    s4.wire(pin_world_pos(cat, c_bi, "2")[0], pin_world_pos(cat, c_bi, "2")[1], b_vinx - 17.78, pin_world_pos(cat, c_bi, "2")[1] + 5.08)
    s4.add_pwr("GND", b_vinx - 17.78, pin_world_pos(cat, c_bi, "2")[1] + 5.08)

    l_sc = s4.add_sym("L", "L_SCAP", "1.0uH 4.15A", b_swx - 17.78, b_swy + 33.02, angle=90,
                      footprint="Inductor_SMD:L_Sunlord_SWPA4030S", mpn="SWPA4030S1R0NT", lcsc="C42193", assembly="SMT-Extended")
    s4.wire_pts((b_swx, b_swy), (b_swx - 7.62, b_swy), (b_swx - 7.62, pin_world_pos(cat, l_sc, "2")[1]), pin_world_pos(cat, l_sc, "2"))
    s4.wire(pin_world_pos(cat, l_sc, "1")[0], pin_world_pos(cat, l_sc, "1")[1], pin_world_pos(cat, l_sc, "1")[0] - 7.62, pin_world_pos(cat, l_sc, "1")[1])
    s4.add_pwr("V_SCAP", pin_world_pos(cat, l_sc, "1")[0] - 7.62, pin_world_pos(cat, l_sc, "1")[1])

    # VOUT -> +3V3_SCAP + 2x 22uF (C45783 Basic) + FB divider (470k C2907171 Basic / 100k C25803 Basic = 3.392V)
    bo_xs = [b_vox, b_vox + 12.70, b_vox + 22.86, b_vox + 33.02, b_vox + 45.72]
    for xa, xb in zip(bo_xs, bo_xs[1:]):
        s4.wire(xa, b_voy, xb, b_voy)
    c_bo1 = s4.add_sym("C", "C_BST_O1", "22uF 25V", b_vox + 12.70, b_voy + 12.70, footprint="Capacitor_SMD:C_0805_2012Metric", mpn="CL21A226MAQNNNE", lcsc="C45783", assembly="SMT-Basic")
    c_bo2 = s4.add_sym("C", "C_BST_O2", "22uF 25V", b_vox + 22.86, b_voy + 12.70, footprint="Capacitor_SMD:C_0805_2012Metric", mpn="CL21A226MAQNNNE", lcsc="C45783", assembly="SMT-Basic")
    for cc in [c_bo1, c_bo2]:
        c1x, c1y = pin_world_pos(cat, cc, "1")
        c2x, c2y = pin_world_pos(cat, cc, "2")
        s4.junc(c1x, b_voy)
        s4.wire(c1x, b_voy, c1x, c1y)
        s4.wire(c2x, c2y, c2x, c2y + 5.08)
        s4.add_pwr("GND", c2x, c2y + 5.08)

    fb_col_x = snap(b_vox + 33.02)
    r_fb1 = s4.add_sym("R", "R_BST_TOP", "470k 1%", fb_col_x, b_fby + 12.70, mpn="0603WAF4703T5E", lcsc="C2907171", assembly="SMT-Basic")
    r_fb2 = s4.add_sym("R", "R_BST_BOT", "100k 1%", fb_col_x, b_fby + 30.48, mpn="0603WAF1003T5E", lcsc="C25803", assembly="SMT-Basic")
    s4.junc(fb_col_x, b_voy)
    s4.wire(fb_col_x, b_voy, fb_col_x, pin_world_pos(cat, r_fb1, "1")[1])
    fb_mid_y = snap((pin_world_pos(cat, r_fb1, "2")[1] + pin_world_pos(cat, r_fb2, "1")[1]) / 2.0)
    s4.wire(fb_col_x, pin_world_pos(cat, r_fb1, "2")[1], fb_col_x, fb_mid_y)
    s4.wire(fb_col_x, fb_mid_y, fb_col_x, pin_world_pos(cat, r_fb2, "1")[1])
    s4.junc(fb_col_x, fb_mid_y)
    s4.wire_pts((b_fbx, b_fby), (b_fbx + 5.08, b_fby), (b_fbx + 5.08, fb_mid_y), (fb_col_x, fb_mid_y))
    s4.wire(fb_col_x, pin_world_pos(cat, r_fb2, "2")[1], fb_col_x, pin_world_pos(cat, r_fb2, "2")[1] + 5.08)
    s4.add_pwr("GND", fb_col_x, pin_world_pos(cat, r_fb2, "2")[1] + 5.08)
    s4.add_pwr("+3V3_SCAP", b_vox + 45.72, b_voy)

    # Section C (Right): TPS2116DRLR Seamless 3.3V Mux (+3V3_BUCK vs +3V3_SCAP -> +3V3_MCU)
    u_mux = s4.add_sym("TPS2116DRLR", "U_MUX", "TPS2116DRLR", 314.96, 106.68,
                       mpn="TPS2116DRLR", lcsc="C3235557", assembly="SMT-Extended")
    v1x, v1y = pin_world_pos(cat, u_mux, "3")    # VIN1 (+3V3_BUCK)
    v2x, v2y = pin_world_pos(cat, u_mux, "6")    # VIN2 (+3V3_SCAP)
    mx, my = pin_world_pos(cat, u_mux, "5")      # MODE (+5V_IP5306)
    pr1x, pr1y = pin_world_pos(cat, u_mux, "4")  # PR1 (monitors +5V_IP5306)
    vo1x, vo1y = pin_world_pos(cat, u_mux, "2")  # VOUT (+3V3_MCU)
    vo2x, vo2y = pin_world_pos(cat, u_mux, "7")  # VOUT (+3V3_MCU)
    stx, sty = pin_world_pos(cat, u_mux, "8")    # ~ST

    tie_pwr_pin(s4, cat, u_mux, "1", "GND", dy=5.08)

    # VIN1 = +3V3_BUCK + C_MUX1 (10uF) + C_MUX2 (100nF) oriented UP above +3V3_BUCK and well left of C_MUX3
    s4.wire(v1x, v1y, v1x - 53.34, v1y)
    s4.add_pwr("+3V3_BUCK", v1x - 53.34, v1y)
    c_mx1 = s4.add_sym("C", "C_MUX1", "10uF 16V", v1x - 30.48, v1y - 10.16, angle=180, footprint="Capacitor_SMD:C_0805_2012Metric", mpn="CL21A106KOQNNNE", lcsc="C15850", assembly="SMT-Basic")
    c_mx2 = s4.add_sym("C", "C_MUX2", "100nF 16V", v1x - 43.18, v1y - 10.16, angle=180, mpn="CL10B104KO8NNNC", lcsc="C14663", assembly="SMT-Basic")
    for cc in [c_mx1, c_mx2]:
        c1x, c1y = pin_world_pos(cat, cc, "1")
        c2x, c2y = pin_world_pos(cat, cc, "2")
        s4.junc(c1x, v1y)
        s4.wire(c1x, v1y, c1x, c1y)
        s4.wire(c2x, c2y, c2x, c2y - 5.08)
        s4.add_pwr("GND", c2x, c2y - 5.08, angle=180)

    # MODE (pin 5) tied to +5V_IP5306 well clear to the left of U_MUX
    s4.wire(mx, my, mx - 25.40, my)
    s4.add_pwr("+5V_IP5306", mx - 25.40, my)

    # VIN2 = +3V3_SCAP + C_MUX3 (10uF) routed UP & LEFT cleanly
    s4.wire_pts((v2x, v2y), (v2x - 7.62, v2y), (v2x - 7.62, v2y - 40.64), (v2x - 27.94, v2y - 40.64))
    c_mx3 = s4.add_sym("C", "C_MUX3", "10uF 16V", v2x - 17.78, v2y - 30.48, footprint="Capacitor_SMD:C_0805_2012Metric", mpn="CL21A106KOQNNNE", lcsc="C15850", assembly="SMT-Basic")
    s4.junc(v2x - 17.78, v2y - 40.64)
    s4.wire(v2x - 17.78, v2y - 40.64, pin_world_pos(cat, c_mx3, "1")[0], pin_world_pos(cat, c_mx3, "1")[1])
    s4.wire(pin_world_pos(cat, c_mx3, "2")[0], pin_world_pos(cat, c_mx3, "2")[1], v2x - 17.78, pin_world_pos(cat, c_mx3, "2")[1] + 5.08)
    s4.add_pwr("GND", v2x - 17.78, pin_world_pos(cat, c_mx3, "2")[1] + 5.08)
    s4.add_pwr("+3V3_SCAP", v2x - 27.94, v2y - 40.64)

    # PR1 Divider monitoring +5V_IP5306 + C_PR1 (100nF noise filter) + R_PR1_HYST (330k) to ~ST
    pr_x = snap(pr1x - 25.40)
    pr_y = snap(pr1y + 40.64)
    r_p1t = s4.add_sym("R", "R_PR1_TOP", "33k 1%", pr_x, pr_y - 10.16, mpn="0603WAF3302T5E", lcsc="C17633", assembly="SMT-Basic")
    r_p1b = s4.add_sym("R", "R_PR1_BOT", "10k 1%", pr_x, pr_y + 10.16, mpn="0603WAF1002T5E", lcsc="C25804", assembly="SMT-Basic")
    c_pr1 = s4.add_sym("C", "C_PR1", "100nF 16V", pr_x - 12.70, pr_y + 10.16, mpn="CL10B104KO8NNNC", lcsc="C14663", assembly="SMT-Basic")
    r_hyst = s4.add_sym("R", "R_PR1_HYST", "330k 1%", pr_x + 25.40, pr_y + 15.24, angle=90, mpn="0603WAF3303T5E", lcsc="C23137", assembly="SMT-Basic")

    s4.wire_pts((pr1x, pr1y), (pr_x - 12.70, pr1y), (pr_x - 12.70, pr_y), (pr_x, pr_y))
    s4.junc(pr_x - 12.70, pr_y)
    s4.wire(pr_x - 12.70, pr_y, pin_world_pos(cat, c_pr1, "1")[0], pin_world_pos(cat, c_pr1, "1")[1])
    s4.wire(pin_world_pos(cat, c_pr1, "2")[0], pin_world_pos(cat, c_pr1, "2")[1], pr_x - 12.70, pin_world_pos(cat, c_pr1, "2")[1] + 5.08)
    s4.add_pwr("GND", pr_x - 12.70, pin_world_pos(cat, c_pr1, "2")[1] + 5.08)

    s4.junc(pr_x, pr_y)
    s4.wire(pr_x, pin_world_pos(cat, r_p1t, "2")[1], pr_x, pr_y)
    s4.wire(pr_x, pr_y, pr_x, pin_world_pos(cat, r_p1b, "1")[1])
    s4.wire(pr_x, pin_world_pos(cat, r_p1t, "1")[1], pr_x, pin_world_pos(cat, r_p1t, "1")[1] - 5.08)
    s4.add_pwr("+5V_IP5306", pr_x, pin_world_pos(cat, r_p1t, "1")[1] - 5.08)
    s4.wire(pr_x, pin_world_pos(cat, r_p1b, "2")[1], pr_x, pin_world_pos(cat, r_p1b, "2")[1] + 5.08)
    s4.add_pwr("GND", pr_x, pin_world_pos(cat, r_p1b, "2")[1] + 5.08)

    s4.wire_pts((pr_x, pr_y), (pr_x + 12.70, pr_y), (pr_x + 12.70, pin_world_pos(cat, r_hyst, "1")[1]), pin_world_pos(cat, r_hyst, "1"))
    s4.wire(pin_world_pos(cat, r_hyst, "2")[0], pin_world_pos(cat, r_hyst, "2")[1], pin_world_pos(cat, r_hyst, "2")[0] + 7.62, pin_world_pos(cat, r_hyst, "2")[1])
    s4.label("MUX_ST", pin_world_pos(cat, r_hyst, "2")[0] + 7.62, pin_world_pos(cat, r_hyst, "2")[1], 0)

    # VOUT pins (2, 7) -> +3V3_MCU + C_BK1 (220uF THT manual) + C_BK2 (22uF Basic) + C_BK3 (100nF Basic)
    vout_mux_x = snap(vo1x + 12.70)
    s4.wire(vo1x, vo1y, vout_mux_x, vo1y)
    s4.wire(vo2x, vo2y, vout_mux_x, vo2y)
    s4.wire(vout_mux_x, vo1y, vout_mux_x, vo2y)
    s4.junc(vout_mux_x, vo1y)
    bk_xs = [vout_mux_x, vout_mux_x + 15.24, vout_mux_x + 33.02, vout_mux_x + 48.26, vout_mux_x + 60.96]
    for xa, xb in zip(bk_xs, bk_xs[1:]):
        s4.wire(xa, vo1y, xb, vo1y)

    c_bk1 = s4.add_sym("C_Pol", "C_BK1", "220uF 16V (THT)", vout_mux_x + 15.24, vo1y + 12.70, mpn="220uF_16V_RADIAL", lcsc="", assembly="MANUAL-THT", notes="Bulk holdup across 8us TPS2116 mux switchover")
    c_bk2 = s4.add_sym("C", "C_BK2", "22uF 25V", vout_mux_x + 33.02, vo1y + 12.70, footprint="Capacitor_SMD:C_0805_2012Metric", mpn="CL21A226MAQNNNE", lcsc="C45783", assembly="SMT-Basic")
    c_bk3 = s4.add_sym("C", "C_BK3", "100nF 16V", vout_mux_x + 48.26, vo1y + 12.70, mpn="CL10B104KO8NNNC", lcsc="C14663", assembly="SMT-Basic")
    for cc in [c_bk1, c_bk2, c_bk3]:
        c1x, c1y = pin_world_pos(cat, cc, "1")
        c2x, c2y = pin_world_pos(cat, cc, "2")
        s4.junc(c1x, vo1y)
        s4.wire(c1x, vo1y, c1x, c1y)
        s4.wire(c2x, c2y, c2x, c2y + 5.08)
        s4.add_pwr("GND", c2x, c2y + 5.08)
    s4.add_pwr("+3V3_MCU", vout_mux_x + 60.96, vo1y)

    # ~ST output (pin 8) -> R_ST_PU (10k to +3V3_MCU) + MUX_ST + PWR_FAIL_N (GPIO38)
    st_bus_x = snap(stx + 63.50)
    st_y = snap(sty + 45.72)
    s4.wire_pts((stx, sty), (stx + 7.62, sty), (stx + 7.62, st_y), (st_bus_x, st_y))
    s4.junc(st_bus_x, st_y)
    r_st_pu = s4.add_sym("R", "R_ST_PU", "10k 1%", st_bus_x, st_y - 10.16, mpn="0603WAF1002T5E", lcsc="C25804", assembly="SMT-Basic")
    s4.wire(st_bus_x, pin_world_pos(cat, r_st_pu, "2")[1], st_bus_x, st_y)
    s4.wire(st_bus_x, pin_world_pos(cat, r_st_pu, "1")[1], st_bus_x, pin_world_pos(cat, r_st_pu, "1")[1] - 5.08)
    s4.add_pwr("+3V3_MCU", st_bus_x, pin_world_pos(cat, r_st_pu, "1")[1] - 5.08)
    s4.wire(st_bus_x, st_y, st_bus_x, st_y + 10.16)
    s4.label("MUX_ST", st_bus_x, st_y + 10.16, 270)
    s4.wire(st_bus_x, st_y, st_bus_x + 15.24, st_y)
    s4.hlabel("PWR_FAIL_N", "output", st_bus_x + 15.24, st_y, 0)

    s4.note(
        "1S2P (6.6F @ 3.0V MAX) SUPERCAP CHARGER + TPS61023 (3.39V) + TPS2116 NOTES:\n"
        "1. Charger: XC6206P332MR (3.30V Basic C5446) -> 1N4148WS (C2128) -> 3x 22R series (66R, max 40.5mA, <=35.7mW/0603).\n"
        "   R_SC_BLEED1//2 (5k) guarantees Vf >= 0.49-0.58V -> V_SCAP settles at ~2.72V (<=2.88V @ 70C) + BZT52C2V7 OVP clamp.\n"
        "2. 1S2P Bank: SC1 // SC2 in PARALLEL (6.6F nom / 5.28F WC, ~42.5mOhm ESR) — ZERO series balancing required!\n"
        "3. Boost: TPS61023DRLR (C919459) boosts V_SCAP (~2.7V -> 1.0V) to +3V3_SCAP (3.39V) for TPS2116 VIN2.\n"
        "4. Mux: TPS2116 switches +3V3_BUCK -> +3V3_SCAP in 8us when +5V_IP5306 < 4.07V (~13.7s WC active / ~6.3-29s shed).",
        20.32, 223.52, size=1.60,
    )
    sheets.append(s4)

    # =========================================================================
    # SHEET 05: 05_BUCK_3V3_RAILS.kicad_sch — Primary 3.3V Buck (+3V3_BUCK) & Single-Buck Default
    # =========================================================================
    s5 = Sheet("05_BUCK_3V3_RAILS.kicad_sch", "05 - 3.3V Buck Modules [PROVISIONAL] & Single-Buck Routing", "A3")

    # MOD_BUCK1 (+5V_IP5306 -> +3V3_BUCK -> feeds U_MUX VIN1!)
    b1 = s5.add_sym("MOD_BUCK_3V3_PROV", "MOD_BUCK1", "BUCK_3V3_MAIN [PROVISIONAL]", 114.30, 81.28,
                    mpn="MINI360_OR_MP1584_3V3", lcsc="", assembly="MANUAL-MODULE",
                    notes="[PROVISIONAL - NOT FINAL] >=1.5A cont @ 3.30V verified BEFORE soldering!")
    tie_pwr_pin(s5, cat, b1, "1", "+5V_IP5306", dx=-12.70)
    tie_pwr_pin(s5, cat, b1, "2", "GND", dx=-12.70, dy=7.62)
    tie_pwr_pin(s5, cat, b1, "4", "GND", dx=12.70, dy=7.62)

    b1_ox, b1_oy = pin_world_pos(cat, b1, "3")
    c_m1 = s5.add_sym("C", "C_3V3M1", "10uF 16V", b1_ox + 15.24, b1_oy + 10.16, footprint="Capacitor_SMD:C_0805_2012Metric", mpn="CL21A106KOQNNNE", lcsc="C15850", assembly="SMT-Basic")
    c_m2 = s5.add_sym("C", "C_3V3M2", "100nF 16V", b1_ox + 30.48, b1_oy + 10.16, mpn="CL10B104KO8NNNC", lcsc="C14663", assembly="SMT-Basic")
    for xa, xb in [(b1_ox, b1_ox + 15.24), (b1_ox + 15.24, b1_ox + 30.48), (b1_ox + 30.48, b1_ox + 45.72), (b1_ox + 45.72, b1_ox + 60.96)]:
        s5.wire(xa, b1_oy, xb, b1_oy)
    for cc in [c_m1, c_m2]:
        c1x, c1y = pin_world_pos(cat, cc, "1")
        c2x, c2y = pin_world_pos(cat, cc, "2")
        s5.junc(c1x, b1_oy)
        s5.wire(c1x, b1_oy, c1x, c1y)
        s5.wire(c2x, c2y, c2x, c2y + 5.08)
        s5.add_pwr("GND", c2x, c2y + 5.08)

    r_l1 = s5.add_sym("R", "R_LED_MCU", "1k 1%", b1_ox + 45.72, b1_oy + 10.16, mpn="0603WAF1001T5E", lcsc="C21190", assembly="SMT-Basic")
    d_l1 = s5.add_sym("LED", "D_3V3_MCU", "GREEN 0603", b1_ox + 45.72, b1_oy + 25.40, mpn="KT-0603G", lcsc="C72043", assembly="SMT-Basic")
    s5.junc(b1_ox + 45.72, b1_oy)
    s5.wire(b1_ox + 45.72, b1_oy, pin_world_pos(cat, r_l1, "1")[0], pin_world_pos(cat, r_l1, "1")[1])
    s5.wire(pin_world_pos(cat, r_l1, "2")[0], pin_world_pos(cat, r_l1, "2")[1],
            pin_world_pos(cat, d_l1, "2")[0], pin_world_pos(cat, d_l1, "2")[1])
    s5.wire(pin_world_pos(cat, d_l1, "1")[0], pin_world_pos(cat, d_l1, "1")[1], b1_ox + 45.72, pin_world_pos(cat, d_l1, "1")[1] + 5.08)
    s5.add_pwr("GND", b1_ox + 45.72, pin_world_pos(cat, d_l1, "1")[1] + 5.08)
    s5.add_pwr("+3V3_BUCK", b1_ox + 60.96, b1_oy)

    # Optional MOD_BUCK2 (+5V_IP5306 -> +3V3_PERIPH via JP_SINGLE_BUCK; DEFAULT 1-2 = Single-Buck Backed-Up!)
    b2 = s5.add_sym("MOD_BUCK_3V3_PROV", "MOD_BUCK2", "BUCK_3V3_OPT [PROVISIONAL]", 114.30, 154.94,
                    mpn="OPTIONAL_DNP_IN_1BUCK", lcsc="", assembly="MANUAL-MODULE",
                    notes="[PROVISIONAL / OPTIONAL] Leave UNPOPULATED in Single-Buck backed-up default (JP_SINGLE_BUCK 1-2)")
    tie_pwr_pin(s5, cat, b2, "1", "+5V_IP5306", dx=-12.70)
    tie_pwr_pin(s5, cat, b2, "2", "GND", dx=-12.70, dy=12.70)
    tie_pwr_pin(s5, cat, b2, "4", "GND", dx=10.16, dy=15.24)

    b2_ox, b2_oy = pin_world_pos(cat, b2, "3")
    jp_sb = s5.add_sym("SolderJumper_3_Bridged12", "JP_SINGLE_BUCK", "1-2:1-BUCK(BACKED) / 2-3:2-BUCK", b2_ox + 33.02, b2_oy,
                       assembly="EXCLUDE-BOM", notes="DEFAULT 1-2 bridged: +3V3_MCU backs up BOTH MCU+Peripherals! Cut 1-2 & bridge 2-3 to use optional MOD_BUCK2")
    jp1x, jp1y = pin_world_pos(cat, jp_sb, "1")
    jp2x, jp2y = pin_world_pos(cat, jp_sb, "2")
    jp3x, jp3y = pin_world_pos(cat, jp_sb, "3")
    # Pin 1 (+3V3_MCU default!), Pin 3 (MOD_BUCK2 optional)
    tie_pwr_pin(s5, cat, jp_sb, "1", "+3V3_MCU", dx=-7.62, dy=-12.70)
    s5.wire_pts((b2_ox, b2_oy), (b2_ox + 15.24, b2_oy), (b2_ox + 15.24, jp3y), (jp3x, jp3y))

    c_p1 = s5.add_sym("C", "C_3V3P1", "10uF 16V", jp2x + 15.24, jp2y + 10.16, footprint="Capacitor_SMD:C_0805_2012Metric", mpn="CL21A106KOQNNNE", lcsc="C15850", assembly="SMT-Basic")
    c_p2 = s5.add_sym("C", "C_3V3P2", "100nF 16V", jp2x + 30.48, jp2y + 10.16, mpn="CL10B104KO8NNNC", lcsc="C14663", assembly="SMT-Basic")
    for xa, xb in [(jp2x, jp2x + 15.24), (jp2x + 15.24, jp2x + 30.48), (jp2x + 30.48, jp2x + 45.72), (jp2x + 45.72, jp2x + 60.96)]:
        s5.wire(xa, jp2y, xb, jp2y)
    for cc in [c_p1, c_p2]:
        c1x, c1y = pin_world_pos(cat, cc, "1")
        c2x, c2y = pin_world_pos(cat, cc, "2")
        s5.junc(c1x, jp2y)
        s5.wire(c1x, jp2y, c1x, c1y)
        s5.wire(c2x, c2y, c2x, c2y + 5.08)
        s5.add_pwr("GND", c2x, c2y + 5.08)

    r_l2 = s5.add_sym("R", "R_LED_PER", "1k 1%", jp2x + 45.72, jp2y + 10.16, mpn="0603WAF1001T5E", lcsc="C21190", assembly="SMT-Basic")
    d_l2 = s5.add_sym("LED", "D_3V3_PER", "GREEN 0603", jp2x + 45.72, jp2y + 25.40, mpn="KT-0603G", lcsc="C72043", assembly="SMT-Basic")
    s5.junc(jp2x + 45.72, jp2y)
    s5.wire(jp2x + 45.72, jp2y, pin_world_pos(cat, r_l2, "1")[0], pin_world_pos(cat, r_l2, "1")[1])
    s5.wire(pin_world_pos(cat, r_l2, "2")[0], pin_world_pos(cat, r_l2, "2")[1],
            pin_world_pos(cat, d_l2, "2")[0], pin_world_pos(cat, d_l2, "2")[1])
    s5.wire(pin_world_pos(cat, d_l2, "1")[0], pin_world_pos(cat, d_l2, "1")[1], jp2x + 45.72, pin_world_pos(cat, d_l2, "1")[1] + 5.08)
    s5.add_pwr("GND", jp2x + 45.72, pin_world_pos(cat, d_l2, "1")[1] + 5.08)
    s5.add_pwr_with_flag("+3V3_PERIPH", jp2x + 60.96, jp2y, dx=10.16)

    s5.note(
        "REV 2.1 SINGLE-BUCK DEFAULT POWER NOTES:\n"
        "1. RECOMMENDED (Default JP_SINGLE_BUCK 1-2 bridged): ONE buck (MOD_BUCK1, >=1.5A cont @ 3.30V,\n"
        "   <=40mVpp ripple) feeds U_MUX (+3V3_MCU -> +3V3_PERIPH), keeping MCU + TFT + 3.3V SD backed up together!\n"
        "   (Zero SPI backfeed & allows SD.flush() during 1S2P backup!)\n"
        "2. OPTIONAL 2-BUCK MODE: Populate MOD_BUCK2, cut JP_SINGLE_BUCK 1-2 & bridge 2-3 (NOTE: +3V3_PERIPH unbacked).",
        22.86, 231.14, size=1.70,
    )
    sheets.append(s5)

    # =========================================================================
    # SHEET 06: 06_LED_AUDIO_BUZZER.kicad_sch — WS2812B Shifter, Buzzer (Active-LOW) & MAX98357A
    # =========================================================================
    s6 = Sheet("06_LED_AUDIO_BUZZER.kicad_sch", "06 - WS2812B Shifter, Active-LOW Buzzer & MAX98357A [PROVISIONAL]", "A3")

    # Section A: WS2812B Strip + SN74AHCT1G125DBVR
    u7 = s6.add_sym("SN74AHCT1G125DBVR", "U7", "SN74AHCT1G125DBVR", 91.44, 71.12,
                    mpn="SN74AHCT1G125DBVR", lcsc="C7484", assembly="SMT-Extended")
    vccx, vccy = pin_world_pos(cat, u7, "5")
    oex, oey = pin_world_pos(cat, u7, "1")
    ax, ay = pin_world_pos(cat, u7, "2")
    yx, yy = pin_world_pos(cat, u7, "4")

    s6.wire(vccx, vccy, vccx - 20.32, vccy)
    s6.add_pwr("+5V_IP5306", vccx - 20.32, vccy)
    c_u7 = s6.add_sym("C", "C_U7", "100nF 16V", vccx - 10.16, vccy - 10.16, angle=180, mpn="CL10B104KO8NNNC", lcsc="C14663", assembly="SMT-Basic")
    s6.junc(vccx - 10.16, vccy)
    s6.wire(vccx - 10.16, vccy, pin_world_pos(cat, c_u7, "1")[0], pin_world_pos(cat, c_u7, "1")[1])
    s6.wire(pin_world_pos(cat, c_u7, "2")[0], pin_world_pos(cat, c_u7, "2")[1], vccx - 10.16, pin_world_pos(cat, c_u7, "2")[1] - 5.08)
    s6.add_pwr("GND", vccx - 10.16, pin_world_pos(cat, c_u7, "2")[1] - 5.08, angle=180)

    tie_pwr_pin(s6, cat, u7, "1", "GND", dx=-12.70)
    tie_pwr_pin(s6, cat, u7, "3", "GND", dy=7.62)

    # Pull-down R_LED_PD MUST sit on U7 INPUT A (pin 2, LED_DATA_3V3) so U7 CMOS input never floats at reset!
    s6.wire(ax, ay, ax - 15.24, ay)
    s6.junc(ax - 15.24, ay)
    r_lpd = s6.add_sym("R", "R_LED_PD", "100k 1%", ax - 15.24, ay + 12.70, mpn="0603WAF1003T5E", lcsc="C25803", assembly="SMT-Basic")
    s6.wire(ax - 15.24, ay, pin_world_pos(cat, r_lpd, "1")[0], pin_world_pos(cat, r_lpd, "1")[1])
    s6.wire(ax - 15.24, pin_world_pos(cat, r_lpd, "2")[1], ax - 15.24, pin_world_pos(cat, r_lpd, "2")[1] + 5.08)
    s6.add_pwr("GND", ax - 15.24, pin_world_pos(cat, r_lpd, "2")[1] + 5.08)
    s6.wire(ax - 15.24, ay, ax - 27.94, ay)
    s6.hlabel("LED_DATA_3V3", "input", ax - 27.94, ay, 180)

    r_lser = s6.add_sym("R", "R_LED_SER", "330R 1%", yx + 15.24, yy, angle=90, mpn="0603WAF3300T5E", lcsc="C23138", assembly="SMT-Basic")
    s6.wire(yx, yy, pin_world_pos(cat, r_lser, "1")[0], pin_world_pos(cat, r_lser, "1")[1])

    j_led = s6.add_sym("Conn_01x03", "J_LED", "WS2812B 2.54mm", yx + 48.26, yy,
                       mpn="HDR_1x03_2.54", lcsc="", assembly="MANUAL-THT",
                       notes="24x WS2812B external ring. Firmware limit <=60-70% white for <1A")
    jl1x, jl1y = pin_world_pos(cat, j_led, "1")
    jl2x, jl2y = pin_world_pos(cat, j_led, "2")
    jl3x, jl3y = pin_world_pos(cat, j_led, "3")
    s6.wire(pin_world_pos(cat, r_lser, "2")[0], pin_world_pos(cat, r_lser, "2")[1], jl2x, jl2y)

    # +5V_BACKUP & bulk cap C_LED1 (220uF THT manual) + C_LED2 (100nF) at J_LED.1
    c_l1 = s6.add_sym("C_Pol", "C_LED1", "220uF 16V (THT)", jl1x - 15.24, jl1y - 12.70, angle=180, mpn="220uF_16V_RADIAL", lcsc="", assembly="MANUAL-THT")
    c_l2 = s6.add_sym("C", "C_LED2", "100nF 16V", jl1x - 7.62, jl1y - 12.70, angle=180, mpn="CL10B104KO8NNNC", lcsc="C14663", assembly="SMT-Basic")
    s6.wire(jl1x, jl1y, jl1x - 7.62, jl1y)
    s6.junc(jl1x - 7.62, jl1y)
    s6.wire(jl1x - 7.62, jl1y, jl1x - 15.24, jl1y)
    s6.junc(jl1x - 15.24, jl1y)
    s6.wire(jl1x - 15.24, jl1y, jl1x - 25.40, jl1y)
    s6.add_pwr("+5V_IP5306", jl1x - 25.40, jl1y)
    for cc in [c_l1, c_l2]:
        s6.wire(pin_world_pos(cat, cc, "1")[0], pin_world_pos(cat, cc, "1")[1], pin_world_pos(cat, cc, "1")[0], jl1y)
        s6.wire(pin_world_pos(cat, cc, "2")[0], pin_world_pos(cat, cc, "2")[1], pin_world_pos(cat, cc, "2")[0], pin_world_pos(cat, cc, "2")[1] - 5.08)
        s6.add_pwr("GND", pin_world_pos(cat, cc, "2")[0], pin_world_pos(cat, cc, "2")[1] - 5.08, angle=180)
    tie_pwr_pin(s6, cat, j_led, "3", "GND", dx=-7.62, dy=5.08)

    # Section B: Existing Active-LOW Buzzer Module (3-pin 2.54mm: VCC=+3V3_MCU, I/O=GPIO17, GND)
    j_buz = s6.add_sym("Conn_01x03", "J_BUZZER", "ACTIVE-LOW BUZZER", 139.70, 152.40,
                       mpn="OWNER_ACTIVE_LOW_BUZZER", lcsc="", assembly="MANUAL-OWNED",
                       notes="Already owned! +3V3_MCU + 10k PU preserves HIGH idle w/ zero backfeed")
    tie_pwr_pin(s6, cat, j_buz, "1", "+3V3_MCU", dx=-10.16, dy=-10.16)
    tie_pwr_pin(s6, cat, j_buz, "3", "GND", dx=-10.16, dy=10.16)
    b_iox, b_ioy = pin_world_pos(cat, j_buz, "2")
    r_bser = s6.add_sym("R", "R_BUZ_SER", "100R 1%", b_iox - 33.02, b_ioy, angle=90, mpn="0603WAF1000T5E", lcsc="C22775", assembly="SMT-Basic")
    r_bpu = s6.add_sym("R", "R_BUZ_PU", "10k 1%", b_iox - 20.32, b_ioy - 12.70, mpn="0603WAF1002T5E", lcsc="C25804", assembly="SMT-Basic")
    s6.wire(b_iox, b_ioy, b_iox - 20.32, b_ioy)
    s6.junc(b_iox - 20.32, b_ioy)
    s6.wire(b_iox - 20.32, b_ioy, pin_world_pos(cat, r_bpu, "2")[0], pin_world_pos(cat, r_bpu, "2")[1])
    s6.wire(pin_world_pos(cat, r_bpu, "1")[0], pin_world_pos(cat, r_bpu, "1")[1], b_iox - 20.32, pin_world_pos(cat, r_bpu, "1")[1] - 5.08)
    s6.add_pwr("+3V3_MCU", b_iox - 20.32, pin_world_pos(cat, r_bpu, "1")[1] - 5.08)
    s6.wire(b_iox - 20.32, b_ioy, pin_world_pos(cat, r_bser, "2")[0], pin_world_pos(cat, r_bser, "2")[1])
    wire_to_label(s6, cat, r_bser, "1", "BUZZER_PWM", "hlabel", "input", stub=12.70, side="left")

    # Section C: MAX98357A Ready-Made Module [PROVISIONAL - NOT FINAL]
    mod_aud = s6.add_sym("MOD_MAX98357A_PROV", "MOD_AUDIO", "MAX98357A [PROVISIONAL]", 304.80, 121.92,
                         mpn="MAX98357A_BREAKOUT", lcsc="", assembly="MANUAL-MODULE",
                         notes="[PROVISIONAL - NOT FINAL] 4-ohm 3W speaker connects directly to module terminals")
    a_vx, a_vy = pin_world_pos(cat, mod_aud, "1")
    c_a1 = s6.add_sym("C_Pol", "C_AUD1", "220uF 16V (THT)", a_vx - 15.24, a_vy - 12.70, angle=180, mpn="220uF_16V_RADIAL", lcsc="", assembly="MANUAL-THT")
    c_a2 = s6.add_sym("C", "C_AUD2", "10uF 16V", a_vx - 25.40, a_vy - 12.70, angle=180, footprint="Capacitor_SMD:C_0805_2012Metric", mpn="CL21A106KOQNNNE", lcsc="C15850", assembly="SMT-Basic")
    c_a3 = s6.add_sym("C", "C_AUD3", "100nF 16V", a_vx - 35.56, a_vy - 12.70, angle=180, mpn="CL10B104KO8NNNC", lcsc="C14663", assembly="SMT-Basic")
    for xa, xb in [(a_vx, a_vx - 15.24), (a_vx - 15.24, a_vx - 25.40), (a_vx - 25.40, a_vx - 35.56), (a_vx - 35.56, a_vx - 45.72)]:
        s6.wire(xa, a_vy, xb, a_vy)
    for cc in [c_a1, c_a2, c_a3]:
        s6.junc(pin_world_pos(cat, cc, "1")[0], a_vy)
        s6.wire(pin_world_pos(cat, cc, "1")[0], a_vy, pin_world_pos(cat, cc, "1")[0], pin_world_pos(cat, cc, "1")[1])
        s6.wire(pin_world_pos(cat, cc, "2")[0], pin_world_pos(cat, cc, "2")[1], pin_world_pos(cat, cc, "2")[0], pin_world_pos(cat, cc, "2")[1] - 5.08)
        s6.add_pwr("GND", pin_world_pos(cat, cc, "2")[0], pin_world_pos(cat, cc, "2")[1] - 5.08, angle=180)
    s6.add_pwr("+5V_IP5306", a_vx - 45.72, a_vy)

    tie_pwr_pin(s6, cat, mod_aud, "2", "GND", dx=-10.16)

    # SD_MODE (pin 3): route straight LEFT to sdx - 55.88 (well clear of VIN caps ending at -45.72!)
    sdx, sdy = pin_world_pos(cat, mod_aud, "3")
    sd_tap_x = snap(sdx - 55.88)
    s6.wire(sdx, sdy, sd_tap_x, sdy)
    s6.junc(sd_tap_x, sdy)
    r_apd = s6.add_sym("R", "R_AMP_PD", "100k 1%", sd_tap_x, sdy + 10.16, mpn="0603WAF1003T5E", lcsc="C25803", assembly="SMT-Basic")
    s6.wire(sd_tap_x, sdy, pin_world_pos(cat, r_apd, "1")[0], pin_world_pos(cat, r_apd, "1")[1])
    s6.wire(pin_world_pos(cat, r_apd, "2")[0], pin_world_pos(cat, r_apd, "2")[1], sd_tap_x, pin_world_pos(cat, r_apd, "2")[1] + 5.08)
    s6.add_pwr("GND", sd_tap_x, pin_world_pos(cat, r_apd, "2")[1] + 5.08)
    s6.wire(sd_tap_x, sdy, sd_tap_x - 15.24, sdy)
    s6.hlabel("I2S_AMP_EN", "input", sd_tap_x - 15.24, sdy, 180)

    # GAIN (pin 4): SolderJumper_3_Open JP_AUD_GAIN (all open = 9dB default, 1-2=+5V = 6dB, 2-3=GND = 12dB)
    gx, gy = pin_world_pos(cat, mod_aud, "4")
    j_gain = s6.add_sym("SolderJumper_3_Open", "JP_AUD_GAIN", "GAIN 9dB OPEN", gx - 25.40, gy + 45.72, angle=180,
                        assembly="EXCLUDE-BOM",
                        notes="Copper solder jumper: all open=9dB, 1-2(+5V)=6dB, 2-3(GND)=12dB")
    jg2x, jg2y = pin_world_pos(cat, j_gain, "2")
    s6.wire_pts((gx, gy), (gx - 7.62, gy), (gx - 7.62, jg2y), (jg2x, jg2y))
    tie_pwr_pin(s6, cat, j_gain, "1", "+5V_IP5306", dx=10.16, dy=10.16)
    tie_pwr_pin(s6, cat, j_gain, "3", "GND", dx=10.16, dy=-10.16)

    # Fan I2S signals (5=DIN, 6=BCLK, 7=LRC) cleanly down/left well clear of J_AUD_GAIN & R_AMP_PD
    for idx, (pnum, lname) in enumerate([("5", "I2S_DOUT"), ("6", "I2S_BCLK"), ("7", "I2S_LRCLK")]):
        px, py = pin_world_pos(cat, mod_aud, pnum)
        turn_x = snap(px - 22.86 + idx * 5.08)
        dest_y = snap(py + 12.70 + idx * 7.62)
        dest_x = snap(px - 71.12)
        s6.wire_pts((px, py), (turn_x, py), (turn_x, dest_y), (dest_x, dest_y))
        s6.hlabel(lname, "input", dest_x, dest_y, 180)

    s6.note(
        "REV 2.1 LED / BUZZER / AUDIO NOTES:\n"
        "1. WS2812B Strip (J_LED): R_LED_PD (100k) pulls U7 INPUT A (pin 2) LOW during MCU reset -> U7 drives 0V cleanly!\n"
        "2. Active-LOW Buzzer (J_BUZZER, Already Owned): Powered at +3V3_MCU w/ 10k pull-up R_BUZ_PU.\n"
        "   Matches deskflow_s3.ino HIGH idle, prevents 5V PNP backfeed, eliminates boot/reset chirps!\n"
        "3. MAX98357A [PROVISIONAL]: JP_AUD_GAIN solder jumper (open=9dB); 4-ohm 3W speaker connects directly to module.",
        22.86, 223.52, size=1.70,
    )
    sheets.append(s6)

    # =========================================================================
    # SHEET 07: 07_MODULES_EXP.kicad_sch — ST7789 TFT, MicroSD [Prov], 3x TTP223 [Prov], Exp
    # =========================================================================
    s7 = Sheet("07_MODULES_EXP.kicad_sch", "07 - ST7789 TFT, MicroSD [Prov], 3x TTP223 [Prov] & Expansion", "A3")

    # Section A: ST7789 TFT (J_TFT 8-pin 2.54mm Female Header, ALREADY OWNED)
    j_tft = s7.add_sym("Conn_01x08", "J_TFT", "ST7789 240x320 TFT", 91.44, 71.12,
                       footprint="Connector_PinSocket_2.54mm:PinSocket_1x08_P2.54mm_Vertical",
                       mpn="OWNER_ST7789_240x320", lcsc="", assembly="MANUAL-OWNED",
                       notes="Already owned ST7789! Female 2.54mm receptacle")
    tie_pwr_pin(s7, cat, j_tft, "1", "GND", dx=-12.70, dy=-2.54)

    # JP_TFT_VCC selector (+3V3_PERIPH default 1-2 vs +5V_BACKUP 2-3)
    tvx, tvy = pin_world_pos(cat, j_tft, "2")
    jp_tft = s7.add_sym("SolderJumper_3_Bridged12", "JP_TFT_VCC", "TFT_VCC SEL", tvx - 30.48, tvy - 20.32, angle=180,
                        assembly="EXCLUDE-BOM", notes="Default 1-2 (+3V3_PERIPH) or cut & bridge 2-3 (+5V_BACKUP)")
    # At angle=180: Pin 2 is LEFT (x-5.08), Pins 1 & 3 are RIGHT
    jp2x, jp2y = pin_world_pos(cat, jp_tft, "2")
    tft_vcc_node_x = snap(tvx - 15.24)
    s7.wire_pts((tvx, tvy), (tft_vcc_node_x, tvy), (tft_vcc_node_x, jp2y), (jp2x, jp2y))
    tie_pwr_pin(s7, cat, jp_tft, "1", "+3V3_PERIPH", dx=7.62)
    tie_pwr_pin(s7, cat, jp_tft, "3", "+5V_BACKUP", dx=7.62)

    c_t1 = s7.add_sym("C", "C_TFT1", "10uF 16V", tft_vcc_node_x, tvy + 27.94, footprint="Capacitor_SMD:C_0805_2012Metric", mpn="CL21A106KOQNNNE", lcsc="C15850", assembly="SMT-Basic")
    #Wait check clearance vs SPI pins on left of J_TFT! Put C_TFT1/2 UP above tvx instead!
    s7.instances.pop()
    c_t1 = s7.add_sym("C", "C_TFT1", "10uF 16V", tft_vcc_node_x - 2.54, tvy - 10.16, angle=180, footprint="Capacitor_SMD:C_0805_2012Metric", mpn="CL21A106KOQNNNE", lcsc="C15850", assembly="SMT-Basic")
    c_t2 = s7.add_sym("C", "C_TFT2", "100nF 16V", tft_vcc_node_x - 10.16, tvy - 10.16, angle=180, mpn="CL10B104KO8NNNC", lcsc="C14663", assembly="SMT-Basic")
    # Put C_TFT1/2 cleanly on the wire between tft_vcc_node_x and tvx! Let's redo JP_TFT_VCC slightly further left (tvx - 50.80)
    s7.instances.pop(); s7.instances.pop(); s7.instances.pop()  # remove C_t2, C_t1, jp_tft? Wait: tie_pwr_pin added +3V3_PERIPH & +5V_BACKUP after jp_tft!
    # Cleanest: keep code structured cleanly without pops by calculating coordinates directly!
    s7.instances = [j_tft]  # reset s7 safely before clean placement
    s7.wires = []
    s7.junctions = []
    s7.labels = []
    # Route J_TFT.1 (GND) cleanly UP and RIGHT above J_TFT box so it never crosses JP_TFT_VCC bus!
    tgx, tgy = pin_world_pos(cat, j_tft, "1")
    s7.wire_pts((tgx, tgy), (tgx, tgy - 10.16), (tgx + 15.24, tgy - 10.16))
    s7.add_pwr("GND", tgx + 15.24, tgy - 10.16)

    # Place JP_TFT_VCC well to the LEFT of J_TFT.2
    jp_tft = s7.add_sym("SolderJumper_3_Bridged12", "JP_TFT_VCC", "1-2:+3V3_P / 2-3:+5V_IP", tvx - 53.34, tvy - 15.24,
                        assembly="EXCLUDE-BOM", notes="1-2: +3V3_PERIPH [DEFAULT] | 2-3: +5V_IP5306")
    tie_pwr_pin(s7, cat, jp_tft, "1", "+3V3_PERIPH", dx=-17.78)
    tie_pwr_pin(s7, cat, jp_tft, "3", "+5V_IP5306", dx=-17.78)
    jp_tx, jp_ty = pin_world_pos(cat, jp_tft, "2")

    # Wire from jp_tx -> horizontal bus at jp_ty -> down at tvx - 10.16 to tvx, tvy, with C_TFT1/2 + Q_BLK_P!
    c_t1 = s7.add_sym("C", "C_TFT1", "10uF 16V", tvx - 33.02, jp_ty - 10.16, angle=180, footprint="Capacitor_SMD:C_0805_2012Metric", mpn="CL21A106KOQNNNE", lcsc="C15850", assembly="SMT-Basic")
    c_t2 = s7.add_sym("C", "C_TFT2", "100nF 16V", tvx - 20.32, jp_ty - 10.16, angle=180, mpn="CL10B104KO8NNNC", lcsc="C14663", assembly="SMT-Basic")
    for xa, xb in [(jp_tx, tvx - 33.02), (tvx - 33.02, tvx - 20.32), (tvx - 20.32, tvx - 10.16)]:
        s7.wire(xa, jp_ty, xb, jp_ty)
    for cc in [c_t1, c_t2]:
        s7.junc(pin_world_pos(cat, cc, "1")[0], jp_ty)
        s7.wire(pin_world_pos(cat, cc, "1")[0], jp_ty, pin_world_pos(cat, cc, "1")[0], pin_world_pos(cat, cc, "1")[1])
        s7.wire(pin_world_pos(cat, cc, "2")[0], pin_world_pos(cat, cc, "2")[1], pin_world_pos(cat, cc, "2")[0], pin_world_pos(cat, cc, "2")[1] - 5.08)
        s7.add_pwr("GND", pin_world_pos(cat, cc, "2")[0], pin_world_pos(cat, cc, "2")[1] - 5.08, angle=180)
    s7.wire_pts((tvx - 10.16, jp_ty), (tvx - 10.16, tvy), (tvx, tvy))
    s7.junc(tvx - 10.16, jp_ty)
    # Give TFT_VCC a clean rail branch up for High-Side Backlight MOSFET Q_BLK_P!
    s7.wire(tvx - 10.16, jp_ty, tvx + 25.40, jp_ty)

    # SPI signals on J_TFT (3=SCK, 4=MOSI, 5=RST, 6=DC, 7=CS)
    for pnum, lname in [("3", "SPI_SCK"), ("4", "SPI_MOSI"), ("5", "TFT_RST"), ("6", "TFT_DC"), ("7", "TFT_CS")]:
        px, py = pin_world_pos(cat, j_tft, pnum)
        s7.wire(px, py, px - 20.32, py)
        s7.hlabel(lname, "input", px - 20.32, py, 180)

    # High-Side Active-HIGH Backlight Driver (Q_BLK_N AO3400A + Q_BLK_P AO3401A) wired cleanly
    # TFT_BLK (GPIO2) -> R_BLK_SER (100R) -> Gate Q_BLK_N (+ 100k R_BLK_PD to GND)
    # Q_BLK_N Drain -> Q_BLK_P Gate (+ 10k R_BLK_PU to TFT_VCC); Q_BLK_P Source = TFT_VCC; Drain = J_TFT.8 (BLK)
    blx, bly = pin_world_pos(cat, j_tft, "8")
    q_bp = s7.add_sym("AO3401A", "Q_BLK_P", "AO3401A", tvx + 30.48, jp_ty + 15.24, angle=180, mpn="AO3401A", lcsc="C15127", assembly="SMT-Basic")
    # Q_BLK_P angle=180: Pin 2(S)=(0,+5.08) [TOP], Pin 3(D)=(0,-5.08) [BOTTOM]? Check xform(px,py)=(-px, py):
    # Wait: base S=(0,-5.08) -> a=180: (-px, py) = (0, -5.08) which in screen space is UP (inst.y - 5.08)!
    # Check pin_world_pos for AO3401A a=180:
    # Base: G=(-5.08,0), S=(0,-5.08), D=(0,+5.08). a=180 -> (-px, py):
    #   S -> (x, y - 5.08) [TOP]! D -> (x, y + 5.08) [BOTTOM]! G -> (x + 5.08, y) [RIGHT]!
    s7.wire_pts((tvx + 25.40, jp_ty), (pin_world_pos(cat, q_bp, "2")[0], jp_ty), pin_world_pos(cat, q_bp, "2"))
    s7.junc(pin_world_pos(cat, q_bp, "2")[0], jp_ty)
    # Connect Drain (bottom) to J_TFT.8 (BLK)
    qpdx, qpdy = pin_world_pos(cat, q_bp, "3")
    s7.wire_pts((qpdx, qpdy), (qpdx - 10.16, qpdy), (qpdx - 10.16, bly), (blx, bly))
    # Pull-up R_BLK_PU (10k) from Q_BLK_P.S (TFT_VCC) to Q_BLK_P.G
    qpgx, qpgy = pin_world_pos(cat, q_bp, "1")
    r_bpu = s7.add_sym("R", "R_BLK_PU", "10k 1%", qpgx + 7.62, jp_ty + 7.62, mpn="0603WAF1002T5E", lcsc="C25804", assembly="SMT-Basic")
    s7.wire(tvx + 25.40, jp_ty, qpgx + 7.62, jp_ty)
    s7.wire(qpgx + 7.62, jp_ty, pin_world_pos(cat, r_bpu, "1")[0], pin_world_pos(cat, r_bpu, "1")[1])
    s7.wire(pin_world_pos(cat, r_bpu, "2")[0], pin_world_pos(cat, r_bpu, "2")[1], qpgx + 7.62, qpgy)
    s7.wire(qpgx, qpgy, qpgx + 7.62, qpgy)
    s7.junc(qpgx + 7.62, qpgy)

    # Low-side N-MOS Q_BLK_N directly below qpgx + 7.62
    q_bn = s7.add_sym("AO3400A", "Q_BLK_N", "AO3400A", qpgx + 7.62, qpgy + 20.32, mpn="AO3400A", lcsc="C20917", assembly="SMT-Basic")
    s7.wire(qpgx + 7.62, qpgy, pin_world_pos(cat, q_bn, "3")[0], pin_world_pos(cat, q_bn, "3")[1])
    tie_pwr_pin(s7, cat, q_bn, "2", "GND", dy=5.08)
    qngx, qngy = pin_world_pos(cat, q_bn, "1")
    r_bpd = s7.add_sym("R", "R_BLK_PD", "100k 1%", qngx - 5.08, qngy + 10.16, mpn="0603WAF1003T5E", lcsc="C25803", assembly="SMT-Basic")
    r_bser2 = s7.add_sym("R", "R_BLK_SER", "100R 1%", qngx - 15.24, qngy, angle=90, mpn="0603WAF1000T5E", lcsc="C22775", assembly="SMT-Basic")
    s7.wire(qngx, qngy, qngx - 5.08, qngy)
    s7.junc(qngx - 5.08, qngy)
    s7.wire(qngx - 5.08, qngy, pin_world_pos(cat, r_bpd, "1")[0], pin_world_pos(cat, r_bpd, "1")[1])
    s7.wire(qngx - 5.08, pin_world_pos(cat, r_bpd, "2")[1], qngx - 5.08, pin_world_pos(cat, r_bpd, "2")[1] + 5.08)
    s7.add_pwr("GND", qngx - 5.08, pin_world_pos(cat, r_bpd, "2")[1] + 5.08)
    s7.wire(qngx - 5.08, qngy, pin_world_pos(cat, r_bser2, "2")[0], pin_world_pos(cat, r_bser2, "2")[1])
    wire_to_label(s7, cat, r_bser2, "1", "TFT_BLK", "hlabel", "input", stub=10.16, side="left")

    # Section B: MicroSD Ready-Made Module [PROVISIONAL - NOT FINAL] (Middle Column)
    mod_sd = s7.add_sym("MOD_MICROSD_PROV", "MOD_SD", "MICROSD_SPI [PROVISIONAL]", 254.00, 71.12,
                        mpn="CATALEX_OR_3V3_MICROSD_MOD", lcsc="", assembly="MANUAL-MODULE",
                        notes="[PROVISIONAL - NOT FINAL] VERIFY VCC voltage (5V LDO vs 3.3V bare) via JP_SD_VCC!")
    # Pull-ups (10k) on SD_CS (pin 1) & SPI_MISO (pin 4)
    sd_csx, sd_csy = pin_world_pos(cat, mod_sd, "1")
    r_sdcs = s7.add_sym("R", "R_SD_CS_PU", "10k 1%", sd_csx - 10.16, sd_csy - 10.16, mpn="0603WAF1002T5E", lcsc="C25804", assembly="SMT-Basic")
    s7.wire(sd_csx, sd_csy, sd_csx - 10.16, sd_csy)
    s7.junc(sd_csx - 10.16, sd_csy)
    s7.wire(sd_csx - 10.16, sd_csy, pin_world_pos(cat, r_sdcs, "2")[0], pin_world_pos(cat, r_sdcs, "2")[1])
    s7.wire(sd_csx - 10.16, pin_world_pos(cat, r_sdcs, "1")[1], sd_csx - 10.16, pin_world_pos(cat, r_sdcs, "1")[1] - 5.08)
    s7.add_pwr("+3V3_PERIPH", sd_csx - 10.16, pin_world_pos(cat, r_sdcs, "1")[1] - 5.08)
    s7.wire(sd_csx - 10.16, sd_csy, sd_csx - 22.86, sd_csy)
    s7.hlabel("SD_CS", "input", sd_csx - 22.86, sd_csy, 180)

    wire_to_label(s7, cat, mod_sd, "2", "SPI_SCK", "hlabel", "input", stub=22.86, side="left")
    wire_to_label(s7, cat, mod_sd, "3", "SPI_MOSI", "hlabel", "input", stub=22.86, side="left")

    sd_mx, sd_my = pin_world_pos(cat, mod_sd, "4")
    r_sdm = s7.add_sym("R", "R_SD_MISO_PU", "10k 1%", sd_mx - 10.16, sd_my + 10.16, mpn="0603WAF1002T5E", lcsc="C25804", assembly="SMT-Basic")
    # wait make sure r_sdm doesn't cross pin 5 (VCC) which is only 2.54mm below pin 4! Route left 22.86mm FIRST, then place R_SD_MISO_PU safely at x = sd_mx - 22.86? No, pin 5 is below pin 4!
    # So go DOWN? No, pin 5 and pin 6 are at y+2.54 and y+5.08. Go LEFT 35.56mm first, put PU up or down? Wait UP has R_SD_CS_PU at -10.16; go LEFT 17.78 -> hlabel, and tie PU cleanly via local or put R_SD_MISO_PU at sd_mx - 30.48, sd_my - 17.78? No, it's better to place R_SD_MISO_PU UP at y - 15.24 only if clear, OR put JP_SD_VCC left-down and route MISO out past SPI labels!
    s7.instances.pop()
    s7.wire(sd_mx, sd_my, sd_mx - 35.56, sd_my)
    s7.junc(sd_mx - 22.86, sd_my)
    # Actually place R_SD_MISO_PU UP only by using a horizontal detour? Better: go left 35.56mm (clear of SPI pins 2,3 at -22.86), then R_SD_MISO_PU DOWN at sd_mx - 35.56 + ... wait VCC (pin 5) is routed down/left too. Let's inspect spacing: pins 1..6 are only 12.7mm tall total! Placing pull-ups cleanly on the LEFT column with staggered X offsets works cleanly:
    s7.wires.pop()
    s7.junctions.pop()
    s7.wire(sd_mx, sd_my, sd_mx - 48.26, sd_my)
    s7.hlabel("SPI_MISO", "output", sd_mx - 48.26, sd_my, 180)
    r_sdm = s7.add_sym("R", "R_SD_MISO_PU", "10k 1%", sd_mx - 38.10, sd_my + 22.86, mpn="0603WAF1002T5E", lcsc="C25804", assembly="SMT-Basic")
    s7.junc(sd_mx - 38.10, sd_my)
    s7.wire(sd_mx - 38.10, sd_my, pin_world_pos(cat, r_sdm, "1")[0], pin_world_pos(cat, r_sdm, "1")[1])
    # Wait: R_SD_MISO_PU.1 connected to MISO, R_SD_MISO_PU.2 connected to +3V3_PERIPH? Pull-up can be placed ABOVE or BELOW as long as pin 2 goes to +3V3_PERIPH — or keep standard PU UP by putting R_SD_MISO_PU at y = sd_my + 22.86 inverted (angle=180 -> Pin 2 TOP, Pin 1 BOTTOM)! Wait:
    # Let's check R angle=180: Pin 1=(0,-3.81 screen-down), Pin 2=(0,+3.81 screen-up -> actually xform(0,-3.81)=(0,-3.81)? Wait xform(px,py) at angle=180 = (-px, py) -> Pin1(0,3.81) -> (0, +3.81) BOTTOM, Pin2(0,-3.81) -> (0, -3.81) TOP!).
    # Wait let's put JP_SD_VCC comfortably BELOW at y + 40.64, and place +3V3_PERIPH cleanly below R_SD_MISO_PU!
    s7.wire(pin_world_pos(cat, r_sdm, "2")[0], pin_world_pos(cat, r_sdm, "2")[1], sd_mx - 38.10, pin_world_pos(cat, r_sdm, "2")[1] + 5.08)
    s7.add_pwr("+3V3_PERIPH", sd_mx - 38.10, pin_world_pos(cat, r_sdm, "2")[1] + 5.08)

    # Pin 5 (VCC) -> JP_SD_VCC (1-2: +3V3_PERIPH [DEFAULT backed-up 3.3V bare SD], 2-3: +5V_IP5306 [Catalex 5V])
    sd_vx, sd_vy = pin_world_pos(cat, mod_sd, "5")
    jp_sd = s7.add_sym("SolderJumper_3_Bridged12", "JP_SD_VCC", "1-2:+3V3_P / 2-3:+5V_IP", sd_vx - 25.40, sd_vy + 35.56,
                       assembly="EXCLUDE-BOM", notes="1-2:+3V3_PERIPH [DEFAULT 3.3V SD backed-up!] | 2-3:+5V_IP5306 [Catalex LDO]")
    tie_pwr_pin(s7, cat, jp_sd, "1", "+3V3_PERIPH", dx=-17.78)
    tie_pwr_pin(s7, cat, jp_sd, "3", "+5V_IP5306", dx=-17.78)
    jpsd2x, jpsd2y = pin_world_pos(cat, jp_sd, "2")
    s7.wire_pts((sd_vx, sd_vy), (sd_vx - 7.62, sd_vy), (sd_vx - 7.62, jpsd2y), (jpsd2x, jpsd2y))
    c_sd1 = s7.add_sym("C", "C_SD1", "10uF 16V", sd_vx - 7.62, jpsd2y + 12.70, footprint="Capacitor_SMD:C_0805_2012Metric", mpn="CL21A106KOQNNNE", lcsc="C15850", assembly="SMT-Basic")
    s7.junc(sd_vx - 7.62, jpsd2y)
    s7.wire(sd_vx - 7.62, jpsd2y, pin_world_pos(cat, c_sd1, "1")[0], pin_world_pos(cat, c_sd1, "1")[1])
    s7.wire(pin_world_pos(cat, c_sd1, "2")[0], pin_world_pos(cat, c_sd1, "2")[1], sd_vx - 7.62, pin_world_pos(cat, c_sd1, "2")[1] + 5.08)
    s7.add_pwr("GND", sd_vx - 7.62, pin_world_pos(cat, c_sd1, "2")[1] + 5.08)
    tie_pwr_pin(s7, cat, mod_sd, "6", "GND", dx=-2.54, dy=7.62)

    # Section C: 3x Ready-Made TTP223 Modules [PROVISIONAL - NOT FINAL] (Right Column, well spaced vertically!)
    for idx, (ref, sig, y_pos) in enumerate([
        ("MOD_TTP_PLAY", "TOUCH_PLAY", 45.72),
        ("MOD_TTP_NEXT", "TOUCH_NEXT", 91.44),
        ("MOD_TTP_PREV", "TOUCH_PREV", 137.16),
    ], start=1):
        mt = s7.add_sym("MOD_TTP223_PROV", ref, f"TTP223_{sig[6:]} [PROV]", 355.60, y_pos,
                        mpn="TTP223_BLUE_OR_RED_MOD", lcsc="", assembly="MANUAL-MODULE",
                        notes="[PROVISIONAL - NOT FINAL] A=0, B=0 momentary HIGH w/ 100k PD")
        tie_pwr_pin(s7, cat, mt, "1", "+3V3_MCU", dx=-12.70, dy=-5.08)
        tie_pwr_pin(s7, cat, mt, "3", "GND", dx=-12.70, dy=5.08)
        iox, ioy = pin_world_pos(cat, mt, "2")
        r_pd = s7.add_sym("R", f"R_T{idx}", "100k 1%", iox - 25.40, ioy + 10.16, mpn="0603WAF1003T5E", lcsc="C25803", assembly="SMT-Basic")
        s7.wire(iox, ioy, iox - 25.40, ioy)
        s7.junc(iox - 25.40, ioy)
        s7.wire(iox - 25.40, ioy, pin_world_pos(cat, r_pd, "1")[0], pin_world_pos(cat, r_pd, "1")[1])
        s7.wire(iox - 25.40, pin_world_pos(cat, r_pd, "2")[1], iox - 25.40, pin_world_pos(cat, r_pd, "2")[1] + 5.08)
        s7.add_pwr("GND", iox - 25.40, pin_world_pos(cat, r_pd, "2")[1] + 5.08)
        s7.wire(iox - 25.40, ioy, iox - 38.10, ioy)
        s7.hlabel(sig, "output", iox - 38.10, ioy, 180)

    # Section D: Optional I2C / TOUCH_INT Expansion (J_EXP 5-pin) + UART0 Debug (J_UART 4-pin)
    j_exp = s7.add_sym("Conn_01x05", "J_EXP", "I2C / TOUCH_INT EXP", 254.00, 198.12,
                       mpn="HDR_1x05_2.54", lcsc="", assembly="MANUAL-THT",
                       notes="2.54mm Expansion header (I2C w/ optional PU pads)")
    tie_pwr_pin(s7, cat, j_exp, "1", "+3V3_PERIPH", dx=-12.70, dy=-7.62)
    tie_pwr_pin(s7, cat, j_exp, "2", "GND", dx=-27.94, dy=0.0)
    wire_to_label(s7, cat, j_exp, "3", "I2C_SDA", "hlabel", "bidirectional", stub=15.24, side="left")
    wire_to_label(s7, cat, j_exp, "4", "I2C_SCL", "hlabel", "output", stub=15.24, side="left")
    wire_to_label(s7, cat, j_exp, "5", "TOUCH_INT", "hlabel", "output", stub=15.24, side="left")

    j_uart = s7.add_sym("Conn_01x04", "J_UART", "UART0 DEBUG", 355.60, 198.12,
                        mpn="HDR_1x04_2.54", lcsc="", assembly="MANUAL-THT",
                        notes="3.3V UART0 Debug Console (IO43 TX / IO44 RX)")
    tie_pwr_pin(s7, cat, j_uart, "1", "+3V3_MCU", dx=-12.70, dy=-7.62)
    tie_pwr_pin(s7, cat, j_uart, "2", "GND", dx=-27.94, dy=0.0)
    wire_to_label(s7, cat, j_uart, "3", "UART0_TX", "hlabel", "input", stub=15.24, side="left")
    wire_to_label(s7, cat, j_uart, "4", "UART0_RX", "hlabel", "output", stub=15.24, side="left")

    s7.note(
        "REV 2.1 PERIPHERAL MODULES & EXPANSION NOTES:\n"
        "1. ST7789 (J_TFT, Already Owned): JP_TFT_VCC selects +3V3_PERIPH [Default] or +5V_IP5306.\n"
        "   Q_BLK_N + Q_BLK_P provide Active-HIGH 3.3V->TFT_VCC PWM backlight switching (GPIO2 HIGH = ON).\n"
        "2. MicroSD [PROVISIONAL]: JP_SD_VCC 1-2=+3V3_PERIPH [Default 3.3V SD, stays alive in backup] or 2-3=+5V_IP5306.\n"
        "3. 3x TTP223 [PROVISIONAL]: Active-HIGH momentary (A=0, B=0) + 100k pull-downs (matches REV2_1=1!).\n"
        "4. JP_* SolderJumpers are copper-only PCB pads (EXCLUDE-BOM).",
        22.86, 223.52, size=1.70,
    )
    sheets.append(s7)

    # =========================================================================
    # ROOT SHEET: deskflow-controller.kicad_sch (matches ALL child hlabels 1:1!)
    # =========================================================================
    root = Sheet("deskflow-controller.kicad_sch", "00 - DeskFlow Controller Rev 2.1 Module-First Top Hierarchy", "A3")
    root.note(
        "DESKFLOW CONTROLLER REV 2.1 — MODULE-FIRST HIERARCHICAL TOP SHEET\n"
        "Explicit Power Rails: +5V_USB -> VBAT_CONN -> VBAT_IP5306 -> +5V_IP5306 -> [1S2P V_SCAP <=2.88V -> TPS61023 +3V3_SCAP] & [+3V3_BUCK] -> TPS2116 -> +3V3_MCU & +3V3_PERIPH\n"
        "Provisional Modules Marked [PROVISIONAL - NOT FINAL]: MOD_IP5306, MOD_BUCK1, MOD_BUCK2, MOD_AUDIO, MOD_SD, 3x MOD_TTP.\n"
        "WARNING: PCB LAYOUT / GERBERS / CPL NOT UPDATED PENDING OWNER APPROVAL OF REV 2.1 SCHEMATIC & MODULE FOOTPRINTS.",
        22.86, 20.32, size=1.80,
    )

    # Gather every child's hierarchical labels so root sheet pins are guaranteed 1:1
    # Place 7 clean sheet boxes in a 2-row architecture diagram
    box_specs = [
        ("01_MCU.kicad_sch", "01 - ESP32-S3-N16R8 MCU", 27.94, 43.18, 63.50, 149.86, "1"),
        ("02_USB_C.kicad_sch", "02 - USB-C & ESD", 111.76, 43.18, 53.34, 43.18, "2"),
        ("03_BATT_IP5306_PMIC.kicad_sch", "03 - Batt Guard & IP5306 [PROV]", 185.42, 43.18, 60.96, 43.18, "3"),
        ("04_SUPERCAP_BACKUP.kicad_sch", "04 - 1S2P (6.6F) & TPS61023 + TPS2116", 266.70, 43.18, 60.96, 43.18, "4"),
        ("05_BUCK_3V3_RAILS.kicad_sch", "05 - 3.3V Buck Slots [PROV]", 111.76, 114.30, 53.34, 43.18, "5"),
        ("06_LED_AUDIO_BUZZER.kicad_sch", "06 - LED, Buzzer & Audio [PROV]", 185.42, 114.30, 60.96, 55.88, "6"),
        ("07_MODULES_EXP.kicad_sch", "07 - TFT, SD, Touch & Exp [PROV]", 266.70, 114.30, 63.50, 86.36, "7"),
    ]

    h_by_file: Dict[str, List[Tuple[str, str]]] = {}
    for sh in sheets:
        # Deduplicate keeping shape
        seen = {}
        for lb in sh.labels:
            if lb.kind == "hierarchical_label":
                seen[lb.text] = lb.shape
        h_by_file[sh.filename] = sorted(seen.items())

    # Flip root sheet pin shape to complement child sheet direction (root pin is interface on sheet box)
    flip_shape = {"input": "output", "output": "input", "bidirectional": "bidirectional", "passive": "passive"}
    pin_pos: Dict[str, List[Tuple[str, float, float, int]]] = {}
    for fn, sname, bx, by, bw, bh, _ in box_specs:
        sb = SheetBox(sname, fn, bx, by, bw, bh)
        hls = h_by_file[fn]
        # Place pins along right or left edge evenly snapped to 2.54mm
        left_count = (len(hls) + 1) // 2 if fn == "01_MCU.kicad_sch" else len(hls)
        for idx, (pname, pshape) in enumerate(hls):
            if fn == "01_MCU.kicad_sch" and idx >= 13:
                px = snap(bx)
                py = snap(by + 7.62 + (idx - 13) * 5.08)
                pang = 180
            else:
                px = snap(bx + bw)
                py = snap(by + 7.62 + idx * 5.08)
                pang = 0
            sb.pins.append(SheetPin(pname, pshape, px, py, pang))
            pin_pos.setdefault(pname, []).append((fn, px, py, pang))
        root.sheets.append(sb)

    # Connect every matching hierarchical net on the root sheet cleanly using stub + local labels!
    for pname, locs in pin_pos.items():
        if len(locs) >= 2:
            for _, px, py, pang in locs:
                if pang == 0:
                    root.wire(px, py, snap(px + 10.16), py)
                    root.label(pname, snap(px + 10.16), py, 0)
                else:
                    root.wire(px, py, snap(px - 10.16), py)
                    root.label(pname, snap(px - 10.16), py, 180)
        else:
            # Should not happen unless an unused hlabel exists
            pass

    return [root] + sheets


# --- KiCad File Writers ---

def write_sym_lib(cat: Dict[str, SymDef]) -> None:
    os.makedirs(os.path.join(ROOT, "libs"), exist_ok=True)
    out = ['(kicad_symbol_lib (version 20231120) (generator "deskflow_rev21_sch")']
    for name, s in cat.items():
        out.append(f'  (symbol "{name}"')
        if s.is_power:
            out.append("    (power)")
        pn = " (hide yes)" if s.hide_pin_numbers else ""
        pm = " (hide yes)" if s.hide_pin_names else ""
        out.append(f'    (pin_numbers{pn}) (pin_names (offset 1.016){pm}) (in_bom yes) (on_board yes)')
        out.append(f'    (property "Reference" "{s.ref_prefix}" (at 0 2.54 0) (effects (font (size 1.27 1.27))))')
        out.append(f'    (property "Value" "{s.default_val}" (at 0 -2.54 0) (effects (font (size 1.27 1.27))))')
        out.append(f'    (property "Footprint" "{s.footprint}" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))')
        out.append(f'    (property "Datasheet" "{s.datasheet}" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))')
        out.append(f'    (property "Description" "{s.descr}" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))')
        out.append(f'    (symbol "{name}_0_1"')
        for g in s.shapes:
            if g.kind == "rect":
                (x1, y1), (x2, y2) = g.pts
                out.append(f'      (rectangle (start {x1} {y1}) (end {x2} {y2}) (stroke (width 0.254) (type default)) (fill (type {g.fill})))')
            elif g.kind == "poly":
                pts = " ".join(f"(xy {px} {py})" for px, py in g.pts)
                out.append(f'      (polyline (pts {pts}) (stroke (width 0.254) (type default)) (fill (type {g.fill})))')
            elif g.kind == "circle":
                out.append(f'      (circle (center {g.center[0]} {g.center[1]}) (radius {g.radius}) (stroke (width 0.254) (type default)) (fill (type {g.fill})))')
        out.append("    )")
        out.append(f'    (symbol "{name}_1_1"')
        for p in s.pins:
            out.append(
                f'      (pin {p.etype} {p.style} (at {p.x} {p.y} {p.angle}) (length {p.length})\n'
                f'        (name "{p.name}" (effects (font (size 1.016 1.016))))\n'
                f'        (number "{p.num}" (effects (font (size 1.016 1.016)))))'
            )
        out.append("    )")
        out.append("  )")
    out.append(")\n")
    with open(os.path.join(ROOT, "libs", "DeskFlow.kicad_sym"), "w", encoding="utf-8") as fh:
        fh.write("\n".join(out))


def write_sheet(sh: Sheet, cat: Dict[str, SymDef], root_uuid: str, sheet_uuid: str) -> None:
    is_root = sh.filename == "deskflow-controller.kicad_sch"
    page_w = 420.0
    page_h = 297.0
    out = [
        f'(kicad_sch (version 20231120) (generator "deskflow_rev21_sch")',
        f'  (uuid "{sheet_uuid}")',
        f'  (paper "{sh.page_size}")',
        f'  (title_block',
        f'    (title "{sh.title}")',
        f'    (date "2026-11-30")',
        f'    (rev "2.1-ModuleFirst")',
        f'    (company "DeskFlow Hardware Team")',
        f'  )',
        f'  (lib_symbols',
    ]
    used_syms = []
    seen_s = set()
    for inst in sh.instances:
        if inst.sym_name not in seen_s:
            seen_s.add(inst.sym_name)
            used_syms.append(inst.sym_name)
    for sname in used_syms:
        s = cat[sname]
        out.append(f'    (symbol "DeskFlow:{sname}"')
        if s.is_power:
            out.append("      (power)")
        pn = " (hide yes)" if s.hide_pin_numbers else ""
        pm = " (hide yes)" if s.hide_pin_names else ""
        out.append(f'      (pin_numbers{pn}) (pin_names (offset 1.016){pm}) (in_bom yes) (on_board yes)')
        out.append(f'      (property "Reference" "{s.ref_prefix}" (at 0 2.54 0) (effects (font (size 1.27 1.27))))')
        out.append(f'      (property "Value" "{s.default_val}" (at 0 -2.54 0) (effects (font (size 1.27 1.27))))')
        out.append(f'      (property "Footprint" "{s.footprint}" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))')
        out.append(f'      (property "Datasheet" "{s.datasheet}" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))')
        out.append(f'      (symbol "{sname}_0_1"')
        for g in s.shapes:
            if g.kind == "rect":
                (x1, y1), (x2, y2) = g.pts
                out.append(f'        (rectangle (start {x1} {y1}) (end {x2} {y2}) (stroke (width 0.254) (type default)) (fill (type {g.fill})))')
            elif g.kind == "poly":
                pts = " ".join(f"(xy {px} {py})" for px, py in g.pts)
                out.append(f'        (polyline (pts {pts}) (stroke (width 0.254) (type default)) (fill (type {g.fill})))')
            elif g.kind == "circle":
                out.append(f'        (circle (center {g.center[0]} {g.center[1]}) (radius {g.radius}) (stroke (width 0.254) (type default)) (fill (type {g.fill})))')
        out.append("      )")
        out.append(f'      (symbol "{sname}_1_1"')
        for p in s.pins:
            out.append(
                f'        (pin {p.etype} {p.style} (at {p.x} {p.y} {p.angle}) (length {p.length})\n'
                f'          (name "{p.name}" (effects (font (size 1.016 1.016))))\n'
                f'          (number "{p.num}" (effects (font (size 1.016 1.016)))))'
            )
        out.append("      )")
        out.append("    )")
    out.append("  )")

    for jx, jy in sh.junctions:
        out.append(f'  (junction (at {jx} {jy}) (diameter 0) (color 0 0 0 0) (uuid "{gid(sh.filename+":j:"+str(jx)+":"+str(jy))}"))')
    for nx, ny in sh.no_connects:
        out.append(f'  (no_connect (at {nx} {ny}) (uuid "{gid(sh.filename+":nc:"+str(nx)+":"+str(ny))}"))')
    for w in sh.wires:
        out.append(f'  (wire (pts (xy {w.x1} {w.y1}) (xy {w.x2} {w.y2})) (stroke (width 0) (type default)) (uuid "{gid(sh.filename+":w:"+str(w))}"))')
    for lb in sh.labels:
        tag = lb.kind
        extra = f' (shape {lb.shape})' if lb.kind == "hierarchical_label" else ""
        just = "right" if lb.angle == 180 else "left"
        out.append(
            f'  ({tag} "{lb.text}"{extra} (at {lb.x} {lb.y} {lb.angle}) (fields_autoplaced yes)\n'
            f'    (effects (font (size 1.27 1.27)) (justify {just}))\n'
            f'    (uuid "{gid(sh.filename+":lb:"+lb.text+":"+str(lb.x)+":"+str(lb.y))}"))'
        )
    for nt in sh.notes:
        esc = nt.text.replace('"', '\\"').replace("\n", "\\n")
        out.append(f'  (text "{esc}" (exclude_from_sim no) (at {nt.x} {nt.y} 0) (effects (font (size {nt.size} {nt.size})) (justify left top)) (uuid "{gid(sh.filename+":nt:"+str(nt.x)+":"+str(nt.y))}"))')

    inst_path = f"/{root_uuid}" if is_root else f"/{root_uuid}/{sheet_uuid}"
    for inst in sh.instances:
        sd = cat[inst.sym_name]
        fp = inst.footprint or sd.footprint
        in_bom = "no" if (sd.is_power or inst.assembly in ("EXCLUDE-BOM", "VIRTUAL")) else "yes"
        on_board = "no" if sd.is_power else "yes"
        out.append(f'  (symbol (lib_id "DeskFlow:{inst.sym_name}") (at {inst.x} {inst.y} {inst.angle}) (unit 1)')
        out.append(f'    (exclude_from_sim no) (in_bom {in_bom}) (on_board {on_board}) (dnp no)')
        out.append(f'    (uuid "{inst.uuid_str}")')
        out.append(f'    (property "Reference" "{inst.ref}" (at {inst.x + 2.54} {inst.y - 1.27} 0) (effects (font (size 1.27 1.27))))')
        out.append(f'    (property "Value" "{inst.val}" (at {inst.x + 2.54} {inst.y + 1.27} 0) (effects (font (size 1.27 1.27))))')
        out.append(f'    (property "Footprint" "{fp}" (at {inst.x} {inst.y} 0) (effects (font (size 1.27 1.27)) hide))')
        out.append(f'    (property "MPN" "{inst.mpn}" (at {inst.x} {inst.y} 0) (effects (font (size 1.27 1.27)) hide))')
        out.append(f'    (property "LCSC" "{inst.lcsc}" (at {inst.x} {inst.y} 0) (effects (font (size 1.27 1.27)) hide))')
        out.append(f'    (property "Assembly" "{inst.assembly}" (at {inst.x} {inst.y} 0) (effects (font (size 1.27 1.27)) hide))')
        for p in sd.pins:
            out.append(f'    (pin "{p.num}" (uuid "{gid(inst.uuid_str+":p:"+p.num)}"))')
        out.append(f'    (instances (project "deskflow-controller" (path "{inst_path}" (reference "{inst.ref}") (unit 1))))')
        out.append("  )")

    for sb in sh.sheets:
        su = gid(f"sheet:{sb.filename}")
        out.append(f'  (sheet (at {sb.x} {sb.y}) (size {sb.w} {sb.h}) (fields_autoplaced yes)')
        out.append(f'    (stroke (width 0.1524) (type solid)) (fill (color 245 248 255 0.6))')
        out.append(f'    (uuid "{su}")')
        out.append(f'    (property "Sheetname" "{sb.name}" (at {sb.x} {sb.y - 1.27} 0) (effects (font (size 1.6 1.6)) (justify left bottom)))')
        out.append(f'    (property "Sheetfile" "{sb.filename}" (at {sb.x} {sb.y + sb.h + 1.27} 0) (effects (font (size 1.27 1.27)) (justify left top)))')
        for sp in sb.pins:
            just = "left" if sp.angle == 180 else "right"
            out.append(f'    (pin "{sp.name}" {sp.shape} (at {sp.x} {sp.y} {sp.angle}) (effects (font (size 1.016 1.016)) (justify {just})) (uuid "{gid(su+":sp:"+sp.name)}"))')
        out.append("  )")

    out.append(f'  (sheet_instances (path "/" (page "1")))')
    out.append(")\n")
    with open(os.path.join(ROOT, sh.filename), "w", encoding="utf-8") as fh:
        fh.write("\n".join(out))


# --- Strict KiCad-Compliant Electrical Rules Check ---

def point_strictly_inside_orthogonal_wire(pt: Tuple[float, float], w: Wire) -> bool:
    px, py = pt
    x1, y1, x2, y2 = w.x1, w.y1, w.x2, w.y2
    if pt in (pt_key(x1, y1), pt_key(x2, y2)):
        return False
    if abs(y1 - y2) < 0.02 and abs(py - y1) < 0.02:
        return min(x1, x2) + 0.02 < px < max(x1, x2) - 0.02
    if abs(x1 - x2) < 0.02 and abs(px - x1) < 0.02:
        return min(y1, y2) + 0.02 < py < max(y1, y2) - 0.02
    return False


def run_strict_erc(all_sheets: List[Sheet], cat: Dict[str, SymDef]) -> Dict[str, object]:
    report: Dict[str, object] = {"errors": [], "warnings": [], "checks": {}, "bom_items": []}
    errs: List[str] = report["errors"]    # type: ignore
    warns: List[str] = report["warnings"]  # type: ignore

    # 1. Unique reference designators & mandatory footprints
    seen_refs: Dict[str, str] = {}
    bom_items: List[Tuple[str, SymInst]] = []
    for sh in all_sheets:
        for inst in sh.instances:
            if inst.ref.startswith(("#PWR", "#FLG")):
                continue
            if inst.ref in seen_refs:
                errs.append(f"Duplicate Reference {inst.ref} in {sh.filename} and {seen_refs[inst.ref]}")
            seen_refs[inst.ref] = sh.filename
            bom_items.append((sh.filename, inst))
            fp = inst.footprint or cat[inst.sym_name].footprint
            if not fp:
                errs.append(f"Missing footprint on {inst.ref} ({inst.sym_name})")

            # Enforce BOM hygiene
            if inst.sym_name == "TestPoint" and inst.assembly.startswith("SMT"):
                errs.append(f"TestPoint {inst.ref} leaked into SMT assembly BOM!")
            if inst.sym_name.startswith("MOD_") and inst.assembly != "MANUAL-MODULE":
                errs.append(f"Provisional module {inst.ref} must be assembly=MANUAL-MODULE, got {inst.assembly}")
            if inst.sym_name.startswith("MOD_") and "PROVISIONAL" not in inst.val and "PROV" not in inst.val:
                errs.append(f"Provisional module {inst.ref} missing [PROVISIONAL] marker")

    # 2. Check ambiguous bare +3V3 or +5V nets anywhere
    for sh in all_sheets:
        for inst in sh.instances:
            if inst.sym_name in ("+3V3", "+5V", "VBUS", "VSYS", "VBAT", "+5V_BOOST", "+5V_LED", "+5V_AUX"):
                errs.append(f"Legacy ambiguous Rev 2.0 power net '{inst.sym_name}' found on {sh.filename}!")

    # 3. True KiCad Endpoint + Junction Net Connectivity + Pass-Through/Overlap Detection
    unconnected_pins: List[str] = []
    pwr_sources: Dict[str, Set[str]] = {}
    pwr_consumers: Dict[str, Set[str]] = {}
    pwr_out_drivers: Dict[Tuple[str, str], List[str]] = {}

    for sh in all_sheets:
        junc_set = {pt_key(jx, jy) for jx, jy in sh.junctions}
        nc_set = {pt_key(nx, ny) for nx, ny in sh.no_connects}

        parent: Dict[Tuple[float, float], Tuple[float, float]] = {}

        def find(pt: Tuple[float, float]) -> Tuple[float, float]:
            while parent.get(pt, pt) != pt:
                parent[pt] = parent.get(parent[pt], parent[pt])
                pt = parent[pt]
            return pt

        def union(a: Tuple[float, float], b: Tuple[float, float]) -> None:
            parent.setdefault(a, a)
            parent.setdefault(b, b)
            ra, rb = find(a), find(b)
            if ra != rb:
                parent[rb] = ra

        wire_endpts: Set[Tuple[float, float]] = set()
        for w in sh.wires:
            p1, p2 = pt_key(w.x1, w.y1), pt_key(w.x2, w.y2)
            wire_endpts.add(p1)
            wire_endpts.add(p2)
            union(p1, p2)

        # In KiCad, a wire endpoint OR pin touching the interior of another wire REQUIRES an explicit junction!
        # Also two crossing orthogonal wires ONLY connect if there is an explicit junction.
        for jp in junc_set:
            parent.setdefault(jp, jp)
            for w in sh.wires:
                w1, w2 = pt_key(w.x1, w.y1), pt_key(w.x2, w.y2)
                if jp in (w1, w2) or point_strictly_inside_orthogonal_wire(jp, w):
                    union(jp, w1)

        # Flag ANY wire endpoint strictly inside another wire without a junction!
        for ep in wire_endpts:
            if ep not in junc_set:
                for w in sh.wires:
                    if point_strictly_inside_orthogonal_wire(ep, w):
                        errs.append(f"Unjunctioned wire T-tap / collinear connection at {ep} on {sh.filename}")

        # Check all pins: pin overlap, unjunctioned interior pass-through, or unconnected pin
        pin_coords_seen: Dict[Tuple[float, float], str] = {}
        local_label_counts: Dict[str, int] = {}
        for lb in sh.labels:
            pt = pt_key(lb.x, lb.y)
            if pt not in wire_endpts and pt not in junc_set:
                errs.append(f"Floating label '{lb.text}' at {pt} not on wire endpoint on {sh.filename}")
            if lb.kind == "label":
                local_label_counts[lb.text] = local_label_counts.get(lb.text, 0) + 1

        # Wait: root sheet labels connect sheet box pins together by exact name match!
        if sh.filename != "deskflow-controller.kicad_sch":
            for lname, cnt in local_label_counts.items():
                if cnt < 2:
                    warns.append(f"Single-ended local label '{lname}' on {sh.filename}")
        else:
            for lname, cnt in local_label_counts.items():
                if cnt < 2:
                    errs.append(f"Root sheet signal '{lname}' only wired to 1 sub-sheet!")

        for inst in sh.instances:
            sd = cat[inst.sym_name]
            for p in sd.pins:
                wx, wy = pin_world_pos(cat, inst, p.num)
                pt = pt_key(wx, wy)
                # Direct pin-on-pin overlap check (flag ALL overlaps — even PWR+FLG uses stub!)
                if pt in pin_coords_seen:
                    errs.append(f"Direct pin overlap at {pt} in {sh.filename}: {pin_coords_seen[pt]} vs {inst.ref}.{p.num}")
                pin_coords_seen[pt] = f"{inst.ref}.{p.num}"

                # Unjunctioned wire pass-through over pin check
                if pt not in junc_set:
                    for w in sh.wires:
                        if point_strictly_inside_orthogonal_wire(pt, w):
                            errs.append(f"Wire passes straight over pin {inst.ref}.{p.num} at {pt} without junction on {sh.filename}")

                if sd.is_power:
                    continue
                if pt not in wire_endpts and pt not in nc_set and pt not in junc_set:
                    unconnected_pins.append(f"{sh.filename}: {inst.ref}.{p.num} ({p.name}) at {pt}")

        # Check EVERY power symbol connects to >= 1 wire endpoint or junction (no floating #PWR!)
        for inst in sh.instances:
            sd = cat[inst.sym_name]
            if sd.is_power:
                px, py = pin_world_pos(cat, inst, "1")
                pt = pt_key(px, py)
                if pt not in wire_endpts and pt not in junc_set:
                    errs.append(f"Floating power symbol {inst.ref} ({inst.sym_name}) at {pt} on {sh.filename}")

        # Union matching local labels on same sheet into single electrical net
        net_by_local_name: Dict[str, List[Tuple[float, float]]] = {}
        for lb in sh.labels:
            if lb.kind == "label":
                net_by_local_name.setdefault(lb.text, []).append(pt_key(lb.x, lb.y))
        for lname, pts in net_by_local_name.items():
            for p_other in pts[1:]:
                union(pts[0], p_other)

        # Gather all power symbol names per connected net root
        root_pwr_names: Dict[Tuple[float, float], Set[str]] = {}
        for inst in sh.instances:
            sd = cat[inst.sym_name]
            if sd.is_power:
                px, py = pin_world_pos(cat, inst, "1")
                pt = pt_key(px, py)
                r = find(pt) if pt in parent else pt
                root_pwr_names.setdefault(r, set()).add(inst.sym_name)

        # Ensure no net connects TWO DIFFERENT power rails!
        for r, names in root_pwr_names.items():
            non_flag = sorted(n for n in names if n != "PWR_FLAG")
            if len(non_flag) > 1:
                errs.append(f"POWER RAIL SHORT on {sh.filename} at net root {r}: {non_flag}")

        # Track sources, consumers, and dual power_out contention
        for inst in sh.instances:
            sd = cat[inst.sym_name]
            for p in sd.pins:
                px, py = pin_world_pos(cat, inst, p.num)
                pt = pt_key(px, py)
                r = find(pt) if pt in parent else pt
                names = root_pwr_names.get(r, set())
                non_flag = [n for n in names if n != "PWR_FLAG"]
                if inst.sym_name == "PWR_FLAG":
                    for nn in non_flag:
                        pwr_sources.setdefault(nn, set()).add(f"{sh.filename}:PWR_FLAG")
                elif not sd.is_power:
                    if p.etype == "power_out":
                        pwr_out_drivers.setdefault((sh.filename, str(r)), []).append(f"{inst.ref}.{p.num}")
                        for nn in non_flag:
                            pwr_sources.setdefault(nn, set()).add(f"{sh.filename}:{inst.ref}.{p.num}")
                    elif p.etype == "power_in":
                        for nn in non_flag:
                            pwr_consumers.setdefault(nn, set()).add(f"{sh.filename}:{inst.ref}.{p.num}")

    # Power contention check (allowing intentional parallel pins of SAME chip like VBUS A4/B4/A9/B9 or TPS2116 VOUT 2/7)
    for (fn, r_str), pins in pwr_out_drivers.items():
        chips = {p.split(".")[0] for p in pins}
        if len(chips) > 1:
            errs.append(f"Multiple power_out drivers on same net in {fn}: {pins}")

    if unconnected_pins:
        errs.extend([f"Unconnected pin: {u}" for u in unconnected_pins])

    undriven_pwr = [pn for pn in sorted(pwr_consumers) if not pwr_sources.get(pn)]
    if undriven_pwr:
        errs.extend([f"Undriven power rail '{pn}': consumed by {sorted(pwr_consumers[pn])[:2]} without power_out or PWR_FLAG" for pn in undriven_pwr])

    # 4. Hierarchical 1:1 Label Parity
    root_sh = all_sheets[0]
    root_pins = {sb.filename: {p.name: p.shape for p in sb.pins} for sb in root_sh.sheets}
    for sub in all_sheets[1:]:
        child_hls = {lb.text: lb.shape for lb in sub.labels if lb.kind == "hierarchical_label"}
        rp = root_pins.get(sub.filename, {})
        if child_hls != rp:
            errs.append(f"Hierarchy mismatch in {sub.filename}: missing_root={set(child_hls)-set(rp)}, missing_child={set(rp)-set(child_hls)}")

    # 5. PSRAM & Strapping NC Check on U1
    u1 = next(i for i in all_sheets[1].instances if i.ref == "U1")
    u1_ncs = {pt_key(x, y) for x, y in all_sheets[1].no_connects}
    for pnum in ["15", "16", "24", "25", "26", "28", "29", "30", "32"]:
        if pt_key(*pin_world_pos(cat, u1, pnum)) not in u1_ncs:
            errs.append(f"MCU U1 restricted/unused pin {pnum} is not NC!")

    # 6. Balanced S-Expr Parentheses Check
    for fname in ["libs/DeskFlow.kicad_sym"] + [s.filename for s in all_sheets]:
        txt = open(os.path.join(ROOT, fname), encoding="utf-8").read()
        depth, in_str, esc = 0, False, False
        for ch in txt:
            if esc:
                esc = False
            elif ch == "\\":
                esc = True
            elif ch == '"':
                in_str = not in_str
            elif not in_str:
                if ch == "(":
                    depth += 1
                elif ch == ")":
                    depth -= 1
                    if depth < 0:
                        errs.append(f"Unbalanced ')' in {fname}")
                        break
        if depth != 0:
            errs.append(f"Unbalanced parens in {fname}: depth={depth}")

    warns.append("kicad-cli & arduino-cli are NOT installed on this host; KiCad native GUI ERC and firmware compile must run locally before fab.")

    report["checks"] = {
        "sheets": len(all_sheets),
        "components_total": len(bom_items),
        "jlcpcb_smt_parts": sum(1 for _, i in bom_items if i.assembly.startswith("SMT")),
        "external_manual_items": sum(1 for _, i in bom_items if i.assembly.startswith("MANUAL")),
        "excluded_copper_only": sum(1 for _, i in bom_items if i.assembly == "EXCLUDE-BOM"),
        "unconnected_pins": len(unconnected_pins),
        "undriven_power_rails": undriven_pwr,
        "driven_power_rails": sorted(pwr_sources.keys()),
    }
    report["bom_items"] = [
        {
            "ref": i.ref,
            "val": i.val,
            "sym": i.sym_name,
            "footprint": i.footprint or cat[i.sym_name].footprint,
            "mpn": i.mpn,
            "lcsc": i.lcsc,
            "assembly": i.assembly,
            "notes": i.notes,
            "sheet": fn,
        }
        for fn, i in bom_items
    ]
    return report


# --- Split BOM CSV Exporter ---

def export_split_boms(bom_items: List[Dict[str, str]]) -> Tuple[str, str]:
    smt_path = os.path.join(DOCS_DIR, "REV21_JLCPCB_SMT_BOM.csv")
    ext_path = os.path.join(DOCS_DIR, "REV21_EXTERNAL_MODULE_BOM.csv")

    # Aggregate JLCPCB SMT BOM cleanly by (Val, Footprint, LCSC, Assembly)
    smt_groups: Dict[Tuple[str, str, str, str], Dict[str, object]] = {}
    ext_rows: List[Dict[str, str]] = []

    for item in bom_items:
        asm = item["assembly"]
        if asm.startswith("SMT"):
            key = (item["val"], item["footprint"], item["lcsc"], asm)
            grp = smt_groups.setdefault(key, {
                "Comment": item["val"],
                "Designators": [],
                "Quantity": 0,
                "Footprint": item["footprint"],
                "LCSC Part #": item["lcsc"] or "UNVERIFIED",
                "JLCPCB Tier": "Basic" if asm == "SMT-Basic" else "Extended",
                "Notes": item["notes"],
            })
            grp["Designators"].append(item["ref"])  # type: ignore
            grp["Quantity"] = int(grp["Quantity"]) + 1  # type: ignore
        elif asm.startswith("MANUAL"):
            status = "Already Owned" if asm == "MANUAL-OWNED" else ("Module To Buy [PROVISIONAL]" if asm == "MANUAL-MODULE" else "Manual THT / Hardware To Buy")
            ext_rows.append({
                "Designator": item["ref"],
                "Sheet": item["sheet"],
                "Component / Module": item["val"],
                "Status": status,
                "MPN / Example": item["mpn"],
                "Tentative Footprint": item["footprint"],
                "Notes": item["notes"],
            })

    with open(smt_path, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=["Comment", "Designator", "Quantity", "Footprint", "LCSC Part #", "JLCPCB Tier", "Notes"])
        w.writeheader()
        for grp in sorted(smt_groups.values(), key=lambda g: (str(g["JLCPCB Tier"]), str(g["Comment"]))):
            w.writerow({
                "Comment": grp["Comment"],
                "Designator": ",".join(grp["Designators"]),  # type: ignore
                "Quantity": grp["Quantity"],
                "Footprint": grp["Footprint"],
                "LCSC Part #": grp["LCSC Part #"],
                "JLCPCB Tier": grp["JLCPCB Tier"],
                "Notes": grp["Notes"],
            })

    with open(ext_path, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=["Designator", "Sheet", "Component / Module", "Status", "MPN / Example", "Tentative Footprint", "Notes"])
        w.writeheader()
        for row in ext_rows:
            w.writerow(row)

    return smt_path, ext_path


# --- Multi-Page Vector PDF Renderer ---

def render_pdf(all_sheets: List[Sheet], cat: Dict[str, SymDef], pdf_path: str) -> None:
    MM_TO_PT = 72.0 / 25.4
    W_MM, H_MM = 420.0, 297.0
    surf = cairo.PDFSurface(pdf_path, W_MM * MM_TO_PT, H_MM * MM_TO_PT)
    ctx = cairo.Context(surf)

    for p_idx, sh in enumerate(all_sheets):
        ctx.save()
        ctx.scale(MM_TO_PT, MM_TO_PT)
        page_w, page_h = 420.0, 297.0
        ctx.set_source_rgb(1.0, 1.0, 1.0)
        ctx.rectangle(0, 0, page_w, page_h)
        ctx.fill()
        ctx.set_source_rgb(0.18, 0.24, 0.34)
        ctx.set_line_width(0.4)
        ctx.rectangle(8, 8, page_w - 16, page_h - 16)
        ctx.stroke()

        # Title block bottom-right
        tx, ty, tw, th = page_w - 134, page_h - 24, 126, 16
        ctx.set_source_rgb(0.96, 0.98, 1.0)
        ctx.rectangle(tx, ty, tw, th)
        ctx.fill_preserve()
        ctx.set_source_rgb(0.18, 0.24, 0.34)
        ctx.stroke()
        ctx.select_font_face("Sans", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
        ctx.set_font_size(2.7)
        ctx.move_to(tx + 3, ty + 5.5)
        ctx.show_text(f"DeskFlow Rev 2.1 (Module-First)  |  Sheet {p_idx+1}/{len(all_sheets)}")
        ctx.select_font_face("Sans", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_NORMAL)
        ctx.set_font_size(2.2)
        ctx.move_to(tx + 3, ty + 10.2)
        ctx.show_text(sh.title[:68])
        ctx.move_to(tx + 3, ty + 14.1)
        ctx.show_text(f"File: {sh.filename}   |   SCHEMATIC ONLY (PCB NOT UPDATED)")

        for sb in sh.sheets:
            ctx.set_source_rgb(0.95, 0.97, 1.0)
            ctx.rectangle(sb.x, sb.y, sb.w, sb.h)
            ctx.fill_preserve()
            ctx.set_source_rgb(0.1, 0.35, 0.62)
            ctx.set_line_width(0.35)
            ctx.stroke()
            ctx.select_font_face("Sans", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
            ctx.set_font_size(2.4)
            ctx.move_to(sb.x, sb.y - 1.5)
            ctx.show_text(f"{sb.name}")
            ctx.select_font_face("Monospace", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_NORMAL)
            ctx.set_font_size(1.65)
            for sp in sb.pins:
                ctx.set_source_rgb(0.65, 0.2, 0.08)
                ctx.new_sub_path()
                ctx.arc(sp.x, sp.y, 0.65, 0, 2 * math.pi)
                ctx.fill()
                ctx.set_source_rgb(0.1, 0.15, 0.2)
                if sp.angle == 180:
                    ctx.move_to(sp.x + 1.3, sp.y + 0.55)
                else:
                    ext = ctx.text_extents(sp.name)
                    ctx.move_to(sp.x - ext.width - 1.3, sp.y + 0.55)
                ctx.show_text(sp.name)

        ctx.set_source_rgb(0.0, 0.45, 0.18)
        ctx.set_line_width(0.32)
        for w in sh.wires:
            ctx.move_to(w.x1, w.y1)
            ctx.line_to(w.x2, w.y2)
            ctx.stroke()

        ctx.set_source_rgb(0.0, 0.45, 0.18)
        for jx, jy in sh.junctions:
            ctx.new_sub_path()
            ctx.arc(jx, jy, 0.72, 0, 2 * math.pi)
            ctx.fill()

        ctx.set_source_rgb(0.1, 0.3, 0.85)
        ctx.set_line_width(0.35)
        for nx, ny in sh.no_connects:
            ctx.move_to(nx - 0.85, ny - 0.85)
            ctx.line_to(nx + 0.85, ny + 0.85)
            ctx.move_to(nx - 0.85, ny + 0.85)
            ctx.line_to(nx + 0.85, ny - 0.85)
            ctx.stroke()

        for inst in sh.instances:
            sd = cat[inst.sym_name]
            a = inst.angle % 360

            def xform(px: float, py: float) -> Tuple[float, float]:
                if a == 0:
                    dx, dy = px, -py
                elif a == 90:
                    dx, dy = -py, -px
                elif a == 180:
                    dx, dy = -px, py
                else:
                    dx, dy = py, px
                return inst.x + dx, inst.y + dy

            is_prov = inst.sym_name.startswith("MOD_")
            for sh_geom in sd.shapes:
                if sh_geom.kind == "rect":
                    p1 = xform(*sh_geom.pts[0])
                    p2 = xform(*sh_geom.pts[1])
                    rx, ry = min(p1[0], p2[0]), min(p1[1], p2[1])
                    rw, rh = abs(p2[0] - p1[0]), abs(p2[1] - p1[1])
                    if sh_geom.fill == "background":
                        ctx.set_source_rgb(1.0, 0.94, 0.94) if is_prov else ctx.set_source_rgb(1.0, 0.99, 0.92)
                        ctx.rectangle(rx, ry, rw, rh)
                        ctx.fill_preserve()
                    ctx.set_source_rgb(0.65, 0.25, 0.05) if is_prov else ctx.set_source_rgb(0.55, 0.08, 0.08)
                    ctx.set_line_width(0.32)
                    ctx.rectangle(rx, ry, rw, rh)
                    ctx.stroke()
                elif sh_geom.kind == "poly":
                    ctx.set_source_rgb(0.55, 0.08, 0.08)
                    ctx.set_line_width(0.32)
                    pts_t = [xform(*pt) for pt in sh_geom.pts]
                    ctx.move_to(*pts_t[0])
                    for pt in pts_t[1:]:
                        ctx.line_to(*pt)
                    ctx.stroke()
                elif sh_geom.kind == "circle":
                    cx, cy = xform(*sh_geom.center)
                    ctx.set_source_rgb(0.55, 0.08, 0.08)
                    ctx.set_line_width(0.32)
                    ctx.new_sub_path()
                    ctx.arc(cx, cy, sh_geom.radius, 0, 2 * math.pi)
                    ctx.stroke()

            for p in sd.pins:
                wx, wy = pin_world_pos(cat, inst, p.num)
                ix_sym = p.x + p.length * math.cos(math.radians(p.angle))
                iy_sym = p.y + p.length * math.sin(math.radians(p.angle))
                ix, iy = xform(ix_sym, iy_sym)
                ctx.set_source_rgb(0.55, 0.08, 0.08)
                ctx.set_line_width(0.28)
                ctx.move_to(wx, wy)
                ctx.line_to(ix, iy)
                ctx.stroke()
                if not sd.hide_pin_names and not sd.is_power:
                    ctx.select_font_face("Monospace", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_NORMAL)
                    ctx.set_font_size(1.30)
                    ctx.set_source_rgb(0.05, 0.42, 0.45)
                    if abs(wx - ix) > abs(wy - iy):
                        if wx < ix:
                            ctx.move_to(ix + 0.6, iy + 0.45)
                            ctx.show_text(p.name)
                        else:
                            ext = ctx.text_extents(p.name)
                            ctx.move_to(ix - ext.width - 0.6, iy + 0.45)
                            ctx.show_text(p.name)
                    else:
                        ctx.move_to(ix + 0.4, iy + (1.4 if wy < iy else -0.6))
                        ctx.show_text(p.num)

            ctx.select_font_face("Sans", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
            ctx.set_font_size(1.65)
            if sd.is_power:
                if inst.sym_name != "PWR_FLAG":
                    ctx.set_source_rgb(0.05, 0.25, 0.55)
                    ext = ctx.text_extents(inst.val)
                    if inst.sym_name == "GND":
                        dy_txt = -3.8 if (inst.angle % 360 == 180) else 4.5
                    else:
                        dy_txt = 4.5 if (inst.angle % 360 == 180) else -3.3
                    ctx.move_to(inst.x - ext.width / 2, inst.y + dy_txt)
                    ctx.show_text(inst.val)
            else:
                ctx.set_source_rgb(0.05, 0.25, 0.55)
                if len(sd.pins) > 3 or inst.sym_name.startswith(("Conn_", "MOD_", "SN74AHCT", "USBLC6", "TYPE-C", "TPS2116", "TPS61023", "XC6206", "SolderJumper_3")):
                    rect_tops = [min(xform(*g.pts[0])[1], xform(*g.pts[1])[1]) for g in sd.shapes if g.kind == "rect"]
                    pin_tops = [pin_world_pos(cat, inst, p.num)[1] for p in sd.pins]
                    top_y = min(rect_tops + pin_tops)
                    ctx.move_to(inst.x - 11.5, top_y - 2.2)
                    ctx.show_text(f"{inst.ref} : {inst.val}")
                elif inst.sym_name == "TestPoint":
                    ctx.move_to(inst.x + 2.2, inst.y - 2.8)
                    ctx.show_text(inst.ref)
                else:
                    ctx.move_to(inst.x + 2.4, inst.y - 0.8)
                    ctx.show_text(inst.ref)
                    ctx.select_font_face("Sans", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_NORMAL)
                    ctx.set_font_size(1.45)
                    ctx.set_source_rgb(0.15, 0.2, 0.25)
                    ctx.move_to(inst.x + 2.4, inst.y + 1.5)
                    ctx.show_text(inst.val)

        for lb in sh.labels:
            ctx.select_font_face("Monospace", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
            ctx.set_font_size(1.65)
            ext = ctx.text_extents(lb.text)
            is_hl = lb.kind == "hierarchical_label"
            ctx.set_source_rgb(0.6, 0.18, 0.02) if is_hl else ctx.set_source_rgb(0.1, 0.15, 0.2)
            if lb.angle == 180:
                tx_l, ty_l = lb.x - ext.width - 1.5, lb.y + 0.55
            elif lb.angle == 270:
                tx_l, ty_l = lb.x - ext.width / 2, lb.y + 2.4
            else:
                tx_l, ty_l = lb.x + 1.5, lb.y + 0.55
            if is_hl:
                ctx.set_source_rgb(1.0, 0.96, 0.88)
                ctx.rectangle(tx_l - 0.6, ty_l - 1.65, ext.width + 1.2, 2.1)
                ctx.fill_preserve()
                ctx.set_source_rgb(0.7, 0.25, 0.05)
                ctx.set_line_width(0.22)
                ctx.stroke()
            ctx.move_to(tx_l, ty_l)
            ctx.show_text(lb.text)

        for nt in sh.notes:
            ctx.select_font_face("Monospace", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_NORMAL)
            ctx.set_font_size(nt.size * 1.15)
            ctx.set_source_rgb(0.15, 0.22, 0.30)
            for li, line in enumerate(nt.text.splitlines()):
                ctx.move_to(nt.x, nt.y + li * (nt.size * 1.65))
                ctx.show_text(line)

        ctx.restore()
        surf.show_page()
    surf.finish()


def write_project_files(all_sheets: List[Sheet]) -> None:
    pro = {
        "board": {"design_settings": {"defaults": {"board_thickness": 1.6}, "rules": {}}},
        "meta": {"filename": "deskflow-controller.kicad_pro", "version": 1},
        "net_settings": {
            "classes": [
                {"name": "Default", "clearance": 0.2, "track_width": 0.25},
                {"name": "POWER_HIGH_I", "clearance": 0.25, "track_width": 2.0},
                {"name": "USB_DIFF", "clearance": 0.2, "track_width": 0.35},
            ]
        },
        "schematic": {"meta": {"version": 1}, "drawing": {"default_line_thickness": 6.0}},
        "sheets": [[gid(f"sheet:{s.filename}"), s.filename] for s in all_sheets[1:]],
    }
    with open(os.path.join(ROOT, "deskflow-controller.kicad_pro"), "w", encoding="utf-8") as fh:
        json.dump(pro, fh, indent=2)
    with open(os.path.join(ROOT, "sym-lib-table"), "w", encoding="utf-8") as fh:
        fh.write('(sym_lib_table\n  (version 7)\n  (lib (name "DeskFlow")(type "KiCad")(uri "${KIPRJMOD}/libs/DeskFlow.kicad_sym")(options "")(descr "DeskFlow Rev 2.1 Module-First Symbols"))\n)\n')


def main() -> None:
    os.makedirs(ROOT, exist_ok=True)
    os.makedirs(DOCS_DIR, exist_ok=True)

    # Remove obsolete Rev 2.0 child sheet files that were replaced by Rev 2.1 naming
    obsolete = [
        "03_BATTERY_CHARGER.kicad_sch",
        "04_POWER_3V3.kicad_sch",
        "05_POWER_5V.kicad_sch",
        "06_LED_POWER_DATA.kicad_sch",
        "07_PERIPHERALS.kicad_sch",
        "08_DEBUG_EXPANSION.kicad_sch",
    ]
    for fn in obsolete:
        p = os.path.join(ROOT, fn)
        if os.path.exists(p):
            os.remove(p)

    cat = build_symbol_catalog()
    write_sym_lib(cat)
    all_sheets = build_sheets(cat)
    root_uuid = gid("sheet:root")
    for sh in all_sheets:
        suuid = root_uuid if sh.filename == "deskflow-controller.kicad_sch" else gid(f"sheet:{sh.filename}")
        write_sheet(sh, cat, root_uuid, suuid)

    erc = run_strict_erc(all_sheets, cat)
    write_project_files(all_sheets)
    smt_csv, ext_csv = export_split_boms(erc["bom_items"])  # type: ignore

    pdf_path = os.path.join(ROOT, "DeskFlow_Controller_Schematic.pdf")
    render_pdf(all_sheets, cat, pdf_path)

    print(json.dumps({k: v for k, v in erc.items() if k != "bom_items"}, indent=2))
    print(f"SMT BOM: {smt_csv}")
    print(f"EXT BOM: {ext_csv}")
    print(f"PDF: {pdf_path}")


if __name__ == "__main__":
    main()
