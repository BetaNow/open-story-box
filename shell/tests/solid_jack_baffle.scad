// Behind the headphone jack, a wall of the bottom under the board: through the opening
// you see the port but not the inside of the box.
include <../lib/all.scad>

intersection() {
    bottom();
    translate([cardputer_max[0] - 14.8, jack_center[0] - 3, bottom_thickness + 2]) cube([1, 6, 3]);
}
