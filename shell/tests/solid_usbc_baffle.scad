// Behind the USB-C opening, a baffle of the body above the Stamp module: through
// the opening you see the port but not the inside of the box.
include <../lib/all.scad>

intersection() {
    full_body();
    translate([cardputer_max[0] - 4, usbc_center[0] - 4, stamp_block[1][2] + 0.7]) cube([0.8, 8, 0.8]);
}
