// The volume knob, the switch slider (printed inside the bottom), the handle and the screw plugs.
// Box coordinates (in place, assembled).

// --- The small volume knob ----------------------------------------------------------
// A rugby ball lying down, cut a little below its middle: almost all of it shows. Orange, black seams and
// laces (two filaments, inlaid: nothing to glue, nothing a child can pull off). It hides the nut recess.
// Glued on the shaft, just above the end of the thread: its underside is solid (only one recess
// for the nut, the one in the shell), so it floats 1 to 2 mm above the face.
knob_length = 30;
knob_width = 21;
knob_pointiness = 0.62;                    // 0.5 = round ends like an egg; higher = more pointed
knob_below_center = 4;                         // what is kept below the middle of the ball
knob_gap = max(0.5, pot_boss_bottom + pot_thread_length + 0.3 - box_height);   // between the knob and the face
knob_center_z = box_height + knob_gap + knob_below_center;
knob_top = knob_center_z + knob_width / 2;
knob_bore_top = pot_boss_bottom + pot_thread_length + shaft_kept + 0.5;   // end of the shaft bore
seam_width = 1.3;                         // width of the seams
seam_depth = 0.8;                         // their depth into the ball
seam_angle = 52;                      // on each side of the top
lace_relief = 0.5;                      // the laces stick out a little, like real ones

// the whole ball, d bigger than life
module knob_shape(d = 0, n = 60) {
    a = knob_length / 2 + d; r = knob_width / 2 + d;
    translate([pot_center[0], pot_center[1], knob_center_z]) rotate([0, 90, 0]) rotate_extrude($fn = 160)
        polygon([for (i = [0 : n]) let (t = 90 - 180 * i / n) [i == 0 || i == n ? 0 : r * pow(1 - pow(sin(t), 2), knob_pointiness), a * sin(t)]]);
}
module knob_cut() difference() {
    children();
    translate([pot_center[0] - 50, pot_center[1] - 50, box_height + knob_gap - 100]) cube([100, 100, 100]);
    // shaft bore, round or D shaped
    z0 = box_height + knob_gap;
    translate([pot_center[0], pot_center[1], z0 - 1]) linear_extrude(knob_bore_top - z0 + 1) intersection() {
        circle(d = pot_shaft_d + shaft_clearance, $fn = 48);
        if (shaft_shape == "D") translate([-(pot_shaft_d + 1) / 2, -(pot_shaft_d + 1) / 2]) square([pot_shaft_flat + shaft_clearance + (pot_shaft_d + 1 - pot_shaft_d) / 2, pot_shaft_d + 1]);
    }
}
// Seams and laces: tools that extend past the ball. Black is what they take out of it, orange is what
// they leave: the two colors fit together exactly.
module knob_seam_tool() difference() {   // from one tip to the other
    translate([pot_center[0], pot_center[1], knob_center_z]) for (s = [-1, 1]) rotate([s * seam_angle, 0, 0])
        translate([-50, -seam_width / 2, 0.45]) cube([100, seam_width, 50]);
    knob_shape(-seam_depth);
}
module knob_lace_tool() difference() {      // the middle slit, and the laces across
    translate([pot_center[0], pot_center[1], knob_center_z]) {
        translate([-7.3, -0.6, 0]) cube([14.6, 1.2, 50]);
        for (i = [-2 : 2]) translate([i * 2.9 - 0.65, -2.7, 0]) cube([1.3, 5.4, 50]);
    }
    knob_shape(-seam_depth);
}
module knob_accent() knob_cut() {
    intersection() { knob_shape(); knob_seam_tool(); }
    intersection() { knob_shape(lace_relief); knob_lace_tool(); }
}
module knob_main() difference() { knob_cut() knob_shape(); knob_seam_tool(); knob_lace_tool(); }
module knob() { knob_main(); knob_accent(); }

