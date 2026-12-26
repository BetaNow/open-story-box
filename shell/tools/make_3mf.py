"""Puts STL files together in one 3MF, laid out on the build plate, with names and colors.

  python3 -I make_3mf.py -o OUT.3mf [--plate 256] "Name=part.stl:#RRGGBB[+other.stl:#RRGGBB…]" …

Each argument is one object of the plate. Parts joined with "+" are the colors of the same object: they
keep their relative position. The 3MF is a plain one (core specification): it carries no slicer settings.
"""
import argparse
import os
import re
import sys
import zipfile
from xml.sax.saxutils import quoteattr

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from stl import bounding_box, read_stl  # noqa: E402

GAP = 6  # mm between two objects, and around them
CORE = "http://schemas.microsoft.com/3dmanufacturing/core/2015/02"
TYPES = """<?xml version="1.0" encoding="UTF-8"?>
<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">
 <Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>
 <Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/>
</Types>
"""
RELS = """<?xml version="1.0" encoding="UTF-8"?>
<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
 <Relationship Target="/3D/3dmodel.model" Id="rel0" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/>
</Relationships>
"""


def parse(text):
    """"Name=a.stl:#RRGGBB+b.stl:#RRGGBB" -> (name, [(file, color), …])."""
    name, _, parts = text.partition("=")
    files = [tuple(p.rsplit(":", 1)) for p in parts.split("+")]
    if not name or any(len(f) != 2 or not re.fullmatch(r"#[0-9A-Fa-f]{6}", f[1]) for f in files):
        raise ValueError(f"cannot read {text!r}")
    return name, files


def number(v):
    s = f"{v:.5f}".rstrip("0").rstrip(".")
    return "0" if s == "-0" else s


def mesh_xml(triangles):
    index, vertices, faces = {}, [], []
    for t in triangles:
        ids = []
        for p in t:
            key = tuple(number(v) for v in p)
            if key not in index:
                index[key] = len(vertices)
                vertices.append(key)
            ids.append(index[key])
        if len(set(ids)) == 3:
            faces.append(ids)
    out = ["   <mesh>\n    <vertices>\n"]
    out += [f'     <vertex x="{x}" y="{y}" z="{z}"/>\n' for x, y, z in vertices]
    out.append("    </vertices>\n    <triangles>\n")
    out += [f'     <triangle v1="{a}" v2="{b}" v3="{c}"/>\n' for a, b, c in faces]
    out.append("    </triangles>\n   </mesh>\n")
    return "".join(out)


def layout(sizes, plate):
    """Places rectangles in rows, deepest first. Returns their corners, centered on the plate, or None."""
    order = sorted(range(len(sizes)), key=lambda i: -sizes[i][1])
    places, x, y, row = [None] * len(sizes), GAP, GAP, 0
    for i in order:
        w, d = sizes[i]
        if x + w + GAP > plate:
            x, y, row = GAP, y + row + GAP, 0
        if x + w + GAP > plate or y + d + GAP > plate:
            return None
        places[i] = (x, y)
        x, row = x + w + GAP, max(row, d)
    right = max(p[0] + s[0] for p, s in zip(places, sizes))
    back = max(p[1] + s[1] for p, s in zip(places, sizes))
    dx, dy = (plate - right - GAP) / 2, (plate - back - GAP) / 2
    return [(p[0] + dx, p[1] + dy) for p in places]


def build(objects, plate):
    """XML of the model, from [(name, [(file, color), …]), …]."""
    colors, meshes, groups, sizes, corners = [], [], [], [], []
    for name, files in objects:
        first = len(meshes)
        points = []
        for file, color in files:
            triangles = read_stl(file)
            if not triangles:
                raise ValueError(f"{file}: no triangles")
            points += bounding_box(triangles)
            part = os.path.splitext(os.path.basename(file))[0]
            meshes.append(f'  <object id="{len(meshes) + 2}" type="model" name={quoteattr(part)} pid="1" pindex="{len(colors)}">\n'
                          + mesh_xml(triangles) + "  </object>\n")
            colors.append((part, color))
        lo = [min(p[i] for p in points) for i in range(3)]
        hi = [max(p[i] for p in points) for i in range(3)]
        groups.append((name, range(first + 2, len(meshes) + 2)))
        sizes.append((hi[0] - lo[0], hi[1] - lo[1]))
        corners.append(lo)
    places = layout(sizes, plate)
    if places is None:
        raise ValueError(f"does not fit on a {plate:g} mm plate")
    out = [f'<?xml version="1.0" encoding="UTF-8"?>\n<model unit="millimeter" xml:lang="en-US" xmlns="{CORE}">\n'
           ' <metadata name="Title">Open Story Box</metadata>\n'
           ' <metadata name="LicenseTerms">CC BY-NC-SA 4.0</metadata>\n <resources>\n  <basematerials id="1">\n']
    out += [f'   <base name={quoteattr(part)} displaycolor="{color.upper()}FF"/>\n' for part, color in colors]
    out.append("  </basematerials>\n")
    out += meshes
    items = []
    for k, (name, ids) in enumerate(groups):
        group = len(meshes) + 2 + k
        out.append(f'  <object id="{group}" type="model" name={quoteattr(name)}>\n   <components>\n')
        out += [f'    <component objectid="{i}"/>\n' for i in ids]
        out.append("   </components>\n  </object>\n")
        move = " ".join(number(places[k][i] - corners[k][i]) for i in (0, 1)) + " " + number(-corners[k][2])
        items.append(f'  <item objectid="{group}" transform="1 0 0 0 1 0 0 0 1 {move}"/>\n')
    return "".join(out + [" </resources>\n <build>\n"] + items + [" </build>\n</model>\n"])


def main(argv=None):
    p = argparse.ArgumentParser(description="Puts STL files together in one 3MF")
    p.add_argument("-o", "--output", required=True)
    p.add_argument("--plate", type=float, default=256)
    p.add_argument("objects", nargs="+", metavar="NAME=FILE:COLOR")
    args = p.parse_args(argv)
    try:
        model = build([parse(o) for o in args.objects], args.plate)
    except (OSError, ValueError) as err:
        print(f"FAILED {args.output}: {err}", file=sys.stderr)
        return 1
    with zipfile.ZipFile(args.output, "w", zipfile.ZIP_DEFLATED) as z:
        for name, content in (("[Content_Types].xml", TYPES), ("_rels/.rels", RELS), ("3D/3dmodel.model", model)):
            info = zipfile.ZipInfo(name)  # fixed date: the same parts always give the same file
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, content)
    print(f"OK {args.output}: {len(args.objects)} objects")
    return 0


if __name__ == "__main__":
    sys.exit(main())
