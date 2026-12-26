// Basic shapes: outline with continuous-curvature corners, and rounded slab.

// Half size of a superellipse corner |x|^e + |y|^e = s^e whose radius of
// curvature at the middle of the corner is "radius". With e = 2 it is a quarter circle;
// with e = 3 the curvature is zero where it meets the straight sides.
function corner_half_size(radius, exponent) =
    radius * (exponent - 1) * pow(2, 1 / exponent) / sqrt(2);

// Points of the outline seen from above, centered on the origin, counterclockwise.
function outline_points(width, depth, radius, exponent, n = 24) =
    let (s = corner_half_size(radius, exponent),
         cx = width / 2 - s,
         cy = depth / 2 - s,
         corners = [[1, 1, 0], [-1, 1, 90], [-1, -1, 180], [1, -1, 270]])
    [for (c = corners) for (i = [0 : n])
        let (t = c[2] + 90 * i / n, ct = cos(t), st = sin(t))
        [c[0] * cx + sign(ct) * s * pow(abs(ct), 2 / exponent),
         c[1] * cy + sign(st) * s * pow(abs(st), 2 / exponent)]];

module outline(width, depth, radius, exponent) {
    polygon(outline_points(width, depth, radius, exponent));
}

// Solid slab with the outline above, from Z = 0 to "height", with top and bottom
// edges rounded (convex hull of thin layers).
module slab(width, depth, height, radius, exponent, round_top = 0, round_bottom = 0, step = 8) {
    e = 0.01;
    module layer(z, inset)
        translate([0, 0, z])
            linear_extrude(e)
                offset(delta = -inset) outline(width, depth, radius, exponent);
    hull() {
        if (round_bottom > 0)
            for (i = [0 : step]) let (a = 90 * i / step)
                layer(round_bottom - round_bottom * cos(a), round_bottom - round_bottom * sin(a));
        else
            layer(0, 0);
        if (round_top > 0)
            for (i = [0 : step]) let (a = 90 * i / step)
                layer(min(height - e, height - round_top + round_top * sin(a)),
                        round_top - round_top * cos(a));
        else
            layer(height - e, 0);
    }
}
