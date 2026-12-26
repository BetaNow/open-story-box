"""Tests for shell/tools/stl.py (reading, writing, checking and comparing STL files)."""
import contextlib
import io
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools"))
import stl  # noqa: E402


def cube(side=10.0, dx=0.0, dy=0.0, dz=0.0):
    """12 triangles of a closed cube, lowest corner at (dx, dy, dz)."""
    s = side
    p = [(dx + x * s, dy + y * s, dz + z * s) for x in (0, 1) for y in (0, 1) for z in (0, 1)]
    # indices: 0 (0,0,0) 1 (0,0,1) 2 (0,1,0) 3 (0,1,1) 4 (1,0,0) 5 (1,0,1) 6 (1,1,0) 7 (1,1,1)
    faces = [
        (0, 2, 6), (0, 6, 4),  # bottom z=0
        (1, 5, 7), (1, 7, 3),  # top z=1
        (0, 4, 5), (0, 5, 1),  # y=0
        (2, 3, 7), (2, 7, 6),  # y=1
        (0, 1, 3), (0, 3, 2),  # x=0
        (4, 6, 7), (4, 7, 5),  # x=1
    ]
    return [(p[a], p[b], p[c]) for a, b, c in faces]


class TestStl(unittest.TestCase):
    def test_cube_is_closed_and_bounded(self):
        t = cube()
        self.assertTrue(stl.is_closed(t))
        self.assertEqual(stl.bounding_box(t), ((0.0, 0.0, 0.0), (10.0, 10.0, 10.0)))

    def test_open_cube(self):
        t = cube()
        no_top = t[:2] + t[4:]
        self.assertFalse(stl.is_closed(no_top))

    def test_binary_round_trip(self):
        t = cube(dx=-5.5)
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, "cube.stl")
            stl.write_binary(path, t)
            back = stl.read_stl(path)
        self.assertEqual(len(back), len(t))
        for a, b in zip(t, back):
            for pa, pb in zip(a, b):
                for va, vb in zip(pa, pb):
                    self.assertAlmostEqual(va, vb, delta=1e-5)

    def test_read_ascii(self):
        text = (
            "solid sample\n facet normal 0 0 1\n  outer loop\n"
            "   vertex 0 0 0\n   vertex 1 0 0\n   vertex 0 1 0\n"
            "  endloop\n endfacet\nendsolid sample\n"
        )
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, "a.stl")
            with open(path, "w") as f:
                f.write(text)
            t = stl.read_stl(path)
        self.assertEqual(t, [((0.0, 0.0, 0.0), (1.0, 0.0, 0.0), (0.0, 1.0, 0.0))])

    def test_components_on_bed(self):
        # two separate cubes: one on the build plate, one floating at 5 mm
        t = cube() + cube(dx=20, dz=5)
        self.assertEqual(len(stl.components(t)), 2)
        self.assertFalse(stl.all_on_bed(t))
        self.assertTrue(stl.all_on_bed(cube() + cube(dx=20)))

    def test_extract_keeps_the_middle(self):
        far = ((0.0, 99.0, 0.0), (1.0, 100.0, 0.0), (0.0, 101.0, 1.0))
        t = cube(dx=-5, dy=-5, dz=-5) + [far]
        kept = stl.extract(t, -45, 45)
        self.assertEqual(len(kept), 12)
        self.assertNotIn(far, kept)


class TestCompare(unittest.TestCase):
    def compare(self, a, b, *options):
        """Exit code and output of `stl.py compare`."""
        with tempfile.TemporaryDirectory() as d:
            paths = [os.path.join(d, n) for n in ("a.stl", "b.stl")]
            for path, triangles in zip(paths, (a, b)):
                stl.write_binary(path, triangles)
            out = io.StringIO()
            with contextlib.redirect_stdout(out), contextlib.redirect_stderr(out):
                code = stl.main(["compare", *paths, *options])
        return code, out.getvalue()

    def test_identical_parts(self):
        self.assertEqual(self.compare(cube(), cube())[0], 0)

    def test_same_part_with_triangles_in_another_order(self):
        self.assertEqual(self.compare(cube(), list(reversed(cube())))[0], 0)

    def test_shifted_part(self):
        code, out = self.compare(cube(), cube(dx=0.1))
        self.assertEqual(code, 1)
        self.assertIn("bounding box", out)

    def test_same_box_other_volume(self):
        cavity = [(a, c, b) for a, b, c in cube(side=5, dx=2, dy=2, dz=2)]  # faces turned inward
        code, out = self.compare(cube(), cube() + cavity)
        self.assertEqual(code, 1)
        self.assertIn("volume", out)

    def test_tolerance_option(self):
        self.assertEqual(self.compare(cube(), cube(dx=0.1), "--tolerance", "0.2")[0], 0)


if __name__ == "__main__":
    unittest.main()
