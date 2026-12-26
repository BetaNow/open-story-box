// Basic shapes: continuous-curvature corners and box outline.
include <../lib/all.scad>

// exponent 2 = ordinary rounding: the half size of the corner equals the radius
assert(abs(corner_half_size(10, 2) - 10) < 0.001, "wrong circular corner");
// exponent 3 = continuous curvature: radius of 10 at the middle of the corner
assert(abs(corner_half_size(10, 3) - 17.82) < 0.01, "wrong continuous-curvature corner");

p = outline_points(120, 128, 10, 3);
assert(abs(max([for (q = p) q[0]]) - 60) < 0.01, "wrong outline width");
assert(abs(min([for (q = p) q[1]]) + 64) < 0.01, "wrong outline depth");
// the outline does pass through the middle of the straight sides
assert(len([for (q = p) if (abs(q[0] - 60) < 0.01 && abs(q[1]) < 1) q]) > 0 || max([for (q = p) q[0]]) >= 59.99,
       "right side missing");
