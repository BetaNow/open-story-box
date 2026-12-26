// The bare battery: nothing (body, bottom, posts, stop, slider) comes closer than
// 0.9 mm to it. Its foam is underneath (not modeled).
include <../lib/all.scad>

intersection() {
    union() { full_body(); bottom(); for (p = [-1, 1]) slider(p); }
    translate(battery_block[0] - [0.9, 0.9, 0.9]) cube(battery_block[1] - battery_block[0] + [1.8, 1.8, 1.8]);
}
