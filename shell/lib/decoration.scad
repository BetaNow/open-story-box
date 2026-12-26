// What the decorations share: the name, the lines, what they go around, and the color split.
// The decoration is inlaid flush, 0.6 mm deep. The drawing of each model is in shell/models/.

inlay_z = box_height - inlay_depth;

// OpenSCAD silently replaces a missing font or style: check that the one asked for is really there.
// The font is written "Family" or "Family:style=Style".
function before_colon(s, i = 0) = i >= len(s) || s[i] == ":" ? "" : str(s[i], before_colon(s, i + 1));
function font_loaded(p) = let (f = fontmetrics(font = p).font)
    f.family == before_colon(p) && (before_colon(p) == p || str(f.family, ":style=", f.style) == p);
assert(font_loaded(font), str("Font not found: \"", font, "\". Install it, or choose another font in settings.scad."));

// --- The name ------------------------------------------------------------------------
// Between the screen and the buttons; scaled down if too long or too tall. A name wide enough to reach
// the volume knob is moved lower, and made smaller, to stay beside it.
name_low_max = min(name_band_max, pot_center[1] - knob_beside_name - 1);

function name_size_in(m, top) =
    let (s = min(1, (name_band_width - 2) / max(m.size[0], 0.01), (top - name_band_min - 0.5) / max(m.size[1], 0.01)))
    [m.size[0] * s, m.size[1] * s, s, (name_band_min + top) / 2];
function name_fits(n) = circle_rect_gap(pot_center, knob_beside_name, [[-n[0] / 2, n[3] - n[1] / 2], [n[0] / 2, n[3] + n[1] / 2]]) >= 1;
// [width, height, scale, middle] of the name as it is drawn
function name_box(name) = let (m = textmetrics(name, size = name_size, font = font), n = name_size_in(m, name_band_max))
    name_fits(n) ? n : name_size_in(m, name_low_max);

module name_2d(name = child_name) if (len(name) > 0) {
    m = textmetrics(name, size = name_size, font = font);
    n = name_box(name);
    translate([0, n[3]]) scale(n[2]) translate(-(m.position + m.size / 2)) text(name, size = name_size, font = font);
}

// The area kept clear around the name.
function name_zone_width(name = child_name) = len(name) > 0 ? name_box(name)[0] + 6 : 0;
module name_zone_2d(name = child_name) if (len(name) > 0) {
    n = name_box(name);
    translate([-n[0] / 2 - 3, n[3] - n[1] / 2 - 1.5]) square([n[0] + 6, n[1] + 3]);
}
function off_the_name(p, r, name) = len(name) == 0 ||
    (let (n = name_box(name)) circle_rect_gap([p[0], p[1]], r, [[-n[0] / 2 - 3, n[3] - n[1] / 2 - 1.5], [n[0] / 2 + 3, n[3] + n[1] / 2 + 1.5]]) > 0);

// --- The lines ------------------------------------------------------------------------
module line_segment(x0, y0, x1, y1, w = line_width) {
    // horizontal or vertical segment of width w
    translate([min(x0, x1) - w / 2, min(y0, y1) - w / 2]) square([abs(x1 - x0) + w, abs(y1 - y0) + w]);
}

// dashes "dash" mm long, centered on the given positions
module dashes_h(y, xs, dash, w) for (x = xs) line_segment(x - dash / 2, y, x + dash / 2, y, w);
module dashes_v(x, ys, dash, w) for (y = ys) line_segment(x, y - dash / 2, x, y + dash / 2, w);

module ring_2d(r, w = line_width) difference() { circle(r = r + w / 2, $fn = 160); circle(r = r - w / 2, $fn = 160); }

// What the lines go around, with a margin.
module obstacles_2d(name = child_name) {
    translate(window_min - [2.5, 2.5]) square(window_max - window_min + [5, 5]);
    for (b = button_centers) translate(b) circle(d = button_rim_d + 3);
    translate(pot_center) circle(r = knob_clear_r);
    name_zone_2d(name);
}

module inlaid() translate([0, 0, inlay_z]) linear_extrude(inlay_depth + 0.01) children();

// --- The colored parts, in box coordinates -----------------------------------------
module body_inlay(name = child_name) if (has_inlay(name)) intersection() { full_body(); inlaid() inlay_2d(name); }

module body_grass(name = child_name) if (has_grass) intersection() { full_body(); inlaid() rugby_grass_2d(name); }

module body(name = child_name) difference() {
    full_body();
    if (has_inlay(name)) inlaid() inlay_2d(name);
    if (has_grass) inlaid() rugby_grass_2d(name);
}
