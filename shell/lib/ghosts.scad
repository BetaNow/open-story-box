// Ghost parts: simplified volumes of the components, placed according to
// the layout. The tests check that the shell never touches them.

module block(b) translate(b[0]) cube(b[1] - b[0]);

// Resting faces (rim on the face, glass under the face…) are set back
// by "contact" (defined in layout.scad): an intended contact is not a collision.

// The bare Cardputer: battery, board, keys, Stamp module, inserts and screw heads,
// switch case. Resting faces are set back by "contact".
module ghost_cardputer() {
    block([battery_block[0] + [0, 0, contact], battery_block[1]]);
    block([[board_x0, board_y0, board_bottom_z + contact], [cardputer_max[0], board_y1, board_top_z]]);
    // keys and small components, except the top band where the fork goes
    block([[board_x0 + 1, board_y0 + 1, board_top_z - 0.01], [cardputer_max[0] - 1, board_y1 - 9, battery_z + bare_keys_top]]);
    block(stamp_block);
    // switch case, flat on the board, behind the root of its knob
    k = switch_point;
    translate([k[0] - 4 - switch_travel / 2, switch_knob_root_y - 3, board_top_z - 0.01]) cube([8 + switch_travel, 3, switch_knob_top - board_top_z]);
    for (t = cardputer_holes) translate([t[0], t[1], board_top_z - 0.01]) {
        cylinder(d = bare_insert[0], h = bare_insert[1] + 0.01);
        translate([0, 0, bare_insert[1]]) cylinder(d = m2_screw_head[0], h = m2_screw_head[1]);
    }
}

module ghost_screen() {
    pcb_bottom = screen_board_min[2];
    pcb_top = pcb_bottom + screen_board[2];
    difference() {
        block([screen_board_min, [screen_board_max[0], screen_board_max[1], pcb_top - contact]]);
        for (t = pegs) translate([t[0], t[1], pcb_bottom - 1]) cylinder(d = screen_hole_d, h = screen_board[2] + 2);
    }
    // the glass, without the ends of the board where the holes are
    block([[screen_board_min[0], screen_board_min[1] + screen_glass_margin, pcb_top],
          [screen_board_max[0], screen_board_max[1] - screen_glass_margin, screen_board_max[2] - contact]]);
    block(screen_wire_zone);
}

module ghost_buttons() {
    for (b = button_centers) translate([b[0], b[1], 0]) {
        translate([0, 0, box_height + contact]) cylinder(d = button_rim_d, h = button_rim_h);
        translate([0, 0, box_height - button_length]) cylinder(d = button_body_d, h = button_length);
    }
}

module ghost_potentiometer() {
    translate([pot_center[0], pot_center[1], 0]) {
        translate([-pot_body / 2, -pot_body / 2, pot_boss_bottom - pot_body_h]) cube([pot_body, pot_body, pot_body_h - contact]);
        for (x = [-5, 0, 5]) translate([x - 0.6, -pot_body / 2, pot_boss_bottom - pot_body_h - pot_lugs_h])
            cube([1.2, 2, pot_lugs_h]);
        translate([0, 0, pot_boss_bottom]) cylinder(d = pot_thread_d, h = pot_thread_length);
        translate([0, 0, nut_seat_z + contact]) cylinder(d = pot_nut_flats / cos(30), h = pot_nut_thickness, $fn = 6);   // nut in its recess
        translate([0, 0, pot_boss_bottom + pot_thread_length]) cylinder(d = pot_shaft_d, h = shaft_kept);
    }
}

// All the components, as solid volumes, for the collision tests.
module ghost_parts() {
    ghost_cardputer();
    block(ext_block);
    block(grove_block);
    ghost_screen();
    ghost_buttons();
    ghost_potentiometer();
}

// The switch knob, sticking out of the edge, at one end of its travel.
module ghost_switch_knob(position = 0) {
    k = switch_point;
    translate([k[0] + position * switch_travel / 2 - switch_knob_width / 2, switch_knob_root_y, switch_knob_bottom])
        cube([switch_knob_width, switch_knob_length, switch_knob_height]);
}

// The wires coming out of the end of the EXT connectors (two rows, seven columns).
module ghost_ext_wires() {
    for (x = ext_columns_x) for (z = ext_rows_z)
        translate([x, ext_block[1][1], z]) rotate([-90, 0, 0]) cylinder(d = 1.4, h = 3, $fn = 12);
}

// Store-bought plugs pushed all the way in: USB-C overmold and headphone plug body.
module ghost_connectors() {
    x0 = cardputer_max[0] + 0.5;
    // 12.5 × 7 mm overmold with 1.5 mm rounded corners
    hull() for (dy = [-1, 1]) for (dz = [-1, 1])
        translate([x0, usbc_center[0] + dy * (6.25 - 1.5), usbc_center[1] + dz * (3.5 - 1.5)])
            rotate([0, 90, 0]) cylinder(r = 1.5, h = 25);
    translate([x0, jack_center[0], jack_center[1]]) rotate([0, 90, 0]) cylinder(d = 8, h = 25);
}

// The board: M5Stack's own 3D model if you downloaded it (board_stl in settings.scad), simple blocks otherwise.
module ghost_board() {
    if (board_stl == "") ghost_cardputer();
    else translate(cardputer_center) rotate([0, 0, -90]) import(board_stl);
}

// Overview of the components.
module preview_ghosts() {
    if (show_ghosts) {
        color("silver", 0.6) ghost_board();
        color("royalblue", 0.6) ghost_screen();
        color("gold", 0.6) ghost_buttons();
        color("orange", 0.6) { block(ext_block); block(grove_block); }
        color("steelblue", 0.6) ghost_potentiometer();
    }
}

// Port check: the board, the right wall and red
// markers at the center of the planned openings.
module ports_check() {
    color("silver") ghost_board();
    color("green", 0.12) translate([inner_max[0], -box_depth / 2, 0]) cube([wall_thickness, box_depth, box_height]);
    color("red") for (c = [usbc_center, jack_center, [(grille_min[0] + grille_max[0]) / 2, (grille_min[1] + grille_max[1]) / 2]])
        translate([box_width / 2 + 0.5, c[0], c[1]]) sphere(d = 2.5);
    color("red") translate([switch_point[0], switch_point[1] + 0.5, switch_point[2]]) sphere(d = 2.5);
}
