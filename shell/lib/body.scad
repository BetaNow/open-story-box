// The body: top face and sides in one piece. The handle is a separate part.
// Box coordinates (see layout.scad). Colors are split in decoration.scad.

eps = 0.01;

module box_outline() outline(box_width, box_depth, corner_radius, corner_smoothing);

// Hollow shell: rounded slab minus the inside. The bottom plate fits inside
// the walls, flush with the underside (see bottom.scad).
module outer_shell() {
    difference() {
        slab(box_width, box_depth, box_height, corner_radius, corner_smoothing,
              round_top = edge_radius_top, round_bottom = edge_radius_bottom);
        translate([0, 0, -1]) linear_extrude(face_underside + 1)
            offset(delta = -wall_thickness) box_outline();
    }
}

// --- Handle: the body blocks that receive its legs (the part is in small_parts.scad) ---
// Section of a tube printed lying down, without support: a circle (or an a × b ellipse) whose bottom
// follows its 45° tangents down to a small flat. It differs from a true circle by 0.5 mm, underneath.
// The hole in the body has the same shape: printed face down, its ceiling is exactly that flat.
function tube_profile(a, b) = let (t0 = atan(b / a), f = sqrt(a * a + b * b) - b, n = 72)
    concat([for (i = [0 : n]) let (t = -t0 + i * (180 + 2 * t0) / n) [a * cos(t), b * sin(t)]], [[-f, -b], [f, -b]]);

handle_block_bottom = handle_z - handle_tube / 2 - handle_clearance - handle_block_wall;

module handle_blocks() {
    l = handle_tube + 2 * handle_clearance + 2 * handle_block_wall;
    for (sx = [-1, 1]) translate([sx * handle_spacing / 2 - l / 2, handle_block_y, handle_block_bottom])
        cube([l, inner_max[1] - handle_block_y + 1, face_underside - handle_block_bottom + eps]);
}

module handle_holes() {
    for (sx = [-1, 1]) translate([sx * handle_spacing / 2, 0, 0]) {
        // passage for the leg, through the wall and the block
        translate([0, box_depth / 2 + 1, handle_z]) rotate([90, 0, 0])
            linear_extrude(box_depth / 2 - handle_block_y + 2) offset(delta = handle_clearance) polygon(tube_profile(handle_tube / 2, handle_tube / 2));
        // screw: the head goes through the underside of the block, the thread is cut above the leg
        translate([0, handle_screw_y, handle_block_bottom - 1]) cylinder(d = screw_head_d + 0.4, h = handle_z - handle_block_bottom + 1, $fn = 32);
        translate([0, handle_screw_y, handle_z]) cylinder(d = handle_screw_pilot, h = handle_screw_top - handle_z, $fn = 24);
    }
}

// --- Additions under the face ------------------------------------------------------------
module pegs() {
    pcb_top = screen_board_min[2] + screen_board[2];
    for (t = pegs) translate([t[0], t[1], 0]) {
        translate([0, 0, pcb_top]) cylinder(d = 4, h = face_underside - pcb_top + eps);
        translate([0, 0, screen_board_min[2] - 1.5]) cylinder(d = screen_hole_d - peg_clearance, h = pcb_top - screen_board_min[2] + 1.5 + eps, $fn = 24);
    }
}

module volume_boss() {
    // square boss under the face, and square sleeve that keeps the pot body from turning
    translate([pot_center[0], pot_center[1], 0]) {
        translate([-pot_boss_side / 2, -pot_boss_side / 2, pot_boss_bottom]) cube([pot_boss_side, pot_boss_side, face_underside - pot_boss_bottom + eps]);
        translate([0, 0, pot_boss_bottom - 8]) difference() {
            translate([-pot_sleeve / 2, -pot_sleeve / 2, 0]) cube([pot_sleeve, pot_sleeve, 8 + eps]);
            translate([-(pot_body + sleeve_clearance) / 2, -(pot_body + sleeve_clearance) / 2, -1]) cube([pot_body + sleeve_clearance, pot_body + sleeve_clearance, 10]);
        }
    }
}

module body_pillars() {
    for (p = pillars) translate([p[0], p[1], bottom_boss]) cylinder(d = pillar_d, h = face_underside - bottom_boss + eps);
}

