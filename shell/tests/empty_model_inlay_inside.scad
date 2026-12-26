// The decoration stays in the first layers of the face (0.6 mm), and off the rounded edge: 2 mm from the
// sides, the edge is still less than 0.2 mm below the face.
include <../lib/all.scad>
child_name = "NAME";

difference() {
    body_inlay();
    translate([0, 0, box_height - inlay_depth - 0.01]) linear_extrude(inlay_depth + 0.02) offset(delta = -2) box_outline();
}
