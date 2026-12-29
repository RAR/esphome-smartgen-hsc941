#!/usr/bin/env python3
"""Builds docs/HSC941_Modbus_Reference.pdf.

Usage: build.py [path-to-chrome-or-chrome-headless-shell]

The document's tables are generated from the data below, so a correction is a
one-line change here followed by a rebuild. Without a browser argument only the
HTML (docs/modbus-reference/reference.html) is written.
"""
import html
import pathlib
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
OUT_HTML = HERE / "reference.html"
OUT_PDF = HERE.parent / "HSC941_Modbus_Reference.pdf"

REVISION = "Revision 1, 2026-12-09"

# --------------------------------------------------------------------------
# Values read from the test unit on 2026-12-09 (FC03, through an RS485 gateway)
# --------------------------------------------------------------------------
# Holding registers 0..74
LIVE_LOW = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 32767, 65535, 32767, 65535, 0, 0, 0, 156, 0, 26, 5, 30,
            6, 18, 38, 15, 0, 0, 1, 2, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 17, 11, 32766, 32766, 32766, 0, 0, 0, 0,
            0, 0, 100, 0, 24, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0]
# Holding registers 1000..1181 (1000..1158 are also readable at 75..233)
LIVE_CFG = [0, 20, 0, 20, 10, 0, 20, 10, 3, 0, 8, 10, 10, 0, 30, 20, 0, 20, 0, 50, 118, 2, 100, 264, 210, 1550, 2000,
            580, 650, 98, 103, 98, 50, 1800, 0, 0, 0, 0, 0, 60, 330, 100, 50, 35, 1100, 20, 1, 100, 1, 1950, 0, 0, 6,
            0, 0, 0, 0, 0, 1, 10, 2, 20, 12, 20, 0, 1, 0, 0, 0, 0, 1, 1, 0, 0, 1, 360, 140, 200, 0, 0, 2, 900, 10, 150,
            1, 15400, 1000, 1005, 1005, 1006, 1002, 1003, 1007, 65535, 0, 65533, 1007, 1007, 75, 21, 10, 4, 2, 0, 0, 8,
            0, 0, 1, 95, 124, 95, 0, 20, 0, 50, 40, 120, 0, 800, 800, 800, 0, 0, 0, 0, 0, 0, 0, 0, 210, 280, 390, 560,
            1160, 2580, 3000, 140, 110, 100, 90, 80, 60, 40, 20, 150, 300, 500, 860, 1000, 1320, 1680, 2000, 0, 100,
            200, 400, 500, 700, 1000, 1000, 0, 210, 280, 390, 560, 1160, 2580, 3000, 140, 110, 100, 90, 80, 60, 40, 20,
            65535, 65535, 65535, 65535, 65535]
# Holding registers 500..549
LIVE_500 = [1100, 20, 1, 100, 1, 1950, 0, 0, 1500, 45, 35, 900, 10, 150, 360, 264, 88, 1000, 4200, 450, 680, 65535, 0,
            170, 280, 360, 640, 1280, 2880, 7320, 180, 130, 110, 100, 80, 60, 40, 20, 0, 160, 320, 480, 640, 960, 1280,
            1760, 0, 0, 179, 241]
# Coils 0..87 that read 1 with the set stopped, in Stop mode, no alarms
LIVE_COILS_ON = {43, 55, 62, 74, 76}

assert len(LIVE_LOW) == 75 and len(LIVE_CFG) == 182 and len(LIVE_500) == 50

# --------------------------------------------------------------------------
# Evidence tags
# --------------------------------------------------------------------------
TAGS = {
    "D": "SmartGen's protocol document (V1.0, 2024-01-20)",
    "M": "SmartGen's user manual: name, range and default from its Table 10, matched to the register by order, "
         "default and the value the test unit holds",
    "S": "SmartGen's PC software, read from the program: which register each field is filled from",
    "U": "Read from the test unit",
    "P": "Checked against the controller's own front panel",
    "W": "Written on the test unit and read back",
    "I": "Inferred; not confirmed",
}


def tag(codes):
    return "".join(f'<span class="tag t{c}">{c}</span>' for c in codes)


def esc(s):
    return html.escape(str(s), quote=False)


# --------------------------------------------------------------------------
# Status coils (FC01)
# --------------------------------------------------------------------------
COILS = {
    0: "Common Alarm", 1: "Common Warning", 2: "Common Shutdown", 7: "Generator On-load", 8: "Emergency Stop",
    9: "Overspeed Shutdown", 10: "Underspeed Shutdown", 11: "Loss of Speed Signal Shutdown",
    12: "Generator Overfrequency Shutdown", 13: "Generator Underfrequency Shutdown",
    14: "Generator Overvoltage Shutdown", 15: "Generator Undervoltage Shutdown", 16: "Generator Overcurrent Shutdown",
    17: "Crank Failure Shutdown", 18: "High Temperature Shutdown (digital input)",
    19: "Low Oil Pressure Shutdown (digital input)", 20: "No Generation Shutdown", 21: "External Shutdown Input",
    22: "Low Fuel Level Shutdown (digital input)", 23: "Low Coolant Level Shutdown (digital input)",
    24: "High Temperature Warning (digital input)", 25: "Low Oil Pressure Warning (digital input)",
    27: "Stop Failure Warning", 28: "Low Fuel Level Warning (digital input)", 29: "Charging Failure Warning",
    30: "Battery Undervoltage Warning", 31: "Battery Overvoltage Warning", 32: "External Warning Input",
    33: "Loss of Speed Signal Warning", 34: "Low Coolant Level Warning (digital input)",
    35: "Temperature Sensor Open Warning", 36: "Oil Pressure Sensor Open Warning", 37: "Aux Sensor Open Warning",
    38: "Aux Sensor Warning", 40: "Aux Sensor Shutdown", 41: "In Auto Mode", 42: "In Manual Mode", 43: "In Stop Mode",
    44: "Temperature Sensor Open Shutdown", 45: "Oil Pressure Sensor Open Shutdown",
    46: "Low Engine Oil Level Shutdown (digital input)", 47: "Aux Sensor Open Shutdown", 48: "Emergency Stop Input",
    49: "Aux Input 1", 50: "Aux Input 2", 51: "Aux Input 3", 52: "Aux Input 4", 53: "Aux Input 5", 54: "Aux Input 6",
    56: "Start Relay Output", 57: "Fuel Relay Output", 58: "Aux Output 1", 59: "Aux Output 2", 60: "Aux Output 3",
    61: "Aux Output 4", 64: "High Temperature Shutdown (sensor)", 65: "Low Oil Pressure Shutdown (sensor)",
    80: "High Temperature Warning (sensor)", 81: "Low Oil Pressure Warning (sensor)",
}


def coil_rows():
    rows = []
    a = 0
    while a < 88:
        if a in COILS:
            rows.append((f"{a}", f"0x{a:02X}", esc(COILS[a]), ""))
            a += 1
            continue
        b = a
        while b + 1 < 88 and (b + 1) not in COILS:
            b += 1
        on = sorted(x for x in LIVE_COILS_ON if a <= x <= b)
        note = ""
        if on:
            note = "Coil " + ", ".join(str(x) for x in on) + (" reads" if len(on) == 1 else " read") + \
                   " 1 on the test unit " + tag("U")
        rng = f"{a}" if a == b else f"{a}–{b}"
        hx = f"0x{a:02X}" if a == b else f"0x{a:02X}–0x{b:02X}"
        rows.append((rng, hx, '<span class="dim">Reserved</span>', note))
        a = b + 1
    return rows


