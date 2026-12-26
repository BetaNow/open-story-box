// The body and its decoration must never overlap. They share their contact
// faces, so the body is compared with a decoration shrunk by 0.05 mm,
// where any real overlap would show.
include <../lib/all.scad>
child_name = "NAME";

intersection() {
    body();
    translate([0, 0, inlay_z + 0.05]) linear_extrude(inlay_depth - 0.1)
        offset(delta = -0.05) inlay_2d();
}
