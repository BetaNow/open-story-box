// CLASSIC: a plain gray box, an arch as a handle, a dial as a volume knob.
// Colors: gray body, dark gray dial and handle, white mark. Buttons: white, black, white.
// The body needs one color only, unless you add a name.

module classic_inlay_2d(name) name_2d(name);

// --- The volume knob: a dial with grooves all around and an inlaid mark --------------------------
classic_dial_d = 27;
classic_dial_h = 13;

module classic_dial() on_shaft() difference() {
    union() {
        cylinder(d = classic_dial_d, h = classic_dial_h - 2, $fn = 120);
        translate([0, 0, classic_dial_h - 2]) cylinder(d1 = classic_dial_d, d2 = classic_dial_d - 4, h = 2, $fn = 120);   // easy on small fingers
    }
    for (a = [0 : 20 : 359]) rotate(a) translate([classic_dial_d / 2 + 0.6, 0, -1]) cylinder(r = 1.5, h = 20, $fn = 24);
}
module classic_mark() on_shaft() hull() for (y = [4, 9]) translate([0, y, classic_dial_h - 0.8]) cylinder(d = 2.4, h = 0.8, $fn = 32);

module classic_knob_main() knob_cut() difference() { classic_dial(); translate([0, 0, 0.01]) classic_mark(); classic_mark(); }
module classic_knob_accent() classic_mark();

// --- The handle: an arch, also used by Space ----------------------------------------------------
module arch(rc = 14) {
    y0 = box_depth / 2;
    r = handle_tube / 2;
    xm = handle_spacing / 2;
    // three pieces that overlap by 0.01 mm, so that they make one solid
    translate([-(xm - rc) - 0.01, handle_bar_y, 0]) rotate([90, 0, 90]) linear_extrude(2 * (xm - rc) + 0.02) polygon(tube_profile(r, r));
    for (s = [0, 1]) mirror([s, 0, 0]) {
        translate([xm - rc, handle_bar_y - rc, 0]) rotate_extrude(angle = 90, $fn = 128) translate([rc, 0]) polygon(tube_profile(r, r));
        translate([xm, 0, 0]) handle_slice(r, y0 + 1, handle_bar_y - rc - y0 - 1 + 0.01);
    }
}
