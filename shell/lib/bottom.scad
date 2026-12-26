// The bottom: screwed plate that fits inside the walls, flush with the
// underside. It carries the posts, stop, support and battery tray of the bare Cardputer, the
// slider guide (the slider is printed inside it, see bottom_with_slider) and the foot recesses.
// Box coordinates.


module bottom_outline() offset(delta = -(wall_thickness + bottom_clearance)) box_outline();

// Slider guide: a block with a straight slot and a V groove on top. The slider is
// printed inside it without touching it (see slider_at). A plinth thickens the bottom around the tab recess.
module guide() translate([guide_min[0], guide_min[1], bottom_thickness - eps])
    cube([2 * guide_half[0], 2 * guide_half[1], guide_top - bottom_thickness + eps]);

module guide_plinth() difference() {   // kept clear of the body pillars
    translate([plinth_min[0], plinth_min[1], bottom_thickness - eps]) cube([plinth_max[0] - plinth_min[0], plinth_max[1] - plinth_min[1], plinth_top - bottom_thickness + eps]);
    for (p = pillars) translate([p[0], p[1], -1]) cylinder(d = pillar_d + 1, h = 20);
}

module guide_slot() {
    translate([slot_min[0], slot_min[1], -1]) cube([slot_size[0], slot_size[1], guide_top + 2]);
    f = slot_size[1] / 2 + 0.02; g = groove_depth;   // the V groove, from one end of the block to the other (a hair wider than the slot)
    hull() for (k = [[f, guide_top - g], [f + g + 1, guide_top + 1]])
        translate([guide_min[0] - 1, guide_center[1] - k[0], k[1]]) cube([2 * guide_half[0] + 2, 2 * k[0], eps]);
}

module rounded_rectangle(half, r) offset(r = r, $fn = 96) square(2 * (half - [r, r]), center = true);

// Recess for the slider tab, under the bottom: its sides rise at 45° to the slot. No flat ceiling.
module tab_recess_2d() translate(guide_center) rounded_rectangle((tab_recess_max - tab_recess_min) / 2, recess_radius);
module tab_recess() {
    t = slot_size / 2 + [0.02, 0.02];   // a hair more than the slot: coincident faces would make a dubious mesh
    translate([0, 0, -1]) linear_extrude(1.01) tab_recess_2d();
    hull() {
        linear_extrude(0.01) tab_recess_2d();
        translate([guide_center[0] - t[0], guide_center[1] - t[1], tab_recess_depth - 0.01]) cube([2 * t[0], 2 * t[1], 0.01]);
    }
}

// Two posts under the Cardputer inserts: the M2 × 10 screws go in from above.
// 45° gussets and a fillet at their foot (outside the battery tray) keep them from snapping off.
post_fillet = 1.5;
gusset_top = 9;                          // 2.3 mm under the board: room for the components underneath
gusset_thickness = 2.4;
function post_centers(i) = i == 0 ? [cardputer_holes[0]] : [for (d = right_screw_play) cardputer_holes[1] + [d, 0]];
module cardputer_posts() {
    b0 = battery_block[0] - [1, 1, 0]; b1 = battery_block[1] + [1, 1, 0];
    h = board_bottom_z - contact - bottom_thickness + eps;
    difference() {
        for (i = [0, 1]) let (c = post_centers(i)) translate([0, 0, bottom_thickness - eps]) difference() {
            intersection() {
                union() {
                    hull() for (t = c) translate(t) cylinder(d = post_d, h = h);
                    hull() for (t = c) translate(t) cylinder(d1 = post_d + 2 * post_fillet, d2 = post_d, h = post_fillet);
                    for (a = i == 0 ? [0, 90, 180] : [0, 90]) translate(c[a == 0 ? len(c) - 1 : 0]) rotate([90, 0, a]) translate([0, 0, -gusset_thickness / 2])
                        linear_extrude(gusset_thickness) polygon([[0, 0], [post_d / 2 + gusset_top - bottom_thickness, 0], [post_d / 2, gusset_top - bottom_thickness], [0, gusset_top - bottom_thickness]]);
                }
                translate([i == 0 ? -200 : right_post_x_min, -100, -1]) cube([400, 200, 50]);
            }
            hull() for (t = c) translate([t[0], t[1], board_bottom_z - bottom_thickness - screw_bite - 1.5]) cylinder(d = pilot_hole_d, h = screw_bite + 3, $fn = 16);
        }
        translate([b0[0], b0[1], bottom_thickness]) cube([b1[0] - b0[0], b1[1] - b0[1], 20]);
    }
}

// Board support: the board rests on its whole width at the bottom, against the battery, and on part of
// both sides. Same height as the posts. The lip behind its edge takes the push of the cables.
module board_support() {
    x0 = board_x0; x1 = cardputer_max[0];
    y0 = board_y0 - board_support_clearance - board_support_lip;      // outside of the lip
    yb = battery_block[0][1] - 1;                             // face against the battery
    z = board_bottom_z - contact - bottom_thickness + eps;
    w = board_support_sides[0]; l = board_support_sides[1];
    c = 0.5; h = board_top_z - bottom_thickness;
    translate([0, 0, bottom_thickness - eps]) {
        translate([x0, y0, 0]) cube([x1 - x0, yb - y0, z]);                               // under the bottom edge
        hull() {                                                                          // lip, chamfered to guide the board in
            translate([x0, y0, 0]) cube([x1 - x0, board_support_lip, h - 2 * c]);
            translate([x0, y0 + c, 0]) cube([x1 - x0, board_support_lip - 2 * c, h - c]);
        }
        translate([x0 - board_stop_clearance - 1, y0 + 1, 0]) cube([w + board_stop_clearance + 1, l + board_y0 - y0 - 1, z]);   // left side, against the stop
        translate([x1 - w, y0 + 1, 0]) cube([w + 0.2, l + board_y0 - y0 - 1, z]);         // right side
    }
}

