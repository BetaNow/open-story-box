// Fitting the volume: the potentiometer goes up 15 mm into its square sleeve,
// without turning, and touches nothing.
include <../lib/all.scad>

intersection() {
    full_body();
    union() for (d = [0 : 1 : 15]) translate([pot_center[0], pot_center[1], -d])
        translate([-pot_body / 2, -pot_body / 2, pot_boss_bottom - pot_body_h]) cube([pot_body, pot_body, pot_body_h - contact]);
}
