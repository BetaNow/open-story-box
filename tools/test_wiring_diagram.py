"""The wiring diagram and the wiring guide must say the same thing as the firmware (pins.h).

Run: python3 -m unittest tools/test_wiring_diagram.py
"""
import os
import re
import sys
import unittest
from xml.etree import ElementTree

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build_wiring_diagram as diagram  # noqa: E402

PINS = """
constexpr int PIN_SPI_SCK = 40;    // EXT 7
constexpr int PIN_SPI_MOSI = 14;
constexpr int PIN_TFT_CS = 5;
constexpr int PIN_TFT_DC = 6;
constexpr int PIN_TFT_RST = 3;
constexpr int PIN_TFT_BL = 4;
constexpr int PIN_BTN_LEFT = 15;
constexpr int PIN_BTN_RIGHT = 13;
constexpr int PIN_BTN_MIDDLE = 1;
constexpr int PIN_POT = 2;
"""


class WiringTest(unittest.TestCase):
    def test_reads_the_pins_of_the_firmware(self):
        pins = diagram.read_pins(PINS)
        self.assertEqual(pins["TFT_RST"], 3)
        self.assertEqual(pins["BTN_LEFT"], 15)

    def test_connections_go_to_the_right_holes(self):
        wires = diagram.connections(diagram.read_pins(PINS))
        self.assertEqual(wires["RES"], ("EXT", 1))
        self.assertEqual(wires["SCLK"], ("EXT", 7))
        self.assertEqual(wires["CS"], ("EXT", 13))
        self.assertEqual(wires["LEFT"], ("EXT", 14))
        self.assertEqual(wires["RIGHT"], ("EXT", 12))
        self.assertEqual(wires["VCC"], ("EXT", 6))
        self.assertEqual(wires["MIDDLE"], ("GROVE", "G1"))
        self.assertEqual(wires["KNOB"], ("GROVE", "G2"))

    def test_a_pin_that_is_not_on_a_connector_is_refused(self):
        with self.assertRaises(ValueError):
            diagram.connections(diagram.read_pins(PINS.replace("PIN_TFT_CS = 5", "PIN_TFT_CS = 21")))

    def test_the_published_diagram_is_up_to_date(self):
        with open(diagram.OUTPUT, encoding="utf-8") as f:
            self.assertEqual(f.read(), diagram.build(), "run: python3 tools/build_wiring_diagram.py")
        with open(diagram.EXT_OUTPUT, encoding="utf-8") as f:
            self.assertEqual(f.read(), diagram.build_ext(), "run: python3 tools/build_wiring_diagram.py")

    def test_the_diagram_is_valid_svg_with_a_description(self):
        root = ElementTree.fromstring(diagram.build())
        ns = "{http://www.w3.org/2000/svg}"
        self.assertTrue(root.find(ns + "title").text)
        self.assertIn("6.8 kΩ", "".join(root.itertext()))

    def test_the_guide_lists_the_same_holes(self):
        """Rows of the tables in the guide: | `RES` … | EXT 1 | …"""
        with open(os.path.join(HERE, "..", "docs", "03-wiring.md"), encoding="utf-8") as f:
            guide = f.read()
        wires = diagram.connections(diagram.read_pins(diagram.firmware_pins()))
        names = {"LEFT": "Left button", "RIGHT": "Right button", "MIDDLE": "Middle button", "KNOB": "Middle lug"}
        for name, (connector, hole) in wires.items():
            place = f"EXT {hole}" if connector == "EXT" else f"Grove {hole}"
            pattern = rf"^\| (?:`{name}`|{names.get(name, name)})[^|]*\| {place}\b"
            self.assertRegex(guide, re.compile(pattern, re.M), f"{name} must be on {place}")


    def test_the_knob_turns_the_right_way(self):
        """Clockwise is louder: 5 V on lug 1 goes with POT_REVERSED = true, on lug 3 with false."""
        reversed_ = "POT_REVERSED = true" in diagram.firmware_pins()
        with open(os.path.join(HERE, "..", "docs", "03-wiring.md"), encoding="utf-8") as f:
            five_volts = re.search(r"^\| \w+ lug \((\d)\) \| the 6\.8 kΩ resistor", f.read(), re.M).group(1)
        self.assertEqual(five_volts, "1" if reversed_ else "3")


if __name__ == "__main__":
    unittest.main()
