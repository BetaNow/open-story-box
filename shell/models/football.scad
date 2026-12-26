// FOOTBALL (soccer): a pitch on the face, a goal as a handle, a ball as a volume knob.
// Colors: light green body, white lines and handle, white and black ball. Buttons: white, red, white.

// --- The pitch: center circle, two penalty areas, four corner arcs ----------------------------------
module football_lines_2d() {
    x = touchline_x;
    y = pitch_dead_ball;
    for (s = [-1, 1]) {
        line_segment(-x, s * y, x, s * y);                      // goal lines
        line_segment(s * x, -y, s * x, y);                      // touchlines
        for (area = [[31, 18.5], [14, 6.2]]) {                  // penalty area, then goal area
            for (sx = [-1, 1]) line_segment(sx * area[0], s * y, sx * area[0], s * (y - area[1]));
            line_segment(-area[0], s * (y - area[1]), area[0], s * (y - area[1]));
        }
        for (sx = [-1, 1]) intersection() {                     // corner arcs, inside the pitch
            translate([sx * x, s * y]) ring_2d(4);
            translate([sx * (x - 5), s * (y - 5)]) square(10.5, center = true);
        }
    }
    line_segment(-x, 0, x, 0);                                  // halfway line
    difference() { ring_2d(26); translate([-40, -60]) square([80, 45]); }   // center circle, down to the name
}

module football_inlay_2d(name) {
    difference() { football_lines_2d(); obstacles_2d(name); }
    name_2d(name);
}

// --- The volume knob: a ball with twelve black patches, cut below its middle -------------------------
football_ball_r = 13;
football_below_center = 5.5;
football_ink_depth = 0.8;                 // of the black in the white
football_knob_top = knob_bottom + football_below_center + football_ball_r;

// the twelve corners of an icosahedron, where the patches are
golden = (1 + sqrt(5)) / 2;
football_corners = [for (a = [-1, 1]) for (b = [-golden, golden]) each [[0, a, b], [a, b, 0], [b, 0, a]]];

module toward(v) rotate([0, acos(v[2] / norm(v)), atan2(v[1], v[0])]) children();
module football_patches() for (v = football_corners) toward(v) cylinder(r1 = 0, r2 = 6.4, h = 16, $fn = 5);
module football_seams() for (i = [0 : 10]) for (j = [i + 1 : 11])
    let (a = football_corners[i], b = football_corners[j]) if (abs(norm(a - b) - 2) < 0.01)
        hull() for (t = [0.33, 0.67]) toward(a * t + b * (1 - t)) translate([0, 0, 11.5]) cylinder(d = 0.9, h = 3, $fn = 8);

module football_ink() difference() { union() { football_patches(); football_seams(); } sphere(r = football_ball_r - football_ink_depth, $fn = 96); }
module football_in_place() on_shaft() translate([0, 0, football_below_center]) rotate([31.7, 0, 0]) children();   // one patch on top
module football_ball() sphere(r = football_ball_r, $fn = 120);

module football_knob_main() knob_cut() football_in_place() difference() { football_ball(); football_ink(); }
module football_knob_accent() knob_cut() football_in_place() intersection() { football_ball(); football_ink(); }

// --- The handle: a goal ---------------------------------------------------------------------------
module goal() {
    y0 = box_depth / 2;
    xm = handle_spacing / 2;
    handle_segment([-xm, handle_bar_y], [xm, handle_bar_y]);
    for (sx = [-1, 1]) translate([sx * xm, 0, 0]) handle_slice(handle_tube / 2, y0 + 1, handle_bar_y - y0 - 1);
}
