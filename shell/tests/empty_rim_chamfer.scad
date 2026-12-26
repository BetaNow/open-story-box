// The inner top edge of the battery rim is chamfered (no sharp edge
// against the battery): none of the bottom is in that corner, except at the posts and on
// the side of the board support, which rises above the battery.
include <../lib/all.scad>

b0 = battery_block[0] - [1, 1, 0];
b1 = battery_block[1] + [1, 1, 0];
zt = bottom_thickness + battery_rim_h;
c = 0.5;    // a little less than the chamfer
intersection() {
    bottom();
    difference() {
        hull() {
            translate([b0[0], b0[1], zt - c]) cube([b1[0] - b0[0], b1[1] - b0[1], 0.01]);
            translate([b0[0] - c, b0[1] - c, zt]) cube([b1[0] - b0[0] + 2 * c, b1[1] - b0[1] + 2 * c, 0.01]);
        }
        for (t = cardputer_holes) translate([t[0], t[1], 0]) cylinder(d = post_d + 0.2, h = 20);
        translate([b0[0] - 5, b0[1] - 5, 0]) cube([b1[0] - b0[0] + 10, 5.01, 20]);
    }
}
