// The battery tray has a rim on all 4 sides: the 4th (post side)
// also exists between the two posts, where the battery could slide.
include <../lib/all.scad>

y4 = battery_block[1][1] + 1;       // inner face of the 4th side, 1 mm from the battery
intersection() {
    bottom();
    translate([0, y4 + 0.1, bottom_thickness + 0.1]) cube([20, 1.2, 2]);
}