// --- The switch slider, printed inside the bottom -------------------------------------
// From bottom to top: the grooved tab, the stem in its slot, the V tongue in its groove, the arm, and the
// cap over the switch knob. Only the underside of the cap needs a small support.
// dx: offset from the middle of the travel. dz: from the print height (± vertical_clearance).
module slider_at(dx = 0, dz = 0) {
    k = switch_point;
    e = fork_gap / 2;
    half = e + cap_wall;
    z1 = slider_top;
    c = cap_chamfer;
    y = cap_wall_y;
    g = guide_center;
    t = stem / 2;
    b = slider_tongue / 2;
    a = slider_arm_y;
    zl = tongue_bottom;
    x0 = k[0] - half;                    // left edge of the arm
    zx = zl + vertical_clearance;              // lengthwise, the flare starts a little higher: lowered, the tongue does not touch the ends of the slot
    zc = zx + b[1] - t[1];
    zb = zx + g[0] - t[0] - x0;          // where the slope of the arm reaches its end
    h = 0.3;                             // likewise under the slot, for the tab
    // only hull() of straight boxes: no rotation, so no rounding errors between faces
    module slab_between(m, z, r = eps) translate([-m[0], -m[1], z]) cube([2 * m[0], 2 * m[1], r]);
    translate([dx, 0, dz]) difference() {
        union() {
            translate([g[0], g[1], 0]) {
                hull() {   // tab: straight side, then 45° up to the stem; bottom edge chamfered
                    linear_extrude(eps) rounded_rectangle(tab_half - [0.4, 0.4], tab_radius - 0.4);
                    translate([0, 0, 0.4]) linear_extrude(tab_straight - 0.4) rounded_rectangle(tab_half, tab_radius);
                    slab_between([t[0], t[1] + h], tab_top - h - eps);
                }
                hull() { slab_between([t[0], t[1] + h], tab_top - h - eps); slab_between(t, tab_top - eps); }
                slab_between(t, tab_top - 1, zl - tab_top + 2);                                  // stem
                hull() { slab_between(t, zl); slab_between([t[0], b[1]], zc); }                                // tongue, flared at 45°
                hull() { slab_between([t[0], t[1] + vertical_clearance], zx); slab_between(b, zc + vertical_clearance, z1 - zc - vertical_clearance); }
            }
            // arm: its underside rises at 45° from the stem, above the guide and the connectors
            hull() {
                translate([g[0] - t[0] - (zc - zx), a[0], zc]) cube([t[0], a[1] - a[0], eps]);
                translate([x0, a[0], zb]) cube([g[0] - x0, a[1] - a[0], z1 - zb]);
            }
            translate([x0, y[0], slider_arm_bottom]) cube([2 * half, a[0] - y[0], z1 - slider_arm_bottom]);            // toward the board; stops at the arm: its support must not go into the groove
            translate([x0, y[0], cap_wall_bottom]) cube([2 * half, y[1] + cap_front_wall - y[0], z1 - cap_wall_bottom]);  // cap
        }
        // tab grooves, at 45°
        for (i = [-0.5, 0.5]) translate([g[0] + i * tab_groove[1], g[1], 0]) rotate([90, 0, 0]) linear_extrude(4 * tab_half[1], center = true)
            polygon([[-tab_groove[0] / 2 - 0.1, -0.1], [tab_groove[0] / 2 + 0.1, -0.1], [0, tab_groove[0] / 2]]);
        // socket for the switch knob, closed in front and on top; wider at the bottom (lead-in chamfer)
        translate([k[0], y[0] - 1, 0]) rotate([90, 0, 0]) mirror([0, 0, 1]) linear_extrude(y[1] - y[0] + 1)
            polygon([[-e - c - 1, cap_wall_bottom - 1], [e + c + 1, cap_wall_bottom - 1], [e, cap_wall_bottom + c],
                     [e, cap_ceiling], [-e, cap_ceiling], [-e, cap_wall_bottom + c]]);
    }
}
// Resting in its groove (dz = -1) or lifted all the way (dz = 1); position = -1 (off) to +1 (on): the switch
// knob and the slider move together.
module slider(position = 1, lift = -1) slider_at(position * switch_travel / 2, lift * (vertical_clearance - contact));

// --- The handle: rugby goal posts made of round tubes -----------------------------------
// Prints flat, without support (see tube_profile in body.scad). Straight tubes that cross,
// without braces; just a 0.8 mm collar against the box, which stops the legs.
handle_flare = [6.8, 1.5, 5];             // half width of the collar, straight length, length of the transition

module handle_dome() rotate_extrude($fn = 96) polygon([for (p = tube_profile(handle_tube / 2, handle_tube / 2)) if (p[0] >= -0.001) [max(p[0], 0), p[1]], [0, -handle_tube / 2]]);

// tube with domed ends between two points of the handle plane
module handle_segment(p, q) hull() { translate(p) handle_dome(); translate(q) handle_dome(); }

module handle() {
    y0 = box_depth / 2;
    r = handle_tube / 2;
    xm = handle_spacing / 2;
    yb = y0 + handle_bar_gap + r;       // axis of the bar
    e = handle_flare;
    module layer(a, y, l) translate([0, y + l, 0]) rotate([90, 0, 0]) linear_extrude(l) polygon(tube_profile(a, r));
    translate([0, 0, handle_z]) difference() {
        union() {
            handle_segment([-xm, yb], [xm, yb]);                                            // bar
            for (sx = [-1, 1]) {
                handle_segment([sx * xm, y0 + r], [sx * xm, y0 + handle_reach - r]);      // post
                translate([sx * xm, 0, 0]) {
                    hull() { layer(e[0], y0 + contact, e[1]); layer(r, y0 + e[1] + e[2], 0.5); }   // collar
                    hull() {                                                               // leg, inside the box
                        translate([0, handle_block_y + 0.3, 0]) translate([0, 0.5, 0]) rotate([90, 0, 0]) linear_extrude(0.5) offset(delta = -1) polygon(tube_profile(r, r));
                        layer(r, handle_block_y + 1.5, y0 + r - handle_block_y);   // right into the post: no groove between the two
                    }
                }
            }
        }
        for (sx = [-1, 1]) translate([sx * xm, handle_screw_y, -handle_z]) {
            translate([0, 0, -1]) cylinder(d = screw_clearance_d, h = box_height, $fn = 32);
            translate([0, 0, -1]) cylinder(d = screw_head_d + 0.4, h = 1 + handle_z + r - handle_screw_seat, $fn = 32);
        }
    }
}

// --- The screw plugs ------------------------------------------------------------------
// A plain cylinder for each screw hole, under the box, to hide the screw.
plug_d = 6;
plug_thickness = 1.5;

module plug() cylinder(d = plug_d, h = plug_thickness, $fn = 128);
module plugs() for (i = [-0.5, 0.5]) for (j = [-0.5, 0.5]) translate([i * 11, j * 11, 0]) plug();   // one per screw
