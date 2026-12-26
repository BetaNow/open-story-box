// The legs and the bar are solid and even: no groove or neck where the pieces of the handle meet (an 11 mm
// core fits inside them entirely). The corners, round on some models, are left out.
include <../lib/all.scad>

corner = 14;
difference() {
    translate([0, 0, handle_z]) {
        for (sx = [-1, 1]) translate([sx * handle_spacing / 2, handle_screw_y + 4, 0]) rotate([-90, 0, 0])
            cylinder(d = 11, h = handle_bar_y - corner - handle_screw_y - 4);
        translate([-handle_spacing / 2 + corner, handle_bar_y, 0]) rotate([0, 90, 0]) cylinder(d = 11, h = handle_spacing - 2 * corner);
    }
    handle();
}
