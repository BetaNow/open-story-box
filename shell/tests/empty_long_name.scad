// A long accented name stays inside its band, between the touchlines.
include <../lib/all.scad>

intersection() {
    linear_extrude(1) name_2d("ABCDEFGHIJ-ÉÏÖÀÈÙ");  // check-release: allow
    linear_extrude(1) difference() {
        square(400, center = true);
        translate([-name_band_width / 2, name_band_min]) square([name_band_width, name_band_max - name_band_min]);
    }
}
