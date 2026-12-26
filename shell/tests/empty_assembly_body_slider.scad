// Closing the box: the body comes down onto the bottom from above with the slider already in place (at either
// end of its travel, resting or lifted); nothing in the body hits it on the way.
include <../lib/all.scad>

for (p = [-1, 1]) for (a = [-1, 1]) intersection() {
    union() for (d = [0 : 2 : 24]) translate([0, 0, d]) full_body();
    slider(p, a);
}
