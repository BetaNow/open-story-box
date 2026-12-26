// A very long name stays inside its band, off the lines, the knob, the screen and the buttons.
include <../lib/all.scad>

module check(name) {
    intersection() {   // inside the band
        linear_extrude(1) name_2d(name);
        linear_extrude(1) difference() {
            square(400, center = true);
            translate([-name_band_width / 2, name_band_min]) square([name_band_width, name_band_max - name_band_min]);
        }
    }
    intersection() {   // off everything else
        linear_extrude(1) name_2d(name);
        linear_extrude(1) {
            translate(pot_center) circle(r = knob_beside_name);
            translate(window_min - [1, 1]) square(window_max - window_min + [2, 2]);
            for (b = button_centers) translate(b) circle(d = button_rim_d + 1);
        }
    }
}
check("MAXIMILIENNE");
check("ABCDEFGHIJ-ÉÏÖÀÈÙ");  // check-release: allow
check("NAME");
check("Jo");