# --------------------------------------------------------------------------
# Measurement registers (FC03, 0..74)
# (first, last, name, scale text, unit, type, note)
# --------------------------------------------------------------------------
MEAS = [
    (0, 6, None, "", "", "", ""),
    (7, 7, "Generator voltage A–N", "1", "V", "u16", ""),
    (8, 8, "Generator voltage B–N", "1", "V", "u16", ""),
    (9, 9, "Generator voltage C–N", "1", "V", "u16", ""),
    (10, 10, "Generator voltage A–B", "1", "V", "u16", ""),
    (11, 11, "Generator voltage B–C", "1", "V", "u16", ""),
    (12, 12, "Generator voltage C–A", "1", "V", "u16", ""),
    (13, 13, "Generator frequency", "0.1", "Hz", "u16", "the manufacturer's document says 0.01; a running set sent 599 for 59.9 Hz"),
    (14, 14, "Phase A current", "0.1", "A", "u16", ""),
    (15, 15, "Phase B current", "0.1", "A", "u16", ""),
    (16, 16, "Phase C current", "0.1", "A", "u16", ""),
    (17, 17, "Water temperature", "1", "°C", "u16", "32767 with no sensor connected"),
    (18, 18, "Water temperature sensor resistance", "0.1", "Ω", "u16", "65535 with no sensor connected"),
    (19, 19, "Oil pressure", "1", "kPa", "u16", "32767 with no sensor connected"),
    (20, 20, "Oil pressure sensor resistance", "0.1", "Ω", "u16", "65535 with no sensor connected"),
    (21, 21, "Aux sensor 1", "1", "°C, kPa or %", "u16", "Unit follows the aux sensor's configured type"),
    (22, 22, "Aux sensor 1 resistance", "0.1", "Ω", "u16", ""),
    (23, 23, "Engine speed", "1", "r/min", "u16", ""),
    (24, 24, "Battery voltage", "0.1", "V", "u16", ""),
    (25, 25, "Charger (D+) voltage", "0.1", "V", "u16", ""),
    (26, 26, "Controller date: year", "1", "", "u16", "Two digits, 0–99"),
    (27, 27, "Controller date: month", "1", "", "u16", "1–12"),
    (28, 28, "Controller date: day", "1", "", "u16", "1–31"),
    (29, 29, "Controller date: weekday", "", "", "u16", "0 = Sunday … 6 = Saturday"),
    (30, 30, "Controller time: hour", "1", "", "u16", "0–23"),
    (31, 31, "Controller time: minute", "1", "", "u16", "0–59"),
    (32, 32, "Controller time: second", "1", "", "u16", "0–59"),
    (33, 33, None, "", "", "", ""),
    (34, 34, "Engine running status", "", "", "u16", "0–14, see section 7. The register that says whether the set is in Standby"),
    (35, 35, "Delay remaining in the current status", "1", "s", "u16", "Reads 1, not 0, in Standby on the test unit"),
    (36, 36, "Auto running status", "", "", "u16", "0 = start delay, 1 = stop delay, 2 = no delay"),
    (37, 37, "Auto delay remaining", "1", "s", "u16", ""),
    (38, 41, None, "", "", "", "Register 38 reads 1 on the test unit"),
    (42, 43, "Engine running time, hours (two words)", "1", "h", "2 × u16", "Word order is not settled, see section 6.2"),
    (44, 44, "Engine running time, minutes part", "1", "min", "u16", "0–59"),
    (45, 45, "Engine running time, seconds part", "1", "s", "u16", "0–59"),
    (46, 47, "Number of starts (two words)", "1", "", "2 × u16", "Word order is not settled"),
    (48, 49, "Energy produced (two words)", "1", "kWh", "2 × u16", "Word order is not settled"),
    (50, 50, "Software version", "", "", "u16", "17 on the test unit"),
    (51, 51, "Hardware version", "", "", "u16", "11 on the test unit"),
    (52, 52, "Phase A angle", "1", "°", "s16", "32766 with no generator voltage"),
    (53, 53, "Phase B angle", "1", "°", "s16", "32766 with no generator voltage"),
    (54, 54, "Phase C angle", "1", "°", "s16", "32766 with no generator voltage"),
    (55, 55, "Phase A active power", "0.1", "kW", "s16", ""),
    (56, 56, "Phase B active power", "0.1", "kW", "s16", ""),
    (57, 57, "Phase C active power", "0.1", "kW", "s16", ""),
    (58, 58, "Total active power", "0.1", "kW", "s16", ""),
    (59, 59, "Reactive power", "0.1", "kvar", "s16", "SmartGen's document prints the unit as kW"),
    (60, 60, "Apparent power", "0.1", "kVA", "s16", "SmartGen's document prints the unit as kW"),
    (61, 61, "Power factor", "0.01", "", "u16", "SmartGen's document says ratio 0.1. The test unit reads 100 with no load, which is 1.00 only at 0.01"),
    (62, 62, "Output load", "1", "%", "u16", ""),
    (63, 63, "Firmware release date: year", "1", "", "u16", "24 on the test unit"),
    (64, 64, "Firmware release date: month", "1", "", "u16", "8 on the test unit"),
    (65, 65, "Firmware release date: day", "1", "", "u16", "8 on the test unit"),
    (66, 74, None, "", "", "", "Not in SmartGen's document. All read 0 on the test unit. Not part of the settings table"),
]

ENGINE_STATES = [
    (0, "Standby", False), (1, "Preheat", True), (2, "Fuel Output", False), (3, "Crank", True),
    (4, "Crank Rest", True), (5, "Safety On Delay", True), (6, "Start Idle", True), (7, "Warming Up", True),
    (8, "Wait for On-load", False), (9, "Normal Running", False), (10, "Cooling", True), (11, "Stop Idle", True),
    (12, "ETS (stop solenoid held)", True), (13, "Wait for Stop", True), (14, "Stop Failure", False),
]

# --------------------------------------------------------------------------
# Settings table: read address -> (name, manual no., min, max, scale, unit, default raw, evidence, access)
# access: "rw" writable in the ESPHome project, "pin" writable with the settings PIN, "no" never, "" not exposed
# --------------------------------------------------------------------------
S = {}


def s(addr, name, no, lo, hi, scale, unit, default, ev, access):
    S[addr] = (name, no, lo, hi, scale, unit, default, ev, access)


