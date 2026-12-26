// Printed inside the bottom, the slider must not fuse to it: at print height there is at least 0.23 mm
// of air on each side, and 0.28 mm above and below.
include <../lib/all.scad>

intersection() {
    bottom();
    union() {
        for (y = [-0.23, 0.23]) translate([0, y, 0]) slider_at(0);
        for (z = [-0.28, 0.28]) translate([0, 0, z]) slider_at(0);
        for (x = [-1.4, 1.4]) translate([x, 0, 0]) slider_at(0);
    }
}
