"""Tests for build_installer.py: the files of the web installer.

Run: python3 -m unittest tools/test_build_installer.py
"""
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(HERE, "build_installer.py")


class BuildInstallerTest(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)
        d = self.dir.name
        for name in ("firmware", "wiring"):
            os.mkdir(os.path.join(d, name))
            for part, content in (("bootloader", b"\xe9B" * 50), ("partitions", b"\xaaP" * 40), ("firmware", b"\xe9" + name.encode() * 300)):
                with open(os.path.join(d, name, part + ".bin"), "wb") as f:
                    f.write(content)
        with open(os.path.join(d, "boot_app0.bin"), "wb") as f:
            f.write(b"APP0" * 4)
        self.out = os.path.join(d, "out")

    def build(self, expected=0):
        d = self.dir.name
        r = subprocess.run([sys.executable, SCRIPT, "--out", self.out, "--firmware-dir", os.path.join(d, "firmware"),
                            "--wiring-dir", os.path.join(d, "wiring"), "--boot-app0", os.path.join(d, "boot_app0.bin")],
                           capture_output=True, text=True)
        self.assertEqual(r.returncode, expected, r.stderr)
        return r

    def read(self, name, mode="r"):
        with open(os.path.join(self.out, name), mode, **({} if "b" in mode else {"encoding": "utf-8"})) as f:
            return f.read()

    def version(self):
        with open(os.path.join(HERE, "..", "firmware", "platformio.ini"), encoding="utf-8") as f:
            return re.search(r'FW_VERSION=\\"([^\\]+)\\"', f.read()).group(1)

    def test_manifests(self):
        self.build()
        for name in ("story-box", "wiring-test"):
            m = json.loads(self.read(name + ".json"))
            self.assertEqual(m["version"], self.version())
            self.assertTrue(m["new_install_prompt_erase"])
            build, = m["builds"]
            self.assertEqual(build["chipFamily"], "ESP32-S3")
            part, = build["parts"]
            self.assertEqual(part["offset"], 0)
            self.assertTrue(os.path.exists(os.path.join(self.out, part["path"])))

    def test_one_file_with_every_part_at_its_place(self):
        self.build()
        path = json.loads(self.read("story-box.json"))["builds"][0]["parts"][0]["path"]
        data = self.read(path, "rb")
        for offset, start in ((0, b"\xe9B"), (0x8000, b"\xaaP"), (0xE000, b"APP0"), (0x10000, b"\xe9firmware")):
            self.assertEqual(data[offset:offset + len(start)], start, hex(offset))
        self.assertEqual(set(data[100:0x8000]), {0xFF})  # empty flash between the parts

    def test_update_file_is_the_program_alone(self):
        self.build()
        name, = [n for n in os.listdir(self.out) if n.endswith("-update.bin")]
        self.assertIn(self.version(), name)
        self.assertTrue(self.read(name, "rb").startswith(b"\xe9firmware"))

    def test_checksums(self):
        self.build()
        lines = self.read("SHA256SUMS.txt").splitlines()
        self.assertEqual(len(lines), 3)
        for line in lines:
            digest, name = line.split("  ")
            self.assertEqual(hashlib.sha256(self.read(name, "rb")).hexdigest(), digest)

    def test_page(self):
        self.build()
        page = self.read("index.html")
        self.assertIn(self.version(), page)
        self.assertNotIn("%", re.sub(r"\d%", "", page.split("<body")[1]), "a placeholder is left")
        self.assertIn(f"open-story-box/tree/v{self.version()}", page)  # GPL: the source of this very program
        self.assertRegex(page, r"esp-web-tools@\d+\.\d+\.\d+/")  # exact version
        for manifest in ("story-box.json", "wiring-test.json"):
            self.assertIn(f'manifest="{manifest}"', page)
        self.assertEqual(page.count('slot="activate"'), 2)
        # Safari, Firefox before 2026, iPhone…: say what to use instead of showing nothing
        self.assertEqual(page.count('slot="unsupported"'), 2)
        self.assertEqual(page.count('slot="not-allowed"'), 2)

    def test_the_parents_notice_can_be_read_and_printed_online(self):
        self.build()
        self.assertIn("Press ● once, then hold ● for 5 seconds", self.read("parents-notice.html"))

    def test_missing_program_is_an_error(self):
        os.remove(os.path.join(self.dir.name, "firmware", "firmware.bin"))
        self.assertIn("pio run", self.build(expected=1).stderr)

    def test_program_too_big_for_its_place_is_an_error(self):
        with open(os.path.join(self.dir.name, "firmware", "partitions.bin"), "wb") as f:
            f.write(b"P" * 0x7000)
        self.assertIn("overlap", self.build(expected=1).stderr)


if __name__ == "__main__":
    unittest.main()
