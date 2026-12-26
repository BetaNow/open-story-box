"""Reads, writes, checks and compares STL files, with no external dependency.

Command line:
  python3 -I stl.py check FILE [--max 256] [--inside OTHER.stl] [--on-bed]
  python3 -I stl.py extract SOURCE DEST --y MIN MAX
  python3 -I stl.py compare A B [--tolerance 0.001]
Exit code 0 means all is well.
"""
import argparse
import struct
import sys
from collections import Counter


def read_stl(path):
    """List of triangles ((x, y, z), (x, y, z), (x, y, z)), from a binary or ASCII STL."""
    with open(path, "rb") as f:
        data = f.read()
    if len(data) >= 84:
        n = struct.unpack_from("<I", data, 80)[0]
        if 84 + 50 * n == len(data):
            triangles = []
            for i in range(n):
                v = struct.unpack_from("<12f", data, 84 + 50 * i)
                triangles.append(((v[3], v[4], v[5]), (v[6], v[7], v[8]), (v[9], v[10], v[11])))
            return triangles
    vertices = []
    for line in data.decode("utf-8", errors="replace").splitlines():
        words = line.split()
        if len(words) == 4 and words[0] == "vertex":
            vertices.append(tuple(float(w) for w in words[1:]))
    return [tuple(vertices[i:i + 3]) for i in range(0, len(vertices) - 2, 3)]


def write_binary(path, triangles):
    with open(path, "wb") as f:
        f.write(b"\0" * 80)
        f.write(struct.pack("<I", len(triangles)))
        for a, b, c in triangles:
            f.write(struct.pack("<12fH", 0, 0, 0, *a, *b, *c, 0))


def bounding_box(triangles):
    """((xmin, ymin, zmin), (xmax, ymax, zmax))."""
    points = [p for t in triangles for p in t]
    return (
        tuple(min(p[i] for p in points) for i in range(3)),
        tuple(max(p[i] for p in points) for i in range(3)),
    )


def is_closed(triangles, precision=1e-4):
    """True if every edge is shared by exactly two triangles."""
    def key(p):
        return tuple(round(v / precision) for v in p)

    edges = Counter()
    for t in triangles:
        k = [key(p) for p in t]
        for i in range(3):
            a, b = k[i], k[(i + 1) % 3]
            if a != b:
                edges[(min(a, b), max(a, b))] += 1
    return bool(edges) and all(n == 2 for n in edges.values())


def components(triangles, precision=1e-4):
    """Groups of triangles linked by their vertices (the separate pieces of an STL)."""
    parent = list(range(len(triangles)))

    def root(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    seen = {}
    for i, t in enumerate(triangles):
        for p in t:
            k = tuple(round(v / precision) for v in p)
            if k in seen:
                a, b = root(i), root(seen[k])
                if a != b:
                    parent[a] = b
            else:
                seen[k] = i
    groups = {}
    for i in range(len(triangles)):
        groups.setdefault(root(i), []).append(triangles[i])
    return list(groups.values())


def all_on_bed(triangles, tolerance=0.01):
    """True if every piece touches the build plate (the lowest Z of the part)."""
    z0 = bounding_box(triangles)[0][2]
    return all(bounding_box(g)[0][2] <= z0 + tolerance for g in components(triangles))


def extract(triangles, y_min, y_max):
    """Keeps the triangles whose center has a y between y_min and y_max."""
    return [t for t in triangles if y_min <= sum(p[1] for p in t) / 3 <= y_max]


def volume(triangles):
    """Volume of a closed mesh in mm3. Cavities, whose faces point inward, are subtracted."""
    total = 0.0
    for (ax, ay, az), (bx, by, bz), (cx, cy, cz) in triangles:
        total += ax * (by * cz - bz * cy) + ay * (bz * cx - bx * cz) + az * (bx * cy - by * cx)
    return abs(total) / 6


def difference(a, b, tolerance=0.001):
    """What differs between two meshes, or None.

    The tolerance is in mm for each side of the bounding box, and relative for the volume.
    """
    if not a or not b:
        return "no triangles"
    sides_a = [v for corner in bounding_box(a) for v in corner]
    sides_b = [v for corner in bounding_box(b) for v in corner]
    names = ("x min", "y min", "z min", "x max", "y max", "z max")
    for name, u, v in zip(names, sides_a, sides_b):
        if abs(u - v) > tolerance:
            return f"bounding box {name} differs: {u:.4f} and {v:.4f} mm"
    u, v = volume(a), volume(b)
    if abs(u - v) > tolerance * max(u, v):
        return f"volume differs: {u:.2f} and {v:.2f} mm3"
    return None


def _check(args):
    t = read_stl(args.file)
    if not t:
        return f"{args.file}: no triangles (empty part)"
    if not is_closed(t):
        return f"{args.file}: open mesh (holes in the part)"
    (x0, y0, z0), (x1, y1, z1) = bounding_box(t)
    if x1 - x0 > args.max or y1 - y0 > args.max:
        return f"{args.file}: {x1 - x0:.1f} × {y1 - y0:.1f} mm, larger than the build plate ({args.max} mm)"
    if args.on_bed and not all_on_bed(t):
        return f"{args.file}: a piece floats above the build plate (it would print in mid-air)"
    if args.inside:
        (a0, b0, c0), (a1, b1, c1) = bounding_box(read_stl(args.inside))
        e = 0.01
        if x0 < a0 - e or y0 < b0 - e or z0 < c0 - e or x1 > a1 + e or y1 > b1 + e or z1 > c1 + e:
            return f"{args.file}: sticks out of {args.inside} (the two parts would not line up)"
    print(f"OK {args.file}: {len(t)} triangles, {x1 - x0:.1f} × {y1 - y0:.1f} × {z1 - z0:.1f} mm")
    return None


def main(argv=None):
    p = argparse.ArgumentParser(description="STL tools for the shell")
    sub = p.add_subparsers(dest="command", required=True)
    c = sub.add_parser("check", help="check an exported STL")
    c.add_argument("file")
    c.add_argument("--max", type=float, default=256)
    c.add_argument("--inside", default=None)
    c.add_argument("--on-bed", action="store_true", help="every piece must touch the build plate")
    e = sub.add_parser("extract", help="keep the middle part of an STL")
    e.add_argument("source")
    e.add_argument("dest")
    e.add_argument("--y", nargs=2, type=float, required=True)
    m = sub.add_parser("compare", help="compare two STL files (bounding box and volume)")
    m.add_argument("a")
    m.add_argument("b")
    m.add_argument("--tolerance", type=float, default=0.001)
    args = p.parse_args(argv)
    if args.command == "check":
        error = _check(args)
        if error:
            print("FAILED " + error, file=sys.stderr)
            return 1
        return 0
    if args.command == "compare":
        found = difference(read_stl(args.a), read_stl(args.b), args.tolerance)
        if found:
            print(f"DIFFERENT {args.a} {args.b}: {found}")
            return 1
        print(f"SAME {args.a} {args.b}")
        return 0
    kept = extract(read_stl(args.source), args.y[0], args.y[1])
    write_binary(args.dest, kept)
    print(f"{len(kept)} triangles written to {args.dest}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