s(0x4B, "Aux Input 4 Function", 42, 0, 16, 1, "", 11, "MU", "rw")
s(0x4C, "Aux Input 4 Delay", 44, 0, 200, 0.1, "s", 20, "M", "rw")
s(0x4D, "Aux Input 5 Function", 45, 0, 15, 1, "", 3, "MU", "rw")
s(0x4E, "Aux Input 5 Delay", 47, 0, 200, 0.1, "s", 20, "M", "rw")
s(0x50, "Choke Time", 5, 0, 300, 1, "s", 0, "S", "rw")
s(0x51, "Start Delay", 1, 0, 3600, 1, "s", 1, "SPW", "rw")
s(0x52, "Stop Delay", 2, 0, 3600, 1, "s", 1, "S", "rw")
s(0x53, "Start Attempts", 3, 1, 10, 1, "", 3, "MW", "rw")
s(0x54, "Pre-heating Time", 4, 0, 300, 1, "s", 0, "S", "rw")
s(0x55, "Cranking Time", 6, 3, 60, 1, "s", 8, "SM", "rw")
s(0x56, "Crank Rest Time", 7, 3, 60, 1, "s", 10, "SM", "rw")
s(0x57, "Safety On Delay", 8, 1, 60, 1, "s", 10, "SM", "rw")
s(0x58, "Start Idle Time", 9, 0, 3600, 1, "s", 0, "SM", "rw")
s(0x59, "Warming Up Time", 10, 0, 3600, 1, "s", 10, "SM", "rw")
s(0x5A, "Cooling Time", 11, 3, 3600, 1, "s", 10, "SMW", "rw")
s(0x5B, "Stop Idle Time", 12, 0, 3600, 1, "s", 0, "SM", "rw")
s(0x5C, "ETS Solenoid Hold", 13, 0, 120, 1, "s", 20, "SM", "rw")
s(0x5D, "After Stop Time", 14, 0, 120, 1, "s", 0, "SM", "rw")
s(0x5E, "Switch On Delay (close pulse width)", 15, 0, 100, 0.1, "s", 50, "SM", "rw")
s(0x5F, "Engine Flywheel Teeth", 16, 1, 300, 1, "", 118, "M", "rw")
s(0x60, "Generator Poles", 17, 2, 32, 1, "", 4, "M", "rw")
s(0x61, "Generator Abnormal Delay", 18, 0, 200, 0.1, "s", 100, "M", "rw")
s(0x62, "Generator Over Voltage (shutdown)", 19, 30, 620, 1, "V", 264, "M", "rw")
s(0x63, "Generator Under Voltage (shutdown)", 20, 30, 620, 1, "V", 88, "M", "rw")
s(0x64, "Under Speed (shutdown)", 21, 0, 6000, 1, "r/min", 1000, "M", "rw")
s(0x65, "Over Speed (shutdown)", 22, 0, 6000, 1, "r/min", 4200, "M", "rw")
s(0x66, "Generator Under Frequency (shutdown)", 23, 0, 750, 0.1, "Hz", 450, "M", "rw")
s(0x67, "Generator Over Frequency (shutdown)", 24, 0, 750, 0.1, "Hz", 680, "M", "rw")
s(0x68, "High Water Temperature Shutdown", 88, 0, 300, 1, "°C", 98, "M", "rw")
s(0x69, "Low Oil Pressure Shutdown", 89, 0, 1000, 1, "kPa", 103, "M", "rw")
s(0x6A, "Aux Sensor Shutdown", 90, 0, 1000, 1, "", 98, "M", "rw")
s(0x6B, "Loss of Speed Signal Delay", 25, 0, 200, 0.1, "s", 50, "M", "rw")
s(0x6C, "Rated Speed", 58, 0, 6000, 1, "r/min", 1500, "M", "pin")
s(0x6D, "Aux Input 1 Active (0 closed, 1 open)", 34, 0, 1, 1, "", 0, "M", "rw")
s(0x6E, "Aux Input 2 Active", 37, 0, 1, 1, "", 0, "M", "rw")
s(0x6F, "Aux Input 3 Active", 40, 0, 1, 1, "", 0, "M", "rw")
s(0x70, "Aux Input 4 Active", 43, 0, 1, 1, "", 0, "M", "rw")
s(0x71, "Aux Input 5 Active", 46, 0, 1, 1, "", 0, "M", "rw")
s(0x72, "Charging Failure Voltage (warning)", 26, 0, 300, 0.1, "V", 60, "M", "rw")
s(0x73, "Battery Over Voltage (warning)", 27, 120, 400, 0.1, "V", 330, "M", "rw")
s(0x74, "Battery Under Voltage (warning)", 28, 40, 300, 0.1, "V", 80, "M", "rw")
s(0x75, "Starting Angle (throttle before start)", 62, 0, 90, 1, "°", 45, "M", "pin")
s(0x76, "Crank Disconnect Angle", 63, 0, 90, 1, "°", 35, "M", "pin")
s(0x77, "Proportional Gain", 64, 1, 3000, 1, "", 1100, "M", "pin")
s(0x78, "Integral Gain", 65, 1, 3000, 1, "", 20, "M", "pin")
s(0x79, "Differential Gain", 66, 1, 3000, 1, "", 1, "M", "pin")
s(0x7A, "Overall Gain", 67, 1, 1000, 1, "", 100, "M", "pin")
s(0x7B, "Gain Window", 68, 1, 1000, 1, "", 1, "M", "pin")
s(0x7C, "Window Gain", 69, 1000, 3000, 1, "", 1950, "M", "pin")
s(0x7D, "Position Gain", 70, 0, 1000, 1, "", 0, "M", "pin")
s(0x7E, "Compensation Gain", 71, 0, 100, 1, "", 0, "M", "pin")
s(0x7F, "Aux Output 1 Function", 29, 0, 17, 1, "", 15, "M", "pin")
s(0x80, "Aux Output 2 Function", 30, 0, 17, 1, "", 2, "M", "pin")
s(0x81, "Aux Output 3 Function", 31, 0, 17, 1, "", 3, "M", "pin")
s(0x82, "Aux Output 4 Function", 32, 0, 17, 1, "", 5, "M", "pin")
s(0x85, "Aux Input 1 Function", 33, 0, 16, 1, "", 1, "M", "rw")
s(0x86, "Aux Input 1 Delay", 35, 0, 200, 0.1, "s", 20, "M", "rw")
s(0x87, "Aux Input 2 Function", 36, 0, 16, 1, "", 2, "M", "rw")
s(0x88, "Aux Input 2 Delay", 38, 0, 200, 0.1, "s", 20, "M", "rw")
s(0x89, "Aux Input 3 Function", 39, 0, 16, 1, "", 10, "M", "rw")
s(0x8A, "Aux Input 3 Delay", 41, 0, 200, 0.1, "s", 20, "M", "rw")
s(0x94, "Controller password", 50, 0, 9999, 1, "", 1234, "S", "no")
s(0x95, "Crank Disconnect Condition", 51, 0, 3, 1, "", 1, "M", "pin")
s(0x96, "Crank Disconnect Speed", 52, 0, 3000, 1, "r/min", 360, "M", "pin")
s(0x97, "Crank Disconnect Frequency", 53, 0, 300, 0.1, "Hz", 140, "M", "pin")
s(0x98, "Crank Disconnect Oil Pressure", 54, 0, 400, 1, "kPa", 200, "M", "pin")
s(0x99, "High Temperature Shutdown Inhibit", 55, 0, 1, 1, "", 0, "M", "pin")
s(0x9A, "Low Oil Pressure Shutdown Inhibit", 56, 0, 1, 1, "", 0, "M", "pin")
s(0x9B, "Voltage Input Mode", 57, 0, 3, 1, "", 0, "M", "pin")
s(0x9C, "Idling Speed", 59, 0, 6000, 1, "r/min", 900, "M", "pin")
s(0x9D, "Idle Slope", 60, 0, 6000, 1, "", 10, "MW", "pin")
s(0x9E, "Idle Gain", 61, 1, 1000, 1, "", 150, "M", "pin")
s(0x9F, "Controller Address", 49, 1, 254, 1, "", 1, "MU", "no")
s(0xB0, "Temperature Sensor Type", 80, 0, 12, 1, "", 8, "M", "pin")
s(0xB1, "Oil Pressure Sensor Type", 81, 0, 12, 1, "", 8, "M", "pin")
s(0xB2, "Aux Sensor Reuse", 82, 0, 3, 1, "", 0, "M", "pin")
s(0xB8, "High Water Temperature Warning", 91, 0, 300, 1, "°C", 95, "M", "rw")
s(0xB9, "Low Oil Pressure Warning", 92, 0, 1000, 1, "kPa", 124, "M", "rw")
s(0xBA, "Aux Sensor Warning", 93, 0, 1000, 1, "", 95, "M", "rw")
s(0xBB, "Aux Input 6 Function", 94, 0, 16, 1, "", 0, "M", "rw")

# Runs of registers that are not identified, or identified only by inference: first read address -> (last, text)
UNKNOWN = {
    0x4F: (0x4F, "Not identified."),
    0x83: (0x84, "Not identified."),
    0x8B: (0x93, "Not identified. Nine registers; the manual has nine settings with no register found yet "
                 "(Start Status Select, no. 48, and the scheduled-start group, no. 72–79), but the values "
                 "do not confirm that."),
    0xA0: (0xAF, "Not identified. Several sit near 1000, which suggests calibration factors. Do not write."),
    0xB3: (0xB7, "Not identified. The manual's Aux Sensor Curve, Aux Sensor Inhibit and the three "
                 "sensor-open actions (no. 83–87) should be near here, but the values do not fit that order."),
    0xBC: (0xCB, "Not identified. Aux Input 6 delay and active state, the current-transformer ratio, full-load "
                 "current, over-current settings, rated power and the cooling-fan temperatures (no. 95–104) "
                 "are still unplaced and probably live here."),
}
CURVES = [
    (0xCC, 0xD3, "Custom temperature curve, resistance points 1–8", "Ω"),
    (0xD4, 0xDB, "Custom temperature curve, temperature points 1–8", "°C"),
    (0xDC, 0xE3, "Custom oil pressure curve, resistance points 1–8", "Ω"),
    (0xE4, 0xE9, "Custom oil pressure curve, pressure points 1–6", "kPa"),
]

assert len(S) == 80 and len(S) + sum(l - f + 1 for f, (l, _) in UNKNOWN.items()) + \
    sum(l - f + 1 for f, l, _, _ in CURVES) == 159

AUX_OUT = ["Not Used", "Common Alarm", "ETS Solenoid Control", "Idle Control", "Preheat Control", "Gen Close",
           "Excitation Output", "Gen Open", "Speed Up Control", "Speed Down Control", "Genset Running Output",
           "Fuel Pump Control", "High-speed Control", "System in Auto Mode", "Fuel Relay Output",
           "Choke On Control", "Cooling Fan Output", "Reserved"]
AUX_IN = ["Not Used", "High Temperature Alarm", "Low Oil Pressure Alarm", "External Warning",
          "External Shutdown Alarm", "Cooling Shutdown (stop after cooling on high temperature)",
          "Gen Close Status", "60 Hz Active", "High Temperature Shutdown Inhibit",
          "Low Oil Pressure Shutdown Inhibit", "Remote Start Input", "Low Fuel Level Warning",
          "Low Coolant Level Warning", "Low Fuel Level Shutdown", "Low Coolant Level Shutdown",
          "Auto Start Inhibit", "Low Oil Level Alarm"]
SENSOR = ["None", "Custom resistance curve", "VDO", "SGH", "SGD", "CURTIS", "DATCON", "VOLVO-EC", "SGX",
          "Custom 4–20 mA curve", "Custom 0–5 V curve", "Reserved", "Reserved"]
LEVEL = ["None", "Custom resistance curve", "SGH", "SGD", "Custom 4–20 mA curve", "Custom 0–5 V curve",
         "Reserved", "Reserved"]


def fmt_scaled(raw, scale, unit):
    if scale == 1:
        txt = f"{raw}"
    else:
        txt = f"{raw * scale:.1f}"
    return txt + (f" {unit}" if unit else "")