// Stop along the left edge of the board, clear of the Grove port: in a fall,
// the board rests against it instead of bending its posts. Trapezoid section.
board_stop_clearance = 0.3;
board_stop_y = [board_y0 - 1, board_y0 + 21];   // no higher: the Grove plug, connected, passes above it during assembly
module board_stop() {
    x1 = board_x0 - board_stop_clearance;
    l = board_stop_y[1] - board_stop_y[0];
    translate([0, board_stop_y[0], bottom_thickness - eps]) hull() {
        translate([x1 - 4, 0, 0]) cube([4, l, eps]);
        translate([x1 - 1.5, 0, 0]) cube([1.5, l, board_top_z - bottom_thickness + eps]);
    }
}

// Battery tray: smooth floor (the 2 mm double-sided foam sticks to it) and
// low rim on all 4 sides, 1 mm from the battery; on the post side it merges into
// their feet (flat). Top edges chamfered: nothing sharp against the battery.
battery_rim_h = 4;
battery_rim_thickness = 1.5;
rim_chamfer = 0.6;
module battery_tray() {
    b0 = battery_block[0] - [1, 1, 0]; b1 = battery_block[1] + [1, 1, 0];
    e = battery_rim_thickness; c = rim_chamfer; h = battery_rim_h;
    l = b1[0] - b0[0]; p = b1[1] - b0[1];
    translate([0, 0, bottom_thickness - eps]) difference() {
        hull() {   // outer outline, top edge chamfered
            translate([b0[0] - e, b0[1] - e, 0]) cube([l + 2 * e, p + 2 * e, h - c]);
            translate([b0[0] - e + c, b0[1] - e + c, 0]) cube([l + 2 * (e - c), p + 2 * (e - c), h]);
        }
        translate([b0[0], b0[1], -1]) cube([l, p, h + 2]);
        hull() {   // inner top edge chamfered
            translate([b0[0], b0[1], h - c]) cube([l, p, eps]);
            translate([b0[0] - c, b0[1] - c, h]) cube([l + 2 * c, p + 2 * c, 1]);
        }
    }
}

// Wall under the board, behind the headphone jack: the inside no longer shows through the opening.
module jack_baffle() {
    translate([jack_baffle_x, jack_baffle_y[0], bottom_thickness - eps])
        cube([1.5, jack_baffle_y[1] - jack_baffle_y[0], board_bottom_z - 0.8 - bottom_thickness + eps]);   // 0.8 mm under the board
}

// Labels engraved under the bottom, below the slider recess, on each side
// of the middle of the travel. Mirrored so they read with the box upside down.
label_size = 3;
travel_x = (slot_min[0] + slot_max[0]) / 2;
labels_y = tab_recess_min[1] - 2.5 - label_size / 2;
labels = [for (e = [[label_on, switch_on_direction], [label_off, -switch_on_direction]])
    let (m = textmetrics(e[0], size = label_size, font = font).size)
    [e[0], [travel_x + e[1] * (m[0] / 2 + 1), labels_y], m]];
label_rects = [for (e = labels) [e[1] - e[2] / 2, e[1] + e[2] / 2]];

module bottom_labels() {
    for (e = labels) translate([e[1][0], e[1][1], -1]) linear_extrude(1.4) mirror([1, 0, 0])
        text(e[0], size = label_size, font = font, halign = "center", valign = "center");
}

module bottom() {
    difference() {
        union() {
            linear_extrude(bottom_thickness) bottom_outline();
            for (p = pillars) translate([p[0], p[1], 0]) cylinder(d = pillar_d + 1, h = bottom_boss - contact);
            cardputer_posts();
            board_stop();
            board_support();
            jack_baffle();
            battery_tray();
            guide();
            guide_plinth();
        }
        // screws: through hole and head sunk from below
        for (p = pillars) translate([p[0], p[1], 0]) {
            translate([0, 0, -1]) cylinder(d = screw_clearance_d, h = bottom_boss + 2, $fn = 32);
            translate([0, 0, -1]) cylinder(d = screw_head_d, h = 1 + screw_head_h, $fn = 32);
        }
        // slider slot, and recess underneath for its tab
        guide_slot();
        tab_recess();
        // relief under the nose of the EXT connectors
        translate([ext_block[0][0] - 1.5, board_y1 + 2, bottom_thickness - connector_relief]) cube([plinth_min[0] - 0.05 - ext_block[0][0] + 1.5, 19, 5]);
        // foot recesses
        for (f = feet) translate([f[0], f[1], -1]) cylinder(d = foot_d, h = 1 + foot_recess_depth);
        bottom_labels();
    }
}

// What gets printed: the bottom with its slider inside, in one go. The slider is mid-travel.
module bottom_with_slider() { bottom(); slider_at(0); }
