// The screw plug: 6 × 1.5 mm, and it fits in its hole.
include <../lib/all.scad>

assert(plug_d == 6 && plug_thickness == 1.5, "the plug is no longer 6 x 1.5 mm");
assert(plug_d < screw_head_d && plug_thickness < screw_head_h, "the plug does not fit in the screw hole");
