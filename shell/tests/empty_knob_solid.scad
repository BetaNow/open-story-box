// Only one recess for the nut: the one in the shell. The underside of the knob is solid, apart from
// the shaft bore, and covers the whole recess.
include <../lib/all.scad>

difference() {
    translate([pot_center[0], pot_center[1], box_height + knob_gap + 0.01]) difference() {
        cylinder(d = nut_recess_d, h = 2);
        translate([0, 0, -1]) cylinder(d = pot_shaft_d + 1, h = 4);
    }
    knob();
}
