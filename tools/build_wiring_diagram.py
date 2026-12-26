#!/usr/bin/env python3
"""Draws docs/images/wiring.svg from the pins of the firmware (firmware/src/pins.h).

    python3 tools/build_wiring_diagram.py
"""
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
PINS_H = os.path.join(HERE, "..", "firmware", "src", "pins.h")
OUTPUT = os.path.join(HERE, "..", "docs", "images", "wiring.svg")
EXT_OUTPUT = os.path.join(HERE, "..", "docs", "images", "ext-port.svg")

# The Cardputer Adv, from M5Stack's documentation: https://docs.m5stack.com/en/core/Cardputer-Adv
EXT = {1: "G3", 2: "5V IN", 3: "G4", 4: "GND", 5: "G6", 6: "5V OUT", 7: "G40", 8: "SDA", 9: "G14", 10: "SCL",
       11: "G39", 12: "G13", 13: "G5", 14: "G15"}
GROVE = ("G1", "5V", "G2", "GND")

RED, BLACK, BLUE, ORANGE, GREEN = "#D0342C", "#222222", "#2B6CB0", "#C05A00", "#2F855A"


def firmware_pins():
    with open(PINS_H, encoding="utf-8") as f:
        return f.read()


def read_pins(source):
    return {name: int(value) for name, value in re.findall(r"PIN_(\w+) = (\d+);", source)}


def connections(pins):
    """What goes where: name -> ("EXT", hole number) or ("GROVE", signal)."""
    def place(pin):
        gpio = f"G{pin}"
        for hole, signal in EXT.items():
            if signal == gpio:
                return "EXT", hole
        if gpio in GROVE:
            return "GROVE", gpio
        raise ValueError(f"{gpio} is not on the EXT or Grove connector")

    wires = {"VCC": ("EXT", 6), "GND": ("EXT", 4)}
    for name, pin in (("RES", "TFT_RST"), ("BLK", "TFT_BL"), ("DC", "TFT_DC"), ("SCLK", "SPI_SCK"), ("MOSI", "SPI_MOSI"),
                      ("CS", "TFT_CS"), ("LEFT", "BTN_LEFT"), ("RIGHT", "BTN_RIGHT"), ("MIDDLE", "BTN_MIDDLE"),
                      ("KNOB", "POT")):
        wires[name] = place(pins[pin])
    return wires