def settings_rows():
    rows = []
    a = 0x4B
    while a <= 0xE9:
        i = a - 0x4B
        if a in S:
            name, no, lo, hi, scale, unit, default, ev, access = S[a]
            live = LIVE_CFG[i]
            sc = "×1" if scale == 1 else "×0.1"
            acc = {"rw": "Yes", "pin": "PIN", "no": "Never", "": ""}[access]
            cls = {"pin": "caution", "no": "never"}.get(access, "")
            rows.append(f'<tr class="{cls}"><td class="n">0x{a:02X}</td><td class="n">{a}</td>'
                        f'<td class="n">{1000 + i}</td><td>{esc(name)}</td><td class="n">{no}</td>'
                        f'<td class="n">{lo}–{hi}</td><td class="n">{sc}{" " + esc(unit) if unit else ""}</td>'
                        f'<td class="n">{default}</td><td class="n">{live}</td><td>{tag(ev)}</td>'
                        f'<td class="acc">{acc}</td></tr>')
            a += 1
        elif a in UNKNOWN:
            last, text = UNKNOWN[a]
            j = last - 0x4B
            vals = ", ".join(str(v) for v in LIVE_CFG[i:j + 1])
            ra = f"0x{a:02X}" if a == last else f"0x{a:02X}–{last:02X}"
            rd = f"{a}" if a == last else f"{a}–{last}"
            rw = f"{1000 + i}" if a == last else f"{1000 + i}–{1000 + j}"
            rows.append(f'<tr class="unk"><td class="n">{ra}</td><td class="n">{rd}</td><td class="n">{rw}</td>'
                        f'<td colspan="8">{esc(text)} Test unit: <span class="n">{vals}</span></td></tr>')
            a = last + 1
        else:
            cv = next(c for c in CURVES if c[0] == a)
            first, last, text, unit = cv
            j = last - 0x4B
            vals = ", ".join(str(v) for v in LIVE_CFG[i:j + 1])
            rows.append(f'<tr class="unk"><td class="n">0x{first:02X}–{last:02X}</td><td class="n">{first}–{last}</td>'
                        f'<td class="n">{1000 + i}–{1000 + j}</td>'
                        f'<td colspan="6">{esc(text)} ({esc(unit)}). Test unit: <span class="n">{vals}</span></td>'
                        f'<td>{tag("I")}</td><td></td></tr>')
            a = last + 1
    return "\n".join(rows)


def meas_rows():
    rows = []
    for first, last, name, scale, unit, typ, note in MEAS:
        dec = f"{first}" if first == last else f"{first}–{last}"
        hx = f"0x{first:02X}" if first == last else f"0x{first:02X}–{last:02X}"
        if name is None:
            rows.append(f'<tr class="unk"><td class="n">{dec}</td><td class="n">{hx}</td>'
                        f'<td class="dim">Reserved</td><td></td><td></td><td></td><td>{esc(note)}</td></tr>')
        else:
            rows.append(f'<tr><td class="n">{dec}</td><td class="n">{hx}</td><td>{esc(name)}</td>'
                        f'<td class="n">{esc(scale)}</td><td>{esc(unit)}</td><td class="n">{typ}</td>'
                        f'<td>{esc(note)}</td></tr>')
    return "\n".join(rows)


B500 = [
    (500, 507, "Governor gains: proportional, integral, differential, overall, gain window, window gain, "
               "position, compensation", "1100, 20, 1, 100, 1, 1950, 0, 0"),
    (508, 508, "Rated Speed", "1500"),
    (509, 510, "Starting Angle, Crank Disconnect Angle", "45, 35"),
    (511, 513, "Idling Speed, Idle Slope, Idle Gain", "900, 10, 150"),
    (514, 514, "Crank Disconnect Speed", "360"),
    (515, 516, "Generator Over Voltage, Under Voltage", "264, 88"),
    (517, 518, "Under Speed, Over Speed", "1000, 4200"),
    (519, 520, "Under Frequency, Over Frequency (×0.1 Hz)", "450, 680"),
    (521, 521, "Not identified", ""),
    (522, 529, "Eight rising values: looks like a sensor curve's resistance points", ""),
    (530, 537, "Eight falling values: looks like the matching temperature points", ""),
    (538, 545, "Eight rising values: looks like a second curve", ""),
    (546, 549, "Not identified", ""),
]


def b500_rows():
    rows = []
    for first, last, text, default in B500:
        vals = ", ".join(str(v) for v in LIVE_500[first - 500:last - 500 + 1])
        rng = f"{first}" if first == last else f"{first}–{last}"
        same = "Yes" if default and default == vals else ("" if not default else "No")
        rows.append(f'<tr><td class="n">{rng}</td><td>{esc(text)}</td><td class="n">{vals}</td>'
                    f'<td>{same}</td></tr>')
    return "\n".join(rows)


def enum_table(title, names, cols=2):
    per = (len(names) + cols - 1) // cols
    cells = []
    for r in range(per):
        tds = ""
        for c in range(cols):
            k = r + c * per
            tds += (f'<td class="n">{k}</td><td>{esc(names[k])}</td>' if k < len(names) else "<td></td><td></td>")
        cells.append(f"<tr>{tds}</tr>")
    head = "".join("<th>Value</th><th>Meaning</th>" for _ in range(cols))
    return (f'<table class="enum"><caption>{esc(title)}</caption><thead><tr>{head}</tr></thead>'
            f'<tbody>{"".join(cells)}</tbody></table>')


def frame(title, rows):
    """rows: list of (bytes hex string, meaning)."""
    body = "".join(f'<tr><td class="n">{esc(b)}</td><td>{esc(m)}</td></tr>' for b, m in rows)
    return (f'<table class="frame"><caption>{esc(title)}</caption>'
            f'<thead><tr><th>Bytes (hex)</th><th>Meaning</th></tr></thead><tbody>{body}</tbody></table>')


def crc16(data):
    c = 0xFFFF
    for x in data:
        c ^= x
        for _ in range(8):
            c = (c >> 1) ^ 0xA001 if c & 1 else c >> 1
    return bytes([c & 0xFF, c >> 8])


def rtu(hexstr):
    b = bytes.fromhex(hexstr.replace(" ", ""))
    return (b + crc16(b)).hex(" ").upper()


# The CRCs printed in SmartGen's own examples, used to prove which value it really sent
assert rtu("01 05 00 03 FF 00").endswith("7C 3A")
assert rtu("01 01 00 18 00 01").endswith("7D CD")

CSS = """
@page { size: Letter; margin: 17mm 15mm 18mm 15mm;
  @bottom-left { content: "HSC941 Modbus reference (unofficial)"; font: 7.5pt Lato, sans-serif; color: #666; }
  @bottom-right { content: counter(page) " / " counter(pages); font: 7.5pt Lato, sans-serif; color: #666; } }
@page :first { @bottom-left { content: ""; } @bottom-right { content: ""; } }
* { box-sizing: border-box; }
html { font: 9.4pt/1.42 Lato, "DejaVu Sans", sans-serif; color: #16181d; }
body { margin: 0; }
h1 { font-size: 25pt; line-height: 1.12; margin: 0 0 4mm; font-weight: 900; letter-spacing: -0.01em; }
h2 { font-size: 14pt; margin: 8mm 0 2.5mm; padding-top: 2mm; border-top: 1.6pt solid #16181d; font-weight: 900;
     break-after: avoid; }
h3 { font-size: 10.6pt; margin: 5mm 0 1.6mm; font-weight: 700; break-after: avoid; }
p { margin: 0 0 2.2mm; max-width: 172mm; }
ul, ol { margin: 0 0 2.4mm; padding-left: 5mm; max-width: 172mm; }
li { margin-bottom: 1mm; }
code, .n { font-family: "DejaVu Sans Mono", monospace; font-size: 0.86em; }
table { border-collapse: collapse; width: 100%; margin: 1.5mm 0 4mm; font-size: 8.3pt; line-height: 1.3; }
caption { text-align: left; font-weight: 700; font-size: 8.8pt; padding-bottom: 1mm; break-after: avoid; }
thead { display: table-header-group; }
th { text-align: left; font-weight: 700; font-size: 7.4pt; letter-spacing: 0.03em; text-transform: uppercase;
     color: #444; border-bottom: 0.9pt solid #16181d; padding: 1mm 1.6mm 1mm 0; vertical-align: bottom; }
td { border-bottom: 0.35pt solid #c9ccd3; padding: 0.75mm 1.6mm 0.75mm 0; vertical-align: top; }
tr { break-inside: avoid; }
td.n { white-space: nowrap; }
tr.unk td { background: #f1f2f4; color: #33363d; }
tr.unk td:first-child, tr.caution td:first-child, tr.never td:first-child { padding-left: 1.2mm; }
tr.caution td:first-child { box-shadow: inset 2.2pt 0 0 #b26a00; }
tr.never td:first-child { box-shadow: inset 2.2pt 0 0 #a4161a; }
td.acc { font-weight: 700; white-space: nowrap; }
tr.caution td.acc { color: #8a5200; }
tr.never td.acc { color: #a4161a; }
.dim { color: #6b6f78; }
.tag { display: inline-block; font: 700 6.6pt "DejaVu Sans Mono", monospace; border: 0.6pt solid #16181d;
       border-radius: 1.5pt; padding: 0 1.1pt; margin-right: 1.2pt; line-height: 1.35; }
.tag.tI { border-style: dashed; color: #6b3d00; border-color: #6b3d00; }
.tag.tW, .tag.tP { background: #16181d; color: #fff; }
.cover { height: 232mm; display: flex; flex-direction: column; break-after: page; }
.cover .kicker { font-size: 9pt; letter-spacing: 0.14em; text-transform: uppercase; color: #555; margin-bottom: 5mm; }
.cover .sub { font-size: 12.5pt; line-height: 1.4; max-width: 150mm; margin-bottom: 9mm; }
.cover .meta { margin-top: auto; font-size: 8.6pt; color: #444; max-width: 160mm; }
.cover .rule { height: 2.4pt; background: #16181d; margin: 0 0 7mm; width: 100%; }
.box { border: 0.9pt solid #16181d; padding: 3mm 3.5mm 1.2mm; margin: 2mm 0 4mm; break-inside: avoid; }
.box.warn { border-left: 3.2pt solid #a4161a; }
.box h3 { margin-top: 0; }
.cols { columns: 2; column-gap: 8mm; }
.cols li { break-inside: avoid; }
table.enum:not(.kv) td:nth-child(odd) { width: 9mm; }
table.frame td:first-child { width: 62mm; }
table.narrow { width: auto; min-width: 90mm; }
table.narrow, table.frame, table.enum, table.keep { break-inside: avoid; }
table.kv td:first-child { width: 58mm; }
.toc { columns: 2; column-gap: 10mm; font-size: 9pt; margin-top: 6mm; max-width: 160mm; }
.toc div { break-inside: avoid; padding: 0.6mm 0; border-bottom: 0.35pt solid #c9ccd3; }
.toc b { display: inline-block; width: 7mm; font-family: "DejaVu Sans Mono", monospace; font-size: 0.86em; }
"""

