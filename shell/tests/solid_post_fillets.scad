// Fillets at the foot of the two Cardputer posts (side away from the battery):
// no sharp corner where a post would break in a fall.
include <../lib/all.scad>

intersection() {
    bottom();
    for (t = cardputer_holes) translate([t[0], t[1], bottom_thickness + 0.05])
        difference() {
            translate([-4, 0.5, 0]) cube([8, 4, 0.4]);
            translate([0, 0, -1]) cylinder(d = post_d + 0.2, h = 3);
        }
}