def build():
    wires = connections(read_pins(firmware_pins()))
    out = []

    def text(x, y, s, size=17, anchor="start", weight=400, color=BLACK):
        out.append(f'<text x="{x}" y="{y}" font-size="{size}" text-anchor="{anchor}" font-weight="{weight}" fill="{color}">{s}</text>')

    def box(x, y, w, h, fill, radius=12):
        out.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{radius}" fill="{fill}" stroke="#9AA0A6" stroke-width="1.5"/>')

    def wire(color, *points):
        out.append(f'<polyline points="{" ".join(f"{x},{y}" for x, y in points)}" fill="none" stroke="{color}" stroke-width="4" '
                   'stroke-linejoin="round" stroke-linecap="round"/>')

    def dot(x, y, color=BLACK):
        out.append(f'<circle cx="{x}" cy="{y}" r="6" fill="{color}"/>')

    # --- Cardputer: EXT, two rows of seven holes, then Grove
    row = {hole: 190 + 46 * ((hole - 1) // 2) for hole in EXT}
    left, right, middle = 470, 790, 630
    box(440, 130, 380, 660, "#F1F3F5", 18)
    text(middle, 163, "Cardputer Adv: EXT port", 19, "middle", 700)
    used = {hole for kind, hole in wires.values() if kind == "EXT"}
    for hole, signal in EXT.items():
        odd = hole % 2 == 1
        x = left if odd else middle + 5
        free = hole not in used
        out.append(f'<rect x="{x}" y="{row[hole] - 18}" width="155" height="36" rx="6" fill="{"#FFFFFF" if not free else "#E3E5E8"}" stroke="#C5CAD0"/>')
        color = "#7A8087" if free else BLACK
        if odd:
            text(x + 14, row[hole] + 6, hole, 17, "start", 700, color)
            text(x + 144, row[hole] + 6, "leave empty" if free else signal, 15 if free else 17, "end", 400, color)
        else:
            text(x + 141, row[hole] + 6, hole, 17, "end", 700, color)
            text(x + 12, row[hole] + 6, f"{signal}: empty" if free else signal, 15 if free else 17, "start", 400, color)
    text(middle, 565, "Grove port", 19, "middle", 700)
    grove = {signal: 600 + 44 * i for i, signal in enumerate(GROVE)}
    for signal, y in grove.items():
        out.append(f'<rect x="{middle + 5}" y="{y - 17}" width="155" height="34" rx="6" fill="#FFFFFF" stroke="#C5CAD0"/>')
        text(middle + 147, y + 6, signal, 17, "end")

    # --- Screen
    box(40, 60, 230, 470, "#E8F0FA", 18)
    text(62, 505, "2″ screen (DFR0664)", 19, "start", 700)
    top = {"VCC": 92, "GND": 126}
    for name, y in top.items():
        text(255, y + 6, name, 17, "end", 700)
    lane = {"VCC": 860, "GND": 835}  # over the Cardputer, then down its right side
    for name, color in (("VCC", RED), ("GND", BLACK)):
        y, hole = top[name], wires[name][1]
        wire(color, (270, y), (lane[name], y), (lane[name], row[hole]), (right, row[hole]))
    for name in ("RES", "BLK", "DC", "SCLK", "MOSI", "CS"):
        y = row[wires[name][1]]
        text(255, y + 6, name, 17, "end", 700)
        wire(BLUE, (270, y), (left, y))

    # --- Buttons
    buttons = {"RIGHT": (row[12], "▶ Right"), "LEFT": (530, "◀ Left"), "MIDDLE": (650, "● Middle")}
    for y, label in buttons.values():
        out.append(f'<circle cx="1140" cy="{y}" r="44" fill="#FFF3D6" stroke="#9AA0A6" stroke-width="1.5"/>')
        name = label.split(" ", 1)
        text(1140, y + 2, name[0], 22, "middle", 700)
        text(1140, y + 22, name[1], 15, "middle")
    wire(ORANGE, (right, row[wires["RIGHT"][1]]), (1096, buttons["RIGHT"][0]))
    wire(ORANGE, (right, row[wires["LEFT"][1]]), (890, row[wires["LEFT"][1]]), (890, 530), (1096, 530))
    y = grove[wires["MIDDLE"][1]]
    wire(GREEN, (right, y), (975, y), (975, 650), (1096, 650))

    # --- Volume knob, as on the first box: 5 V on lug 1 through the resistor, so that clockwise is louder with
    # POT_REVERSED = true (pins.h)
    box(1080, 770, 120, 130, "#E9E4F5", 14)
    text(1188, 822, "Knob", 17, "end", 700)
    text(1188, 843, "10 kΩ", 15, "end")
    text(1188, 863, "linear", 15, "end")
    lugs = {1: 795, 2: 835, 3: 875}
    for lug, y in lugs.items():
        text(1096, y + 6, lug, 17, "start", 700)
    wire(RED, (right, grove["5V"]), (945, grove["5V"]), (945, lugs[1]), (1080, lugs[1]))
    out.append(f'<rect x="968" y="{lugs[1] - 13}" width="76" height="26" rx="5" fill="#F6E3B4" stroke="{BLACK}" stroke-width="1.5"/>')
    text(1006, lugs[1] + 6, "6.8 kΩ", 16, "middle", 700)
    y = grove[wires["KNOB"][1]]
    wire(GREEN, (right, y), (915, y), (915, lugs[2]), (1080, lugs[2]))

    # --- Common ground
    wire(BLACK, (right, grove["GND"]), (880, grove["GND"]), (880, lugs[3]), (1080, lugs[3]))
    wire(BLACK, (1050, lugs[3]), (1050, 945), (1245, 945), (1245, row[12]), (1184, row[12]))
    dot(1050, lugs[3])
    for y in (530, 650):
        wire(BLACK, (1184, y), (1245, y))
        dot(1245, y)

    # --- Legend
    for i, (color, label) in enumerate(((RED, "5 V"), (BLACK, "Ground (GND)"), (BLUE, "Screen signals"),
                                        (ORANGE, "Left and right buttons"), (GREEN, "Grove signals"))):
        y = 620 + 34 * i
        wire(color, (48, y), (98, y))
        text(112, y + 6, label)
    text(48, 820, "The screen’s pins may be in another order", 15)
    text(48, 841, "on your board: follow the printed names.", 15)
    text(48, 872, "A black dot: the wires are joined.", 15)
    text(48, 903, "On the real Grove plug, the wires are in", 15)
    text(48, 924, "another order: red is 5V, black is GND.", 15)

    head = ('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1280 970" font-family="Helvetica, Arial, sans-serif">\n'
            '<title>Wiring of the Open Story Box</title>\n'
            '<desc>The 2 inch screen goes to the EXT port of the Cardputer Adv. The left and right buttons go to EXT, the middle '
            'button and the volume knob to the Grove port. All of them share the ground.</desc>\n'
            '<rect width="1280" height="970" fill="#FFFFFF"/>\n')
    return head + "\n".join(out) + "\n</svg>\n"


def build_ext():
    """The 14 holes alone, to find hole 4."""
    used = {hole for kind, hole in connections(read_pins(firmware_pins())).values() if kind == "EXT"}
    out = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 760 275" font-family="Helvetica, Arial, sans-serif">',
           "<title>The 14 holes of the EXT port</title>",
           "<desc>Two rows of seven holes. Holes 2, 4, 6 to 14 are in one row, holes 1, 3, 5 to 13 face them. Hole 4 is the ground.</desc>",
           '<rect width="760" height="275" fill="#FFFFFF"/>',
           '<rect x="30" y="52" width="700" height="130" rx="10" fill="#3A3F45"/>']
    for hole, signal in EXT.items():
        x, y = 80 + 100 * ((hole - 1) // 2), 88 if hole % 2 == 0 else 146
        fill = "#FFD23C" if hole == 4 else "#FFFFFF" if hole in used or hole == 6 else "#8B9198"
        out.append(f'<rect x="{x - 19}" y="{y - 19}" width="38" height="38" rx="5" fill="{fill}"/>')
        out.append(f'<text x="{x}" y="{y + 7}" font-size="20" font-weight="700" text-anchor="middle" fill="#222222">{hole}</text>')
        out.append(f'<text x="{x}" y="{40 if hole % 2 == 0 else 206}" font-size="16" text-anchor="middle" fill="#222222">{signal}</text>')
    for y, line in ((236, "Yellow: the only hole that beeps with the black Grove wire. Gray: leave empty."),
                    (258, "Your port may be turned the other way: hole 4 tells you which end is which.")):
        out.append(f'<text x="30" y="{y}" font-size="16" fill="#222222">{line}</text>')
    return "\n".join(out) + "\n</svg>\n"


if __name__ == "__main__":
    for path, svg in ((OUTPUT, build()), (EXT_OUTPUT, build_ext())):
        with open(path, "w", encoding="utf-8") as f:
            f.write(svg)
        print(os.path.relpath(path))
