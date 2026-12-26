// Fitting the volume: the nut comes down from above, turning, to the
// floor of its round recess, without hitting the body.
include <../lib/all.scad>

intersection() {
    full_body();
    union() for (d = [0 : 1 : 10]) translate([pot_center[0], pot_center[1], nut_seat_z + contact + d])
        cylinder(d = pot_nut_flats / cos(30), h = pot_nut_thickness, $fn = 6);
}