SECTIONS = [
    ("1", "What SmartGen's document leaves out"),
    ("2", "Sources and how sure each fact is"),
    ("3", "Link and framing"),
    ("4", "Function codes, exceptions and address blocks"),
    ("5", "Status coils (function 01)"),
    ("6", "Measurements (function 03)"),
    ("7", "Engine running status"),
    ("8", "Remote commands (function 05)"),
    ("9", "Settings: reading and writing"),
    ("10", "Settings table"),
    ("11", "Setting value lists"),
    ("12", "Other register blocks"),
    ("13", "Open questions"),
    ("A", "Example frames"),
    ("B", "Through a Modbus TCP gateway"),
]


def build():
    toc = "".join(f"<div><b>{n}</b>{esc(t)}</div>" for n, t in SECTIONS)
    tag_rows = "".join(f"<tr><td>{tag(k)}</td><td>{esc(v)}</td></tr>" for k, v in TAGS.items())
    coil_html = "".join(f'<tr class="{"unk" if "Reserved" in r[2] else ""}"><td class="n">{r[0]}</td>'
                        f'<td class="n">{r[1]}</td><td>{r[2]}</td><td>{r[3]}</td></tr>' for r in coil_rows())
    states = "".join(f'<tr><td class="n">{n}</td><td>{esc(t)}</td><td>{"Yes" if d else "No"}</td></tr>'
                     for n, t, d in ENGINE_STATES)
    extra = LIVE_CFG[159:]

    doc = f"""<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<title>HSC941 Modbus reference (unofficial)</title>
<style>{CSS}</style></head><body>

<section class="cover">
  <div class="kicker">Unofficial field reference</div>
  <div class="rule"></div>
  <h1>HSC941 genset controller<br>Modbus reference</h1>
  <p class="sub">Everything known about the controller's Modbus interface: the registers SmartGen documents,
  with their errors corrected, and the ones it does not, including the settings table and how to write it.</p>
  <div class="toc">{toc}</div>
  <div class="meta">
    <p>{REVISION}. Test unit: HSC941, software version 17, hardware version 11, firmware release 2024-08-08,
    factory password, on a bench with no engine, generator or sensors connected.</p>
    <p>This is not a SmartGen publication and SmartGen has not reviewed it. It was put together from SmartGen's
    protocol document (V1.0) and user manual, from what SmartGen's PC software sends, and from requests sent to
    one real controller. Each fact carries a tag that says which. Check anything that matters on your own unit
    before relying on it, above all before writing settings.</p>
  </div>
</section>

<h2 id="s1">1&ensp;What SmartGen's document leaves out</h2>
<p>SmartGen's protocol document covers three things: 88 status coils, measurement registers 0 to 65 and seven
remote commands. The points below are missing from it or differ from it. Each is covered in the section named.</p>
<div class="cols"><ul>
  <li><b>The settings can be read and written.</b> All of the controller's parameters sit in holding registers,
  readable with function 03 and writable one at a time with function 06 (sections 9 and 10).</li>
  <li><b>Function 06 exists.</b> The document lists functions 01, 03 and 05 only (section 4).</li>
  <li><b>The controller answers bad requests with exceptions.</b> The document says an unknown command gets no
  reply. The test unit sends exception 01, 02 or 03 within about 0.1 s (section 4.2).</li>
  <li><b>There are register blocks at 500, 1000 and 60000</b> besides the documented one (sections 4.3 and 12).</li>
  <li><b>Addresses in the document are decimal.</b> "0034" is register 34, sent on the wire as 0x0022. Its
  example frames are hex (section 4.4).</li>
  <li><b>Power factor is ×0.01, not ×0.1</b>, and reactive and apparent power are kvar and kVA, not kW
  (section 6).</li>
  <li><b>Three "no data" values exist, not one:</b> 32766, 32767 and 65535 (section 6.1).</li>
  <li><b>The remote-command value is FF00, not FFFF.</b> The document's text says FFFF; the checksum in its own
  example only fits FF00 (section 8).</li>
  <li><b>The word order of the three 32-bit counters is unclear.</b> The document contradicts itself
  (section 6.2).</li>
  <li><b>Some "reserved" coils and registers are not idle.</b> Four reserved coils read 1 on a stopped set
  (section 5).</li>
  <li><b>Over RS485 a settings write is carried out but not acknowledged.</b> Read the register back to see
  whether it worked (section 9.3).</li>
</ul></div>

<h2 id="s2">2&ensp;Sources and how sure each fact is</h2>
<p>Tables in this document carry these tags. Where a row has no tag column, the content is from SmartGen's
protocol document unless the note says otherwise.</p>
<table class="narrow"><thead><tr><th>Tag</th><th>The fact comes from</th></tr></thead><tbody>{tag_rows}</tbody></table>
<p>"The test unit" is one controller (details on the cover). It was stopped and in Stop mode for every reading,
so nothing here was observed with an engine running. Values it holds are shown so that you can compare them with
your own unit; they are its owner's settings, not defaults.</p>
<p>Requests were sent over RS485 through a Modbus TCP gateway, except where USB is mentioned. Reply times
therefore include the gateway and its WiFi link.</p>

<h2 id="s3">3&ensp;Link and framing</h2>
<table class="narrow"><thead><tr><th>Item</th><th>Value</th><th></th></tr></thead><tbody>
<tr><td>Physical layer</td><td>RS485, two-wire, half duplex</td><td>{tag("D")}</td></tr>
<tr><td>Terminals</td><td>27 RS485−, 28 RS485+, 29 RS485 common</td><td>{tag("M")}</td></tr>
<tr><td>Serial format</td><td>9600 baud, 8 data bits, no parity, 1 stop bit. No other rate is documented</td><td>{tag("D")}{tag("U")}</td></tr>
<tr><td>Protocol</td><td>Modbus RTU, controller is the slave</td><td>{tag("D")}</td></tr>
<tr><td>Slave address</td><td>1 by default; setting no. 49 "Controller Add.", 1 to 254</td><td>{tag("M")}</td></tr>
<tr><td>Checksum</td><td>CRC-16, polynomial 0xA001, start value 0xFFFF, low byte sent first</td><td>{tag("D")}{tag("U")}</td></tr>
<tr><td>Data byte order</td><td>High byte first within each 16-bit register</td><td>{tag("U")}</td></tr>
<tr><td>Termination</td><td>120 Ω at each end of the line where the site needs it</td><td>{tag("D")}</td></tr>
<tr><td>Reply time</td><td>40 to 370 ms through the gateway, growing with the amount read: 88 coils in about
40 ms, 125 registers in about 370 ms</td><td>{tag("U")}</td></tr>
</tbody></table>
<p>Leave at least 3.5 character times of silence (about 4 ms at 9600 baud) between frames, as Modbus RTU
requires. Every read here was answered within 370 ms, gateway included; through a gateway the client's timeout
has to be longer than that for other reasons (appendix B).</p>
<p>The controller's USB port carries the same Modbus requests inside USB HID reports. SmartGen's PC software uses
it. Nothing in this document needs it. {tag("S")}</p>

<h2 id="s4">4&ensp;Function codes, exceptions and address blocks</h2>
<h3>4.1&ensp;Function codes</h3>
<table><thead><tr><th>Code</th><th>Function</th><th>Used for</th><th>Status</th><th></th></tr></thead><tbody>
<tr><td class="n">01</td><td>Read coils</td><td>Alarm and status bits, coils 0–87</td><td>Works</td><td>{tag("D")}{tag("U")}</td></tr>
<tr><td class="n">02</td><td>Read discrete inputs</td><td></td><td>Refused with exception 01</td><td>{tag("U")}</td></tr>
<tr><td class="n">03</td><td>Read holding registers</td><td>Measurements and settings</td><td>Works, up to 125 registers per request</td><td>{tag("D")}{tag("U")}</td></tr>
<tr><td class="n">04</td><td>Read input registers</td><td></td><td>Refused with exception 01</td><td>{tag("U")}</td></tr>
<tr><td class="n">05</td><td>Write single coil</td><td>Remote commands, coils 0–7</td><td>Works</td><td>{tag("D")}</td></tr>
<tr><td class="n">06</td><td>Write single register</td><td>Settings, registers 1000–1158</td><td>Works; not in SmartGen's document</td><td>{tag("S")}{tag("W")}</td></tr>
<tr><td class="n">16</td><td>Write multiple registers</td><td></td><td>Not tried. SmartGen's software never uses it</td><td>{tag("S")}</td></tr>
</tbody></table>

<h3>4.2&ensp;Exception replies</h3>
<p>SmartGen's document says a frame with an unknown command gets no reply. The test unit does reply, with a
standard Modbus exception (function code + 0x80, then one code byte), in about 0.1 s. {tag("U")}</p>
<table class="narrow"><thead><tr><th>Code</th><th>Seen when</th></tr></thead><tbody>
<tr><td class="n">01</td><td>The function is not supported (02 and 04 were tried)</td></tr>
<tr><td class="n">02</td><td>The start address is outside every block: coil 88, register 234, 999, 1182, 59999, 60003</td></tr>
<tr><td class="n">03</td><td>The start address is valid but the request asks for too much: 200 coils from 0, two
registers from 233, 50 registers from 500</td></tr>
</tbody></table>
<p>The split between 02 and 03 is not fully regular: four registers from 60000, which also runs past the end of a
block, was answered with 02.</p>
<p>These were seen through the gateway. They arrive ten times faster than the gateway's own "no reply" exception
(appendix B), so they are taken to come from the controller. That has not been checked on a direct RS485 line.
{tag("I")}</p>

<h3>4.3&ensp;Address blocks</h3>
<p>A scan of the whole 16-bit register range, one register at a time at every tenth address up to 12000 and
every hundredth above, found these blocks and nothing else. A block narrower than the scan step could have been
missed. {tag("U")}</p>
<table><thead><tr><th>Function</th><th>Addresses (decimal)</th><th>Hex</th><th>Content</th><th>Access</th><th>Section</th></tr></thead><tbody>
<tr><td class="n">01</td><td class="n">0–87</td><td class="n">0x0000–0x0057</td><td>Alarm and status bits</td><td>Read</td><td>5</td></tr>
<tr><td class="n">05</td><td class="n">0–7</td><td class="n">0x0000–0x0007</td><td>Remote commands</td><td>Write</td><td>8</td></tr>
<tr><td class="n">03</td><td class="n">0–65</td><td class="n">0x0000–0x0041</td><td>Measurements, clock, counters, versions</td><td>Read</td><td>6</td></tr>
<tr><td class="n">03</td><td class="n">66–74</td><td class="n">0x0042–0x004A</td><td>Read 0; purpose unknown</td><td>Read</td><td>6</td></tr>
<tr><td class="n">03</td><td class="n">75–233</td><td class="n">0x004B–0x00E9</td><td>Settings table, 159 registers (copy of 1000–1158)</td><td>Read</td><td>10</td></tr>
<tr><td class="n">03</td><td class="n">500–549</td><td class="n">0x01F4–0x0225</td><td>Looks like factory defaults for the speed and protection settings</td><td>Read</td><td>12.1</td></tr>
<tr><td class="n">03, 06</td><td class="n">1000–1158</td><td class="n">0x03E8–0x0486</td><td>Settings table, 159 registers</td><td>Read, write</td><td>9, 10</td></tr>
<tr><td class="n">03</td><td class="n">1159–1181</td><td class="n">0x0487–0x049D</td><td>Rest of the sensor curves</td><td>Read; writing not tried</td><td>12.2</td></tr>
<tr><td class="n">03</td><td class="n">60000–60002</td><td class="n">0xEA60–0xEA62</td><td>Read 0; purpose unknown</td><td>Read</td><td>12.3</td></tr>
</tbody></table>
<p>Registers 0 to 233 are one continuous block: a single request may cross from the measurements into the
settings.</p>

<h3>4.4&ensp;Decimal and hex</h3>
<p>SmartGen's tables give addresses in decimal with leading zeros, while its example frames are in hex. "Engine
Running Status" at address 0034 is register 34, which goes on the wire as <code>00 22</code>. Coil 0024 is sent
as <code>00 18</code>. Reading the table values as hex gives wrong registers from address 10 upward. This
document prints both forms wherever it matters. Addresses are zero-based: the number in the table is the number
in the frame.</p>

<h2 id="s5">5&ensp;Status coils (function 01)</h2>
<p>Read with function 01. 1 means active. All 88 can be read in one request (start 0, quantity 88), which returns
11 data bytes; coil <i>n</i> is bit <i>n</i> mod 8 of byte <i>n</i> ÷ 8, least significant bit first. Names are
SmartGen's {tag("D")}; "(digital input)" marks an alarm raised by a switch input and "(sensor)" one raised by an
analogue sensor crossing its threshold.</p>
<table><thead><tr><th>Coil</th><th>Hex</th><th>Meaning</th><th>Note</th></tr></thead><tbody>{coil_html}</tbody></table>
<p>The test unit, stopped in Stop mode with no alarm, returned <code>00 00 00 00 00 08 80 40 00 14 00</code>:
coil 43 (In Stop Mode) and the reserved coils 55, 62, 74 and 76. What those four mean is unknown; they are not
simply unused.</p>

<h2 id="s6">6&ensp;Measurements (function 03)</h2>
<p>Read with function 03. Value = register × scale. Registers 7 to 65 (59 registers) fit in one request. "u16" is
unsigned, "s16" is two's complement. Names, scales and types are SmartGen's {tag("D")} except where the note
says otherwise; the notes are from the test unit {tag("U")}.</p>
<table><thead><tr><th>Reg.</th><th>Hex</th><th>Value</th><th>Scale</th><th>Unit</th><th>Type</th><th>Note</th></tr></thead>
<tbody>{meas_rows()}</tbody></table>

<h3>6.1&ensp;"No data" values</h3>
<p>SmartGen's document names one: 32766 means no valid data, and the controller's own display shows "###".
The test unit also returns two others. Treat all three as "no reading", not as a measurement. {tag("U")}</p>
<table class="narrow"><thead><tr><th>Raw value</th><th>Hex</th><th>Seen in</th></tr></thead><tbody>
<tr><td class="n">32766</td><td class="n">0x7FFE</td><td>Phase angles with no generator voltage</td></tr>
<tr><td class="n">32767</td><td class="n">0x7FFF</td><td>Water temperature and oil pressure with no sensor connected</td></tr>
<tr><td class="n">65535</td><td class="n">0xFFFF</td><td>Sensor resistance registers with no sensor connected</td></tr>
</tbody></table>
<p>For signed registers also discard −32768 (0x8000); it is SmartGen's own example of a signed value and not a
plausible power reading.</p>

<h3>6.2&ensp;The 32-bit counters</h3>
<p>Running hours (42–43), number of starts (46–47) and energy (48–49) each take two registers. SmartGen's
document gives three accounts that do not agree:</p>
<ul>
  <li>The table calls the first register "MSB" and the second "LSB", and note 2 says value = MSB × 65536 + LSB.
  That is high word first.</li>
  <li>The worked example reads 123456 kWh as register 48 = 0xE240 and register 49 = 0x0001. That is low word
  first, the opposite.</li>
  <li>The ranges given are 0–99 for the first register and 0–9999 for the second (hours and starts), which fits
  neither: it suggests value = first × 10000 + second.</li>
</ul>
<p>The test unit has never run, so all six registers read 0 and cannot settle it. The ESPHome project follows
the table (high word first). Until a unit with more than 65535 hours, starts or kWh, or one whose display can
be compared, shows otherwise, treat any reading above 65535 with suspicion. Below 65536 the first two
readings differ only in which register holds the number.</p>

<h2 id="s7">7&ensp;Engine running status</h2>
<p>Register 34 (0x0022). Register 35 holds the seconds left in the statuses that count down. {tag("D")}
Status 0 was confirmed on the test unit. {tag("U")}</p>
<table class="narrow"><thead><tr><th>Value</th><th>Status</th><th>Counts down in register 35</th></tr></thead>
<tbody>{states}</tbody></table>

<h2 id="s8">8&ensp;Remote commands (function 05)</h2>
<p>Each command is one function 05 write with the value <code>FF 00</code>. Send it once; the controller echoes
the request. Check the result by reading the coils afterwards, for example coil 41 after "Auto".</p>
<table class="narrow"><thead><tr><th>Coil</th><th>Command</th><th></th></tr></thead><tbody>
<tr><td class="n">0</td><td>Start the engine</td><td>{tag("D")}</td></tr>
<tr><td class="n">1</td><td>Stop the engine</td><td>{tag("D")}</td></tr>
<tr class="unk"><td class="n">2</td><td>Reserved</td><td>{tag("D")}</td></tr>
<tr><td class="n">3</td><td>Auto mode</td><td>{tag("D")}</td></tr>
<tr><td class="n">4</td><td>Manual mode</td><td>{tag("D")}</td></tr>
<tr><td class="n">5</td><td>Generator switch off (open)</td><td>{tag("D")}</td></tr>
<tr><td class="n">6</td><td>Generator switch on (close)</td><td>{tag("D")}</td></tr>
<tr><td class="n">7</td><td>Fault reset. Not in SmartGen's table; the ESPHome project sends it for its Fault Reset
button. Not re-checked for this document</td><td>{tag("I")}</td></tr>
</tbody></table>
<p><b>FF00, not FFFF.</b> SmartGen's text says the command is active "only when sending FFFFH", and its example
frame shows the bytes <code>01 05 00 03 FF FF 7C 3A</code>. The checksum <code>7C 3A</code> belongs to
<code>01 05 00 03 FF 00</code>; for <code>FF FF</code> it would be <code>3C 7A</code>. So SmartGen's own example
was sent as FF00, the standard Modbus "on" value, and the text is a misprint.</p>
<p>The echo only says that the command arrived. Whether the controller acted on it shows in the coils and in
register 34.</p>

<h2 id="s9">9&ensp;Settings: reading and writing</h2>
<p>None of this is in SmartGen's protocol document. It comes from what SmartGen's own PC software sends
{tag("S")} and from writes made on the test unit {tag("W")}.</p>

<h3>9.1&ensp;Layout</h3>
<p>The controller keeps its parameters in one table of 159 registers. The table appears at two addresses that
return the same values:</p>
<ul>
  <li><b>75–233 (0x004B–0x00E9)</b>, directly after the measurements. Read only, as far as is known: writing
  here has not been tried.</li>
  <li><b>1000–1158</b>. This is where SmartGen's software reads and writes.</li>
</ul>
<p>So a setting read at address <i>A</i> in the low block is written at <b><i>A</i> + 925</b>. Flywheel Teeth,
for example, is read at 0x5F (95) and written at 1020.</p>
<p>Values are raw integers. Settings that the manual shows with one decimal place are stored ×10: Switch On
Delay 50 means 5.0 s, a frequency threshold of 450 means 45.0 Hz, a battery threshold of 330 means 33.0 V.
Timers shown in whole seconds are stored as they are.</p>

<h3>9.2&ensp;Reading</h3>
<p>Function 03, up to 125 registers per request, so the table takes two requests. A request that starts inside
this table and runs past its end is refused with exception 03.</p>

<h3>9.3&ensp;Writing</h3>
<p>Function 06, one register per request, at 1000 + <i>i</i>. SmartGen's software sends one such write for each
value the user changed. There is no "save" command and no multi-register write. While the controller still has
its factory password (1234), no password is asked for.</p>
<div class="box warn">
<h3>Before writing</h3>
<ol>
  <li><b>Only with the set stopped.</b> The manual says to change parameters in standby, or the set may alarm
  or shut down. Read register 34 and write only if it is 0.</li>
  <li><b>Check the range first.</b> Section 10 gives the limits from the manual. Whether the controller itself
  rejects an out-of-range value has not been tested, so do not count on it.</li>
  <li><b>Read the register back</b> at 1000 + <i>i</i> and compare. Over RS485 that is the only confirmation
  there is (below).</li>
  <li><b>Never write register 1084</b> (Controller Address) or <b>1073</b> (password) without meaning to. The
  first takes the controller off its bus address, the second locks the settings.</li>
  <li><b>Write only registers you have identified.</b> The grey rows in section 10 are not understood, and some
  look like factory calibration.</li>
</ol>
</div>
<p><b>Over RS485 the write is carried out but not acknowledged.</b> A normal function 06 reply repeats the
request. On the test unit, five writes sent over RS485 all took effect, and none was acknowledged within the
gateway's 1 s line timeout. Over USB, writes were acknowledged in 245 to 276 ms. Whether the RS485
acknowledgement comes late or never is not known. In practice: send the write, wait, then read the register
back up to three times a few hundred milliseconds apart. Each write took 1.4 to 2.3 s end to end this way.</p>
<p>One lead, not tested: SmartGen's software addresses its settings writes to slave address 0, the Modbus
broadcast address, and its reads to the controller's own address. It may be that only writes sent to address 0
are acknowledged. The writes tested here were sent to address 1 and worked.</p>

<h3>9.4&ensp;Writes made on the test unit</h3>
<table class="keep"><thead><tr><th>Register</th><th>Setting</th><th>Change</th><th>Link</th><th>Acknowledged</th><th>Read back</th></tr></thead><tbody>
<tr><td class="n">1006</td><td>Start Delay</td><td class="n">20 → 25</td><td>USB</td><td>Yes, 276 ms</td><td>25, over USB and RS485</td></tr>
<tr><td class="n">1006</td><td>Start Delay</td><td class="n">25 → 20</td><td>RS485</td><td>No</td><td>20, over RS485 and USB</td></tr>
<tr><td class="n">1008</td><td>Start Attempts</td><td class="n">3 → 4 → 3</td><td>USB</td><td>Yes, 245 and 265 ms</td><td>4, then 3</td></tr>
<tr><td class="n">1015</td><td>Cooling Time</td><td class="n">20 → 21 → 20</td><td>RS485</td><td>No</td><td>21, then 20</td></tr>
<tr><td class="n">1082</td><td>Idle Slope</td><td class="n">10 → 11 → 10</td><td>RS485</td><td>No</td><td>11, then 10</td></tr>
</tbody></table>
<p>Every value was set back afterwards. The Idle Slope write shows that registers late in the table take writes
the same way as the timers at its start.</p>

<h2 id="s10">10&ensp;Settings table</h2>
<p>All 159 registers, in address order. "No." is the parameter number in the user manual's Table 10, and "Range"
and "Default" are that table's limits and factory default as raw register values. "Test unit" is what the test
unit holds. "ESPHome" says whether the ESPHome project lets the setting be changed: <b>Yes</b>, with its
separate settings <b>PIN</b>, or <b>Never</b>.</p>
<p>Rows with an orange bar can stop the set from running or protecting itself if set wrong. Rows with a red bar
should not be written. Grey rows are not identified, or are identified only by inference; their values are
listed so they can be compared with another unit.</p>
<table class="settings"><thead><tr><th>Read<br>hex</th><th>Read<br>dec.</th><th>Write</th><th>Setting</th><th>No.</th>
<th>Range</th><th>Scale</th><th>Default</th><th>Test<br>unit</th><th>Source</th><th>ESPHome</th></tr></thead>
<tbody>{settings_rows()}</tbody></table>
<p>Notes on the table:</p>
<ul>
  <li><b>Start Delay (0x51)</b> is the anchor for the first rows: the controller's own panel shows parameter 1
  as 20 s, the value at 0x51. The timers around it follow the field order of SmartGen's software.</li>
  <li><b>Choke Time (0x50)</b> is placed by SmartGen's software only; it reads 0 on the test unit, which is also
  its default, so the unit neither confirms nor contradicts it.</li>
  <li><b>The password register (0x94)</b> reads 0 on the test unit, whose password is the factory 1234. So it
  does not simply hold the password in the clear, or 0 stands for "unchanged".</li>
  <li><b>Aux inputs</b> are split up: function and delay for inputs 1 to 3 are at 0x85–0x8A, for inputs 4 and 5
  at 0x4B–0x4E, and the active state of inputs 1 to 5 is at 0x6D–0x71.</li>
  <li><b>The sensor curves</b> hold eight points each. The oil pressure curve's last two pressure points fall
  outside the low block and can be read only at 1159 and 1160 (section 12.2).</li>
</ul>

<h2 id="s11">11&ensp;Setting value lists</h2>
<p>From the user manual's Tables 11 to 14. {tag("M")}</p>
{enum_table("Aux Output 1–4 Function (0x7F–0x82)", AUX_OUT)}
{enum_table("Aux Input 1–6 Function (0x85, 0x87, 0x89, 0x4B, 0x4D, 0xBB)", AUX_IN)}
{enum_table("Temperature and Oil Pressure Sensor Type (0xB0, 0xB1)", SENSOR)}
{enum_table("Level sensor curve type (register not identified)", LEVEL)}
<table class="enum kv"><caption>Other settings with named values</caption>
<thead><tr><th>Setting</th><th>Values</th></tr></thead><tbody>
<tr><td>Crank Disconnect Condition (0x95)</td><td>0 speed; 1 speed + generator frequency; 2 speed + oil pressure;
3 speed + generator frequency + oil pressure</td></tr>
<tr><td>Voltage Input Mode (0x9B)</td><td>0 three-phase four-wire; 1 two-phase three-wire; 2 single-phase
two-wire; 3 three-phase three-wire. The manual prints "3" for both of the last two, so 2 for single-phase is
inferred. The test unit holds 2 {tag("I")}</td></tr>
<tr><td>Aux Sensor Reuse (0xB2)</td><td>0 use the terminal as digital input 6; 1 temperature sensor; 2 pressure
sensor; 3 level sensor</td></tr>
<tr><td>Aux Input Active (0x6D–0x71)</td><td>0 active when closed; 1 active when open</td></tr>
<tr><td>Shutdown Inhibit (0x99, 0x9A)</td><td>0 shutdown enabled; 1 inhibited (warning only)</td></tr>
</tbody></table>

<h2 id="s12">12&ensp;Other register blocks</h2>
<h3>12.1&ensp;500–549</h3>
<p>Fifty read-only registers that SmartGen's documents do not mention. Every value that can be matched to a
setting equals the manual's factory default for it, including ones the test unit's owner has changed in the
settings table (its Rated Speed is 1800 there, 1500 here). So this looks like a stored copy of the factory
defaults for the speed-control and protection settings, with default sensor curves. That reading is a guess.
{tag("U")}{tag("I")}</p>
<table><thead><tr><th>Register</th><th>Probably</th><th>Test unit</th><th>Equals manual default</th></tr></thead>
<tbody>{b500_rows()}</tbody></table>
<p>A quirk: a request for all 50 registers at once is refused with exception 03, while 49 from address 500
succeed and register 549 can be read on its own. Writing here has not been tried and there is no reason to.</p>

<h3>12.2&ensp;1159–1181</h3>
<p>The block at 1000 does not stop at 1158, where the low copy ends. It runs on for 23 more registers, which
continue the sensor curves. {tag("U")}{tag("I")}</p>
<table><thead><tr><th>Register</th><th>Probably</th><th>Test unit</th></tr></thead><tbody>
<tr><td class="n">1159–1160</td><td>Oil pressure curve, pressure points 7 and 8 (kPa)</td><td class="n">{extra[0]}, {extra[1]}</td></tr>
<tr><td class="n">1161–1168</td><td>Third curve (aux sensor), resistance points 1–8 (Ω)</td><td class="n">{", ".join(map(str, extra[2:10]))}</td></tr>
<tr><td class="n">1169–1176</td><td>Third curve, value points 1–8</td><td class="n">{", ".join(map(str, extra[10:18]))}</td></tr>
<tr><td class="n">1177–1181</td><td>Not identified; all 65535</td><td class="n">{", ".join(map(str, extra[18:23]))}</td></tr>
</tbody></table>
<p>This matches the manual's "Custom Sensor Curve" setting (no. 105), which offers three curves of eight points:
temperature, pressure and aux. Whether these registers accept writes has not been tried.</p>

<h3>12.3&ensp;60000–60002</h3>
<p>Three registers that read 0, twice, two seconds apart. Purpose unknown. Addresses this high are often used
for commands or passwords, so do not write to them out of curiosity. {tag("U")}</p>

<h2 id="s13">13&ensp;Open questions</h2>
<ul>
  <li><b>Do written settings survive a power cycle?</b> Not checked. SmartGen's software sends no save command,
  which suggests they are stored at once.</li>
  <li><b>How do writes work once the password is changed from 1234?</b> The manual says the password must then
  be entered. How that is done over Modbus is unknown.</li>
  <li><b>Is the RS485 acknowledgement late or missing</b>, and does addressing the write to slave 0 change it?
  (section 9.3)</li>
  <li><b>Does the controller reject out-of-range values?</b> Not tested.</li>
  <li><b>Word order of the 32-bit counters</b> (section 6.2). Needs a unit with real hours or energy on it.</li>
  <li><b>The unidentified settings registers:</b> 0x4F, 0x83–0x84, 0x8B–0x93, 0xA0–0xAF, 0xB3–0xB7 and
  0xBC–0xCB, 49 registers in all. The quickest way to place one is to change a single parameter on the
  controller's front panel and see which register moves.</li>
  <li><b>The sensor curve layout</b> (0xCC–0xE9 and 1159–1176) is inferred from the shape of the values.</li>
  <li><b>Reserved coils 55, 62, 74 and 76</b> read 1 on a stopped set. Meaning unknown.</li>
  <li><b>Register 38</b> reads 1 and <b>register 35</b> reads 1 in Standby. Meaning unknown.</li>
  <li><b>Coil 7 as Fault Reset</b>, and whether writing 0x0000 to a command coil does anything.</li>
  <li><b>Blocks 500–549 and 60000–60002:</b> purpose not confirmed.</li>
  <li><b>Does the low settings copy (75–233) accept writes?</b> Not tried; write at 1000 and up.</li>
  <li><b>Function 16</b> and any function not listed in section 4.1: not tried.</li>
  <li><b>Everything while running.</b> All readings here were taken with the set stopped.</li>
</ul>

<h2 id="sA">A&ensp;Example frames</h2>
<p>Modbus RTU, slave address 1. The last two bytes of each frame are the CRC, low byte first.</p>
{frame("Read the engine running status (register 34)", [
    (rtu("01 03 00 22 00 01"), "Request: function 03, start 0x0022, quantity 1"),
    (rtu("01 03 02 00 00"), "Reply: 2 data bytes, value 0 = Standby"),
])}
{frame("Read all status coils", [
    (rtu("01 01 00 00 00 58"), "Request: function 01, start 0, quantity 88"),
    (rtu("01 01 0B 00 00 00 00 00 08 80 40 00 14 00"), "Reply from the stopped test unit: 11 data bytes"),
])}
{frame("Switch to Auto mode (coil 3)", [
    (rtu("01 05 00 03 FF 00"), "Request: function 05, coil 3, value FF00"),
    (rtu("01 05 00 03 FF 00"), "Reply: the same eight bytes"),
])}
{frame("Set Cooling Time to 21 s (read at 0x5A, written at 1015 = 0x03F7)", [
    (rtu("01 06 03 F7 00 15"), "Request: function 06, register 1015, value 21"),
    (rtu("01 06 03 F7 00 15"), "Reply over USB: the same eight bytes. Over RS485: nothing in time"),
    (rtu("01 03 03 F7 00 01"), "Then read it back: function 03, register 1015, quantity 1"),
    (rtu("01 03 02 00 15"), "Reply: value 21, so the write took effect"),
])}
{frame("Exception replies", [
    (rtu("01 03 00 EA 00 01"), "Request: register 234, which does not exist"),
    (rtu("01 83 02"), "Reply: function 03 + 0x80, exception 02"),
    (rtu("01 04 00 07 00 01"), "Request: function 04, which is not supported"),
    (rtu("01 84 01"), "Reply: exception 01"),
])}

<h2 id="sB">B&ensp;Through a Modbus TCP gateway</h2>
<p>These points are about gateways in general, seen with the one used for this work. They matter because a
gateway changes what a missing reply looks like.</p>
<ul>
  <li><b>A missing reply becomes an exception.</b> When the controller does not answer within the gateway's line
  timeout (1 s here), a Modbus TCP gateway replies with exception 0x0B (gateway target device failed to
  respond), or 0x0A if it has no route. These are not from the controller. A settings write over RS485 ends this
  way every time, although the write worked: treat 0x0A and 0x0B after function 06 as "no acknowledgement,
  outcome unknown" and read the register back.</li>
  <li><b>Exceptions 01, 02 and 03 pass straight through</b> and do mean the controller refused the request.</li>
  <li><b>Use a client reply timeout longer than the gateway's line timeout.</b> 5 s is what SmartGen's software
  uses over TCP. A shorter one makes the client give up, and often close the connection, while the gateway is
  still waiting on the line.</li>
  <li><b>Keep one connection open and reuse it.</b> Gateways accept few clients (four here). Match replies to
  requests by transaction number, so that a late reply to an earlier request is skipped and not mistaken for
  the current one.</li>
  <li><b>One request at a time on the line.</b> With several clients the gateway queues them, so a poll can
  wait behind someone else's request that is timing out.</li>
</ul>

</body></html>
"""
    OUT_HTML.write_text(doc, encoding="utf-8")
    print("wrote", OUT_HTML)
    if len(sys.argv) > 1:
        subprocess.run([sys.argv[1], "--headless", "--no-sandbox", "--disable-gpu", "--no-pdf-header-footer",
                        f"--print-to-pdf={OUT_PDF}", OUT_HTML.as_uri()], check=True)
        print("wrote", OUT_PDF)


if __name__ == "__main__":
    build()
