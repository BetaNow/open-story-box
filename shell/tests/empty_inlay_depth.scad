// The white goes no deeper than the inlay depth (0.6 mm).
include <../lib/all.scad>

intersection() {
    body_inlay();
    translate([-200, -200, -1]) cube([400, 400, box_height - inlay_depth + 1 - 0.01]);
}
