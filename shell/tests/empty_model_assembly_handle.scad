// Fitting the handle with the body open: it goes straight in from outside, then the M3 screw and its head
// come up from under the body to the leg, without hitting anything.
include <../lib/all.scad>

intersection() {
    full_body();
    union() for (d = [0 : 2 : 14]) translate([0, d, 0]) handle();
}
head_z = handle_z + handle_tube / 2 - handle_screw_seat;   // under the screw head
for (sx = [-1, 1]) intersection() {
    union() { full_body(); handle(); }
    translate([sx * handle_spacing / 2, handle_screw_y, -1]) cylinder(d = screw_head_d, h = head_z - contact + 1, $fn = 32);
}
