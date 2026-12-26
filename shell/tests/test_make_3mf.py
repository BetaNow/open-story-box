"""Tests for make_3mf.py: ready-to-print files that any slicer can open."""
import os
import struct
import subprocess
import sys
import tempfile
import unittest
import zipfile
from xml.etree import ElementTree

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(HERE, "..", "tools", "make_3mf.py")
CORE = "{http://schemas.microsoft.com/3dmanufacturing/core/2015/02}"


def box_stl(path, size, at=(0, 0, 0)):
    """A closed box, written as a binary STL."""
    (x, y, z), (a, b, c) = size, at
    p = [(a + i * x, b + j * y, c + k * z) for i in (0, 1) for j in (0, 1) for k in (0, 1)]
    quads = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
    triangles = [(p[q[0]], p[q[i]], p[q[i + 1]]) for q in quads for i in (1, 2)]
    with open(path, "wb") as f:
        f.write(b"\0" * 80 + struct.pack("<I", len(triangles)))
        for t in triangles:
            f.write(struct.pack("<12fH", 0, 0, 0, *t[0], *t[1], *t[2], 0))


class Make3mfTest(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)
        d = self.dir.name
        box_stl(os.path.join(d, "body.stl"), (100, 80, 30), (-50, -40, 0))
        box_stl(os.path.join(d, "inlay.stl"), (20, 10, 1), (-10, -5, 0))
        box_stl(os.path.join(d, "handle.stl"), (60, 30, 12), (200, 300, 5))
        self.out = os.path.join(d, "box.3mf")

    def run_tool(self, *args):
        return subprocess.run([sys.executable, "-I", SCRIPT, "-o", self.out, *args], cwd=self.dir.name,
                              capture_output=True, text=True)

    def make(self):
        r = self.run_tool("Body=body.stl:#808080+inlay.stl:#FFFFFF", "Handle=handle.stl:#404040")
        self.assertEqual(r.returncode, 0, r.stderr)
        with zipfile.ZipFile(self.out) as z:
            self.assertIsNone(z.testzip())
            return ElementTree.fromstring(z.read("3D/3dmodel.model")), z.namelist(), b"".join(z.read(n) for n in z.namelist())

    def test_archive_has_what_slicers_need(self):
        model, names, _ = self.make()
        self.assertEqual(sorted(names), ["3D/3dmodel.model", "[Content_Types].xml", "_rels/.rels"])
        self.assertEqual(model.get("unit"), "millimeter")

    def test_one_named_object_per_part_and_colors_kept_together(self):
        model, _, _ = self.make()
        objects = {o.get("id"): o for o in model.iter(CORE + "object")}
        items = [objects[i.get("objectid")] for i in model.iter(CORE + "item")]
        self.assertEqual([o.get("name") for o in items], ["Body", "Handle"])
        parts = [objects[c.get("objectid")].get("name") for c in items[0].iter(CORE + "component")]
        self.assertEqual(parts, ["body", "inlay"])
        # the two colors of the body keep their relative place: no transform of their own
        self.assertTrue(all(c.get("transform") is None for c in items[0].iter(CORE + "component")))

    def test_colors(self):
        model, _, _ = self.make()
        self.assertEqual([b.get("displaycolor") for b in model.iter(CORE + "base")], ["#808080FF", "#FFFFFFFF", "#404040FF"])
        used = [o.get("pindex") for o in model.iter(CORE + "object") if o.find(CORE + "mesh") is not None]
        self.assertEqual(used, ["0", "1", "2"])

    def test_parts_lie_on_the_plate_without_overlapping(self):
        model, _, _ = self.make()
        objects = {o.get("id"): o for o in model.iter(CORE + "object")}
        boxes = []
        for item in model.iter(CORE + "item"):
            t = [float(v) for v in item.get("transform").split()]
            points = [(float(v.get("x")) + t[9], float(v.get("y")) + t[10], float(v.get("z")) + t[11])
                      for c in objects[item.get("objectid")].iter(CORE + "component")
                      for v in objects[c.get("objectid")].iter(CORE + "vertex")]
            lo, hi = [min(p[i] for p in points) for i in range(3)], [max(p[i] for p in points) for i in range(3)]
            self.assertAlmostEqual(lo[2], 0, places=3)
            self.assertTrue(0 <= lo[0] and hi[0] <= 256 and 0 <= lo[1] and hi[1] <= 256, (lo, hi))
            boxes.append((lo, hi))
        (a, b), (c, d) = boxes
        self.assertTrue(b[0] <= c[0] or d[0] <= a[0] or b[1] <= c[1] or d[1] <= a[1], boxes)

    def test_vertices_are_shared(self):
        model, _, _ = self.make()
        self.assertEqual(len(next(model.iter(CORE + "mesh")).find(CORE + "vertices")), 8)

    def test_no_path_nor_date_and_always_the_same_bytes(self):
        _, _, content = self.make()
        self.assertNotIn(self.dir.name.encode(), content)
        with open(self.out, "rb") as f:
            first = f.read()
        self.make()
        with open(self.out, "rb") as f:
            self.assertEqual(first, f.read())

    def test_too_many_parts_for_the_plate_is_an_error(self):
        r = self.run_tool(*[f"Body{i}=body.stl:#808080" for i in range(9)])
        self.assertEqual(r.returncode, 1)
        self.assertIn("does not fit", r.stderr)


if __name__ == "__main__":
    unittest.main()
