// The green and white parts must never overlap. They share their contact
// faces, so the green is compared with a white shrunk by 0.05 mm,
// where any real overlap would show.
include <../lib/all.scad>

intersection() {
    body();
    translate([0, 0, inlay_z + 0.05]) linear_extrude(inlay_depth - 0.1)
        offset(delta = -0.05) white_inlay_2d();
}
