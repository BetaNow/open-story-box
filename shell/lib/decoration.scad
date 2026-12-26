// The white decoration (pitch lines and name) and the
// color split. The white is inlaid flush, 0.6 mm deep.

inlay_z = box_height - inlay_depth;

// OpenSCAD silently replaces a missing font or style: check that the one asked for is really there.
// The font is written "Family" or "Family:style=Style".
function before_colon(s, i = 0) = i >= len(s) || s[i] == ":" ? "" : str(s[i], before_colon(s, i + 1));
function font_loaded(p) = let (f = fontmetrics(font = p).font)
    f.family == before_colon(p) && (before_colon(p) == p || str(f.family, ":style=", f.style) == p);
assert(font_loaded(font), str("Font not found: \"", font, "\". Install it, or choose another font in settings.scad."));

// --- The name ------------------------------------------------------------------------
// Painted in the middle of the pitch, between the screen and the buttons; scaled down if too long or too tall.
function name_scale(m) =
    min(1, (name_band_width - 2) / max(m.size[0], 0.01),
           (name_band_max - name_band_min - 0.5) / max(m.size[1], 0.01));

module name_2d(name = child_name) {
    m = textmetrics(name, size = name_size, font = font);
    translate([0, name_band_y]) scale(name_scale(m))
        translate(-(m.position + m.size / 2)) text(name, size = name_size, font = font);
}

function name_zone_width(name = child_name) = let (m = textmetrics(name, size = name_size, font = font)) m.size[0] * name_scale(m) + 6;

module name_zone_2d(name = child_name) {
    m = textmetrics(name, size = name_size, font = font);
    t = m.size * name_scale(m) + [6, 3];
    translate([-t[0] / 2, name_band_y - t[1] / 2]) square(t);
}

// --- The pitch lines ----------------------------------------------------------------
module line_segment(x0, y0, x1, y1, w = line_width) {
    // horizontal or vertical segment of width w
    translate([min(x0, x1) - w / 2, min(y0, y1) - w / 2]) square([abs(x1 - x0) + w, abs(y1 - y0) + w]);
}

// dashes "dash" mm long, centered on the given positions
module dashes_h(y, xs, dash, w) for (x = xs) line_segment(x - dash / 2, y, x + dash / 2, y, w);
module dashes_v(x, ys, dash, w) for (y = ys) line_segment(x, y - dash / 2, x, y + dash / 2, w);

// The real layout of a rugby pitch: 1 mm = 1 m along its length.
module pitch_lines_2d() {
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
            if (sy > 0 ? (x - 2 > window_max[0] + 2.5 || (x + 2 < window_min[0] - 2.5 && x - 2 > pot_center[0] + knob_length / 2))
                       : abs(x) - 2 > name_zone_width() / 2) x], 4, thin_width);
    }
    line_segment(-xt, 0, xt, 0);                                      // halfway line
    dashes_h(45, [for (m = [-30, -20, -15, 15, 20, 30]) m * pitch_x_scale], 3, thin_width);   // 5 m short of the try line (child side: under the buttons)
    for (sx = [-1, 1]) {                                       // 5 m and 15 m from touch
        dashes_v(sx * 30 * pitch_x_scale, sx < 0 ? [-10, 28, 45] : [-10, 0, 10, 28, 45], 4, thin_width);
        dashes_v(sx * 20 * pitch_x_scale, [28, 45], 4, thin_width);
    }
    dashes_v(20 * pitch_x_scale, [0, 10], 4, thin_width);
}

// What the lines go around, with a margin.
module obstacles_2d(name = child_name) {
    translate(window_min - [2.5, 2.5]) square(window_max - window_min + [5, 5]);
    for (b = button_centers) translate(b) circle(d = button_rim_d + 3);
    translate(pot_center) circle(d = max(21, nut_recess_d + 3));
    name_zone_2d(name);
}

module white_inlay_2d(name = child_name) {
    difference() { pitch_lines_2d(); obstacles_2d(name); }
    name_2d(name);
}

module white_inlay(name = child_name) {
    translate([0, 0, inlay_z]) linear_extrude(inlay_depth + 0.01) white_inlay_2d(name);
}

// Grass stripes in a second green (only when grass_stripes = true).
module grass_stripes_3d(name = child_name) {
    translate([0, 0, inlay_z]) linear_extrude(inlay_depth + 0.01) difference() {
        for (y = [-50 : 20 : 30]) translate([-touchline_x, y]) square([2 * touchline_x, 10]);
        pitch_lines_2d();
        obstacles_2d(name);
    }
}

// --- The colored parts, in box coordinates -----------------------------------------
module body_inlay(name = child_name) intersection() { full_body(); white_inlay(name); }

module body_grass(name = child_name) difference() {
    intersection() { full_body(); grass_stripes_3d(name); }
    white_inlay(name);
}

module body(name = child_name) difference() {
    full_body();
    white_inlay(name);
    if (grass_stripes) grass_stripes_3d(name);
}
