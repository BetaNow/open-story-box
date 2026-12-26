// SPACE: planets, stars and a moon on the face, an arch as a handle, a ringed planet as a volume knob.
// Colors: dark blue body, white sky and handle, orange planet, yellow ring. Buttons: yellow, white, yellow.

// --- The sky -----------------------------------------------------------------------------
module star_2d(r) polygon([for (i = [0 : 7]) let (q = i % 2 == 0 ? r : r * 0.3) [q * cos(45 * i), q * sin(45 * i)]]);

space_stars = [[26, 53, 2.6], [49, 26, 3.4], [27, 24, 4.4], [38, 9, 2.8], [50, -4, 2.2], [24, 4, 1.8], [8, 53, 3],
               [-7, 48, 2], [51, 56, 1.8], [-17, -22, 2.4], [17, -22, 2.4], [-51, -20, 3], [51, -20, 3],
               [-17, -52, 3.2], [17, -52, 2.4], [-46, -55, 2.4], [47, -54, 3.4], [0, -57, 1.8]];
space_dots = [[33, 31], [44, 17], [30, 14], [46, 35], [18, 48], [54, 8], [-54, -4], [-48, -10], [30, -55], [-30, -56],
              [54, -35], [-54, -38]];
// Orbits around the knob, each with its planet: radius, angle and size of the planet.
space_orbits = [[22, 62, 2.4], [33, 98, 3.4], [48, 80, 2]];

module space_sky_2d(name) {
    // a long name takes the place of the stars it would cut
    for (s = space_stars) if (off_the_name(s, s[2], name)) translate([s[0], s[1]]) star_2d(s[2]);
    for (p = space_dots) if (off_the_name(p, 0.8, name)) translate(p) circle(r = 0.8);
    intersection() {
        translate([-touchline_x - 2, -3]) square([2 * touchline_x + 4, pitch_dead_ball + 3]);
        translate(pot_center) for (o = space_orbits) ring_2d(o[0], 0.9);
    }
    translate(pot_center) for (o = space_orbits) translate(o[0] * [cos(o[1]), sin(o[1])]) circle(r = o[2]);
    translate([39, 45]) difference() { circle(r = 9.5, $fn = 96); translate([-4.6, 2.6]) circle(r = 8.2, $fn = 96); }   // moon
}

module space_inlay_2d(name) {
    difference() { space_sky_2d(name); obstacles_2d(name); }
    name_2d(name);
}

// --- The volume knob: a planet and its ring -------------------------------------------------------
space_planet_r = 10.5;
space_below_center = 4;
space_ring_r = 16;
space_knob_top = knob_bottom + space_below_center + space_planet_r;

module space_ring() on_shaft() difference() {
    rotate_extrude($fn = 160) polygon([[8.5, 0], [15, 0], [16, 1], [16, 2], [15, 3], [8.5, 3]]);
    translate([0, 0, 2.4]) difference() { cylinder(r = 13.4, h = 2, $fn = 120); cylinder(r = 12.6, h = 2, $fn = 120); }   // groove
}
module space_planet() on_shaft() translate([0, 0, space_below_center]) sphere(r = space_planet_r, $fn = 120);

module space_knob_main() knob_cut() difference() { space_planet(); space_ring(); }
module space_knob_accent() knob_cut() space_ring();