// --- Holes in the face and the pillars -----------------------------------------------
module face_openings() {
    // screen window, chamfered 1 mm outward
    hull() {
        translate([window_min[0], window_min[1], face_underside - 1]) cube([window_max[0] - window_min[0], window_max[1] - window_min[1], face_thickness]);
        translate([window_min[0] - 1, window_min[1] - 1, box_height - eps]) cube([window_max[0] - window_min[0] + 2, window_max[1] - window_min[1] + 2, 1]);
    }
    // buttons: hole + face thinned from below for the clips
    for (b = button_centers) translate([b[0], b[1], 0]) {
        translate([0, 0, face_underside - 1]) cylinder(d = button_body_d + button_clearance, h = face_thickness + 2, $fn = 128);
        translate([0, 0, face_underside - 1]) cylinder(d = button_counterbore_d, h = 1 + face_thickness - clip_thickness, $fn = 128);
    }
    // volume: hole for the thread and round recess where the nut screws down, flush with the top
    translate([pot_center[0], pot_center[1], 0]) {
        translate([0, 0, pot_boss_bottom - 1]) cylinder(d = pot_thread_d + pot_clearance, h = 20);
        translate([0, 0, nut_seat_z]) cylinder(d = nut_recess_d, h = nut_recess_depth + 1, $fn = 96);
    }
}

module pillar_holes() {
    for (p = pillars) translate([p[0], p[1], 0]) {
        translate([0, 0, bottom_boss - 1]) cylinder(d = insert_hole_d, h = insert_length + 2, $fn = 32);
        translate([0, 0, bottom_boss]) cylinder(d = screw_clearance_d, h = insert_length + 1 + pillar_relief, $fn = 32);
    }
}

// --- Right wall: USB-C, headphone jack, speaker grille --------------------------------
module side_openings() {
    x0 = inner_max[0] - 1;
    length = wall_thickness + 3;
    // USB-C: rectangle with rounded corners, large enough for the cable overmold
    hull() for (dy = [-1, 1]) for (dz = [-1, 1])
        translate([x0, usbc_center[0] + dy * (usbc_opening[0] / 2 - 2), usbc_center[1] + dz * (usbc_opening[1] / 2 - 2)])
            rotate([0, 90, 0]) cylinder(r = 2, h = length);
    // headphone jack
    translate([x0, jack_center[0], jack_center[1]]) rotate([0, 90, 0]) cylinder(d = jack_opening_d, h = length);
    // grille: rows of 1.6 mm holes between the headphone jack and the USB-C
    step = 2.4;
    for (z = [grille_min[1] + 0.8 : step : grille_max[1] - 0.8 + 0.001])
        for (y = [grille_min[0] + 0.8 : step : grille_max[0] - 0.8 + 0.001])
            translate([x0, y, z]) rotate([0, 90, 0]) cylinder(d = 1.6, h = length, $fn = 16);
}

// Baffle behind the USB-C opening, above the Stamp module, hung from the wall by a
// 45° roof (the body prints face down, without support). It lets the plug through.
module usbc_baffle() {
    zb = stamp_block[1][2] + 0.5;                          // bottom of the baffle
    zo = usbc_center[1] + usbc_opening[1] / 2 + 0.2;    // just above the opening
    x0 = usbc_baffle_x;
    xw = inner_max[0] + 0.5;                          // into the wall
    translate([0, usbc_baffle_y[1], 0]) rotate([90, 0, 0]) linear_extrude(usbc_baffle_y[1] - usbc_baffle_y[0])
        polygon([[x0, zb], [x0 + 1.5, zb], [x0 + 1.5, zo], [xw, zo], [xw, zo + (xw - x0)], [x0, zo]]);
}

// --- Wire guides under the face (the bare Cardputer is screwed to the bottom plate) ---
module wire_guides_all() {
    for (p = wire_guides) translate([p[0], p[1], face_underside - 8]) difference() {
        translate([-5, -2, 0]) cube([10, 4, 8 + eps]);
        translate([-3, -3, 2]) cube([6, 6, 4]);
    }
}

// Stop above the slider: with the box closed, it can no longer lift or leave the switch knob.
module slider_stop() {
    translate([body_stop_center[0] - slider_stop[0] / 2, body_stop_center[1] - slider_stop[1] / 2, body_stop_z])
        cube([slider_stop[0], slider_stop[1], face_underside - body_stop_z + eps]);
}

module full_body(with_stop = true) {
    difference() {
        union() {
            outer_shell();
            handle_blocks();
            if (with_stop) slider_stop();
            pegs();
            volume_boss();
            body_pillars();
            wire_guides_all();
            usbc_baffle();
        }
        face_openings();
        side_openings();
        pillar_holes();
        handle_holes();
    }
}

// Vertical cut through the buttons and through the volume knob, to check by eye.
module section_view() {
    difference() { full_body(); translate([-200, buttons_y, -1]) cube([400, 400, 100]); }
    translate([0, -150, 0]) difference() { full_body(); translate([pot_center[0], -200, -1]) cube([400, 400, 100]); }
}
