// Layout rules: every part has its place, with the required gaps.
include <../lib/all.scad>

function rect2(b) = [[b[0][0], b[0][1]], [b[1][0], b[1][1]]];
board_rect = rect2([cardputer_min, cardputer_max]);
screen_rect = rect2([screen_board_min, screen_board_max]);
sleeve_rect = [pot_center - [pot_sleeve / 2, pot_sleeve / 2], pot_center + [pot_sleeve / 2, pot_sleeve / 2]];
slot_rect = [slot_min, slot_max];
corner_size = corner_half_size(corner_radius, corner_smoothing);

// --- the box ---
assert(box_width <= 130 && box_depth <= 135, "box too large");
assert(box_depth + handle_reach <= 256, "box and handle larger than the build plate");

// --- the Cardputer ---
// 0.7 mm of clearance: the board, screwed to its posts, must never be pushed against the wall
assert(inner_max[0] - cardputer_max[0] >= 0.7, "not enough clearance between the board and the right wall");
assert(inner_max[0] - cardputer_max[0] <= 1, "Cardputer too far from the right wall");
assert(inner_max[1] - cardputer_max[1] >= 20, "EXT connector room too short");
assert(cardputer_min[0] >= inner_min[0] && cardputer_min[1] >= inner_min[1], "Cardputer outside the box");
// --- bare Cardputer, screwed down, protected battery ---
batt_rect = rect2(battery_block);
for (t = cardputer_holes) {
    assert(circle_rect_gap(t, post_d / 2, batt_rect) >= 1.5, "a post is too close to the battery");
    assert(circle_rect_gap(t, post_d / 2, rect2(ext_block)) >= 1, "a post touches the EXT connectors");
}
assert(screw_bite >= 4, "the M2 screws do not bite enough into the posts");
assert(board_bottom_z - bottom_thickness >= screw_bite + 1, "posts too short for the screw");
assert(cardputer_max[2] + 5 <= screen_board_min[2] - screen_wires, "not enough air between the Stamp module and the screen");
assert(board_top_z + bare_insert[1] + m2_screw_head[1] + 3 <= screen_board_min[2] - screen_wires, "screw heads against the screen");
assert(grille_max[0] + 0.8 <= box_depth / 2 - corner_size && grille_min[0] >= -box_depth / 2 + corner_size,
       "speaker grille in the rounded corner");
assert(inner_max[1] - cardputer_max[1] >= ext_holder + ext_connector_length + 2, "no room for the EXT connectors and their wires");

// --- the buttons ---
for (b = button_centers) {
    assert(circle_rect_gap(b, button_counterbore_d / 2, board_rect) >= 3, "button too close to the Cardputer");
    assert(b[1] - button_counterbore_d / 2 >= inner_min[1] && abs(b[0]) + button_counterbore_d / 2 <= inner_max[0],
           "button outside the box");
    for (p = pillars) assert(norm(b - p) - button_counterbore_d / 2 - pillar_d / 2 >= 1, "pillar against a button");
}

// --- the volume ---
assert(rect_gap(sleeve_rect, board_rect) >= 2, "volume too close to the Cardputer");
assert(rect_gap(sleeve_rect, rect2(grove_block)) >= 2, "volume against the Grove connector");
assert(rect_gap(sleeve_rect, screen_rect) >= 2, "volume against the screen");
for (b = button_centers) assert(circle_rect_gap(b, button_counterbore_d / 2, sleeve_rect) >= 2, "volume against a button");
assert(sleeve_rect[0][0] >= inner_min[0] + 1, "volume against the wall");

// --- the screen ---
assert(screen_rect[0][0] >= inner_min[0] && screen_rect[1][0] <= inner_max[0], "screen too wide for the box");
assert(screen_pins_y > cardputer_max[1] && screen_pins_y <= inner_max[1] - 2, "screen pins badly placed");
assert(window_min[0] >= screen_rect[0][0] && window_max[0] <= screen_rect[1][0], "window wider than the screen");
assert(window_min[1] >= screen_rect[0][1] && window_max[1] <= screen_rect[1][1], "window longer than the screen");
assert(image_min[0] >= window_min[0] && image_max[1] <= window_max[1], "image cut off by the window");

// --- the heights ---
assert(cardputer_max[2] + 5 <= face_underside - screen_thickness - screen_wires, "not enough air under the screen");
assert(button_length + 1 <= box_height - bottom_thickness, "buttons too long");

// --- the pillars and screws ---
for (p = pillars) {
    for (r = [board_rect, rect2(ext_block), rect2(grove_block), screen_rect, sleeve_rect, slot_rect])
        assert(circle_rect_gap(p, pillar_d / 2, r) >= 1, str("pillar ", p, " is on a component"));
    assert(abs(p[0]) <= inner_max[0] && abs(p[1]) <= inner_max[1], "pillar outside the box");
}
assert(pillar_relief >= screw_max_length - under_screw_head - insert_length + 1, "a 16 mm screw would bottom out");
assert(bottom_boss - screw_head_h >= 1.5, "not enough material under the screw head");

// --- the ports, in the right part of the wall ---
assert(usbc_center[0] + usbc_opening[0] / 2 <= box_depth / 2 - corner_size, "USB-C in the rounded corner");
assert(jack_center[0] + jack_opening_d / 2 <= box_depth / 2 - corner_size, "headphone jack in the rounded corner");
assert(usbc_center[1] + usbc_opening[1] / 2 <= face_underside - 1, "USB-C too high");
assert(jack_center[1] - jack_opening_d / 2 >= bottom_thickness + 1, "headphone jack too low");
assert(grille_max[1] - grille_min[1] >= 2, "no room for the grille");

// --- the slider and the feet ---
assert(rect_gap(slot_rect, rect2(ext_block)) >= 1, "slider against the EXT connectors");
assert(guide_min[1] >= cardputer_max[1], "slide guide under the Cardputer");
for (f = feet) {
    for (p = pillars) assert(norm(f - p) >= foot_d / 2 + screw_head_d / 2 + 1, "foot on a screw");
    assert(circle_rect_gap(f, foot_d / 2, [slot_rect[0] - [3, 3], slot_rect[1] + [3, 3]]) >= 1, "foot on the slider");
}

// --- the name ---
assert(name_band_max - name_band_min >= name_size + 2, "no room for the name");
// --- volume: the nut screws into a round recess, just its size, hidden under the knob ---
recess_floor = box_height - nut_recess_depth;
// even with the shortest thread measured, the nut is fully on it (with a margin)
assert(pot_boss_bottom + pot_thread_min >= recess_floor + pot_nut_thickness + 0.5, "the thread is too short for the nut in its recess");
assert(recess_floor - pot_boss_bottom >= 2, "face too thin under the nut");
assert(nut_recess_depth >= pot_nut_thickness, "the nut sticks out of its recess");
// the nut goes in and turns; the knob covers the whole recess (1 mm on each side)
assert(nut_recess_d >= pot_nut_flats / cos(30) + 1, "recess too narrow: the nut cannot turn in it");
assert(nut_recess_d <= knob_width - 2, "nut recess wider than the knob: it shows around it");
// the recess stays inside the boss, without piercing the face around it; the boss does not touch the wall
assert(pot_boss_side >= nut_recess_d + 3, "the nut recess spills over the boss");
assert(pot_center[0] - pot_boss_side / 2 >= inner_min[0] + 0.3, "volume boss against the wall");
