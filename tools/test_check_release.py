"""Tests for check_release.py: what must never reach the public repository.

Run: python3 -m unittest tools/test_check_release.py
"""
import os
import struct
import subprocess
import sys
import tempfile
import unittest

SCRIPT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "check_release.py")


def jpeg(*segments):
    """A minimal JPEG: start marker, the given APPn segments, start of scan."""
    out = b"\xff\xd8"
    for marker, payload in segments:
        out += bytes([0xFF, marker]) + struct.pack(">H", len(payload) + 2) + payload
    return out + b"\xff\xda\x00\x02\xff\xd9"


class CheckReleaseTest(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)
        self.tree = os.path.join(self.dir.name, "tree")
        os.mkdir(self.tree)
        self.words = os.path.join(self.dir.name, "private.txt")
        with open(self.words, "w", encoding="utf-8") as f:
            f.write("# one word per line\nZébulon\nsecret@example.org\n")

    def put(self, name, content):
        path = os.path.join(self.tree, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "wb") as f:
            f.write(content if isinstance(content, bytes) else content.encode("utf-8"))

    def run_check(self, words=True):
        cmd = [sys.executable, SCRIPT]
        if words:
            cmd += ["--private-words", self.words]
        r = subprocess.run(cmd + [self.tree], capture_output=True, text=True)
        return r.returncode, r.stdout + r.stderr

    def assert_reported(self, *parts):
        code, out = self.run_check()
        self.assertEqual(code, 1, out)
        for part in parts:
            self.assertIn(part, out)

    def test_accepts_clean_english_tree(self):
        self.put("README.md", "# Open Story Box\n\nA story player for young children.\n")
        self.put("src/main.cpp", "// Reads the volume knob.\nint main() { return 0; }\n")
        self.put("photo.jpg", jpeg((0xE0, b"JFIF\x00\x01\x01\x00\x00\x01\x00\x01\x00\x00")))
        code, out = self.run_check()
        self.assertEqual(code, 0, out)

    def test_finds_private_word_with_line(self):
        self.put("docs/a.md", "Hello\nfor Zébulon\n")
        self.assert_reported("docs/a.md:2:", "private word")

    def test_ignores_case_and_accents_of_a_private_word(self):
        self.put("docs/a.md", "zebulon\n")
        self.assert_reported("docs/a.md:1:")

    def test_does_not_print_the_private_word_itself(self):
        self.put("docs/a.md", "Zébulon\n")
        _, out = self.run_check()
        self.assertNotIn("bulon", out)

    def test_finds_private_word_in_a_file_name(self):
        self.put("stl/zebulon.stl", b"solid")
        self.assert_reported("file name")

    def test_reports_binary_match(self):
        self.put("firmware.bin", b"\x00\x01\x02Z\xc3\xa9bulon\x00\xff")
        self.assert_reported("firmware.bin", "private word")

    def test_finds_lan_address(self):
        self.put("a.md", "Open http://192.168.1.42 now\n")  # check-release: allow
        self.assert_reported("a.md:1:", "home network address")

    def test_finds_home_folder(self):
        self.put("a.stl", b"\x00\x00/Users/someone/project\x00")  # check-release: allow
        self.assert_reported("a.stl", "home folder")

    def test_finds_french_sentence(self):
        self.put("a.cpp", "// Lit la carte et prépare la liste des histoires.\n")
        self.assert_reported("a.cpp:1:", "French")

    def test_finds_unaccented_french_identifier(self):
        self.put("a.scad", "hauteur_boite = 40;\n")
        self.assert_reported("a.scad:1:", "French")

    def test_ignores_web_addresses(self):
        self.put("a.md", "See https://example.org/les-cartes-et-la-boite.htm today\n")
        code, out = self.run_check()
        self.assertEqual(code, 0, out)

    def test_line_marker_allows_french_on_purpose(self):
        self.put("a.cpp", 'check("Hélène et les garçons");  // check-release: allow\n')
        code, out = self.run_check()
        self.assertEqual(code, 0, out)

    def test_finds_exif_in_jpeg(self):
        self.put("p.jpg", jpeg((0xE0, b"JFIF\x00"), (0xE1, b"Exif\x00\x00MM\x00*")))
        self.assert_reported("p.jpg", "metadata")

    def test_finds_exif_in_webp_and_text_in_png(self):
        self.put("p.webp", b"RIFF\x1c\x00\x00\x00WEBPEXIF\x04\x00\x00\x00abcd")
        chunk = struct.pack(">I", 4) + b"tEXt" + b"a\x00bc" + b"\x00" * 4
        self.put("p.png", b"\x89PNG\r\n\x1a\n" + chunk)
        self.assert_reported("p.webp", "p.png")

    def test_finds_forbidden_files(self):
        self.put("tools/__pycache__/a.pyc", b"\x00")
        self.put("shell/ref/board.stl", b"solid")
        self.assert_reported("a.pyc", "shell/ref/board.stl", "forbidden file")

    def test_reads_inside_3mf(self):
        import zipfile
        path = os.path.join(self.tree, "box.3mf")
        with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
            z.writestr("3D/3dmodel.model", "<model>Zébulon</model>")
        self.assert_reported("box.3mf", "3D/3dmodel.model", "private word")

    def test_finds_the_age_of_a_child(self):
        self.put("a.cpp", "// a 4 year old would not understand\n")  # check-release: allow
        self.put("b.md", "Made for a 5-year-old.\n")  # check-release: allow
        self.assert_reported("a.cpp:1:", "b.md:1:", "age")

    def test_reads_a_folder_that_git_ignores(self):
        """dist/ is ignored by git, and it is exactly what gets published."""
        subprocess.run(["git", "init", "-q", self.tree], check=True)
        self.put(".gitignore", "dist/\n")
        self.put("dist/program.bin", b"\x00\x00/Users/someone/project\x00")  # check-release: allow
        r = subprocess.run([sys.executable, SCRIPT, os.path.join(self.tree, "dist")], capture_output=True, text=True)
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn("program.bin", r.stdout)

    def test_nothing_to_check_is_an_error(self):
        code, out = self.run_check()
        self.assertEqual(code, 2, out)

    def test_missing_private_word_file_is_an_error(self):
        r = subprocess.run([sys.executable, SCRIPT, "--private-words", self.words + ".nope", self.tree],
                           capture_output=True, text=True)
        self.assertEqual(r.returncode, 2)


if __name__ == "__main__":
    unittest.main()
