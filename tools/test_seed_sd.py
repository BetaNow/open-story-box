"""Tests of tools/seed_sd.py. Run: python3 -m unittest tools/test_seed_sd.py"""
import json
import os
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import seed_sd  # noqa: E402

SCRIPT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "seed_sd.py")


class TitleFromFilename(unittest.TestCase):
    def test_track_number_dash(self):
        self.assertEqual(seed_sd.title_from_filename("03 - The fox story.mp3"), "The fox story")

    def test_track_number_underscores(self):
        self.assertEqual(seed_sd.title_from_filename("12_the_three_pigs.MP3"), "the three pigs")

    def test_track_number_dot(self):
        self.assertEqual(seed_sd.title_from_filename("7. The wolf.mp3"), "The wolf")

    def test_decomposed_accents_are_composed(self):
        self.assertEqual(seed_sd.title_from_filename("e\u0301te\u0301.mp3"), "\u00e9t\u00e9")

    def test_plain_name(self):
        self.assertEqual(seed_sd.title_from_filename("  Goldilocks' bears  .mp3"), "Goldilocks' bears")


class Seed(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.src = os.path.join(self.tmp.name, "mp3")
        self.card = os.path.join(self.tmp.name, "card")
        os.makedirs(self.src)
        os.makedirs(self.card)
        for name in ["02 - The wolf.mp3", "01 - The fox.mp3", "notes.txt"]:
            with open(os.path.join(self.src, name), "wb") as f:
                f.write(b"ID3" + name.encode())

    def tearDown(self):
        self.tmp.cleanup()

    def run_seed(self, *extra):
        return subprocess.run([sys.executable, SCRIPT, self.src, self.card, *extra],
                              capture_output=True, text=True, check=True)

    def stories(self):
        order = json.load(open(os.path.join(self.card, "order.json")))
        titles = [json.load(open(os.path.join(self.card, "stories", i, "info.json")))["title"] for i in order]
        return order, titles

    def test_creates_stories_in_filename_order(self):
        self.run_seed()
        order, titles = self.stories()
        self.assertEqual(titles, ["The fox", "The wolf"])
        for i in order:
            self.assertRegex(i, r"^[0-9a-f]{8}$")
            with open(os.path.join(self.card, "stories", i, "audio.mp3"), "rb") as f:
                self.assertTrue(f.read().startswith(b"ID3"))

    def test_second_run_adds_nothing_twice(self):
        self.run_seed()
        self.run_seed()
        order, titles = self.stories()
        self.assertEqual(titles, ["The fox", "The wolf"])

    def test_keeps_existing_order_and_appends(self):
        os.makedirs(os.path.join(self.card, "stories", "0000002a"))
        with open(os.path.join(self.card, "stories", "0000002a", "audio.mp3"), "wb") as f:
            f.write(b"x")
        with open(os.path.join(self.card, "stories", "0000002a", "info.json"), "w") as f:
            json.dump({"title": "Already there"}, f)
        with open(os.path.join(self.card, "order.json"), "w") as f:
            json.dump(["0000002a"], f)
        self.run_seed()
        order, titles = self.stories()
        self.assertEqual(order[0], "0000002a")
        self.assertEqual(titles, ["Already there", "The fox", "The wolf"])

    def test_cover_test_on_first_story(self):
        self.run_seed("--cover-test")
        order, _ = self.stories()
        cover = os.path.join(self.card, "stories", order[0], "cover.rgb")
        self.assertEqual(os.path.getsize(cover), 240 * 240 * 2)
        self.assertFalse(os.path.exists(os.path.join(self.card, "stories", order[1], "cover.rgb")))

    def test_info_json_is_utf8(self):
        with open(os.path.join(self.src, "03 - L\u2019\u00e9t\u00e9.mp3"), "wb") as f:
            f.write(b"ID3")
        self.run_seed()
        _, titles = self.stories()
        self.assertIn("L\u2019\u00e9t\u00e9", titles)


if __name__ == "__main__":
    unittest.main()
