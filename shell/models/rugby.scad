// RUGBY: a real pitch on the face, goal posts as a handle, a rugby ball as a volume knob.
// Colors: green body, white lines and handle, orange and black ball. Buttons: yellow, white, yellow.
// This is the model of the first box: printed, mounted and used.

// --- The pitch -------------------------------------------------------------------------
// The real layout of a rugby pitch: 1 mm = 1 m along its length.
module rugby_lines_2d(name) {
    xt = touchline_x;
    ym = pitch_dead_ball;
    ye = pitch_try_line;
    thin_width = line_width * 0.75;                               // dashes thinner than the solid lines
    for (sx = [-1, 1]) line_segment(sx * xt, -ym, sx * xt, ym);       // touchlines
    for (sy = [-1, 1]) {
        line_segment(-xt, sy * ym, xt, sy * ym);                      // dead ball lines
        line_segment(-xt, sy * ye, xt, sy * ye);                      // try lines
        line_segment(-xt, sy * 28, xt, sy * 28);                      // 22 m lines
        // 10 m lines: only whole dashes, clear of the screen, the knob and the name
        dashes_h(sy * 10, [for (m = [-32.5 : 5 : 32.5]) let (x = m * pitch_x_scale)
            if (sy > 0 ? (x - 2 > window_max[0] + 2.5 || (x + 2 < window_min[0] - 2.5 && x - 2 > pot_center[0] + rugby_ball_length / 2))
                       : abs(x) - 2 > name_zone_width(name) / 2) x], 4, thin_width);
    }
    line_segment(-xt, 0, xt, 0);                                      // halfway line
    dashes_h(45, [for (m = [-30, -20, -15, 15, 20, 30]) m * pitch_x_scale], 3, thin_width);   // 5 m short of the try line (child side: under the buttons)
    for (sx = [-1, 1]) {                                       // 5 m and 15 m from touch
        dashes_v(sx * 30 * pitch_x_scale, sx < 0 ? [-10, 28, 45] : [-10, 0, 10, 28, 45], 4, thin_width);
        dashes_v(sx * 20 * pitch_x_scale, [28, 45], 4, thin_width);
    }
    dashes_v(20 * pitch_x_scale, [0, 10], 4, thin_width);
}

module rugby_inlay_2d(name) {
    difference() { rugby_lines_2d(name); obstacles_2d(name); }
    name_2d(name);
}

// Grass stripes in a second green (only when grass_stripes = true).
module rugby_grass_2d(name) difference() {
    for (y = [-50 : 20 : 30]) translate([-touchline_x, y]) square([2 * touchline_x, 10]);
    rugby_lines_2d(name);
    obstacles_2d(name);
}

// --- The volume knob ---------------------------------------------------------------------
// A rugby ball lying down, cut a little below its middle: almost all of it shows. Orange, black seams
// and laces. It hides the nut recess.
rugby_ball_length = 30;
rugby_ball_width = 21;
rugby_pointiness = 0.62;                    // 0.5 = round ends like an egg; higher = more pointed
rugby_below_center = 4;                         // what is kept below the middle of the ball
rugby_center_z = knob_bottom + rugby_below_center;
rugby_knob_top = rugby_center_z + rugby_ball_width / 2;
rugby_seam_width = 1.3;                         // width of the seams
rugby_seam_depth = 0.8;                         // their depth into the ball
rugby_seam_angle = 52;                      // on each side of the top
rugby_lace_relief = 0.5;                      // the laces stick out a little, like real ones

// the whole ball, d bigger than life
module rugby_ball_shape(d = 0, n = 60) {
    a = rugby_ball_length / 2 + d; r = rugby_ball_width / 2 + d;
    translate([pot_center[0], pot_center[1], rugby_center_z]) rotate([0, 90, 0]) rotate_extrude($fn = 160)
        polygon([for (i = [0 : n]) let (t = 90 - 180 * i / n) [i == 0 || i == n ? 0 : r * pow(1 - pow(sin(t), 2), rugby_pointiness), a * sin(t)]]);
}
// Seams and laces: tools that extend past the ball. Black is what they take out of it, orange is what
// they leave: the two colors fit together exactly.
module rugby_seam_tool() difference() {   // from one tip to the other
    translate([pot_center[0], pot_center[1], rugby_center_z]) for (s = [-1, 1]) rotate([s * rugby_seam_angle, 0, 0])
        translate([-50, -rugby_seam_width / 2, 0.45]) cube([100, rugby_seam_width, 50]);
    rugby_ball_shape(-rugby_seam_depth);
}
module rugby_lace_tool() difference() {      // the middle slit, and the laces across
    translate([pot_center[0], pot_center[1], rugby_center_z]) {
        translate([-7.3, -0.6, 0]) cube([14.6, 1.2, 50]);
        for (i = [-2 : 2]) translate([i * 2.9 - 0.65, -2.7, 0]) cube([1.3, 5.4, 50]);
    }
    rugby_ball_shape(-rugby_seam_depth);
}
module rugby_knob_accent() knob_cut() {
    intersection() { rugby_ball_shape(); rugby_seam_tool(); }
    intersection() { rugby_ball_shape(rugby_lace_relief); rugby_lace_tool(); }
}
module rugby_knob_main() difference() { knob_cut() rugby_ball_shape(); rugby_seam_tool(); rugby_lace_tool(); }

// --- The handle: goal posts, straight tubes that cross, without braces -------------------------
module rugby_posts() {
    y0 = box_depth / 2;
    r = handle_tube / 2;
    xm = handle_spacing / 2;
    handle_segment([-xm, handle_bar_y], [xm, handle_bar_y]);                                      // bar
    for (sx = [-1, 1]) handle_segment([sx * xm, y0 + r], [sx * xm, y0 + handle_reach - r]);    // post
}
