// Rugby: the posts are solid and straight from the end of the leg to the dome: no groove or neck (an
// 11 mm core fits inside them entirely, except at the screws). Same for the bar.
include <../lib/all.scad>
model = "rugby";

difference() {
    translate([0, 0, handle_z]) {
        for (sx = [-1, 1]) translate([sx * handle_spacing / 2, 0, 0]) rotate([-90, 0, 0])
            translate([0, 0, handle_screw_y + 4]) cylinder(d = 11, h = box_depth / 2 + handle_reach - handle_tube / 2 - handle_screw_y - 4);
        translate([-handle_spacing / 2, box_depth / 2 + handle_bar_gap + handle_tube / 2, 0]) rotate([0, 90, 0]) cylinder(d = 11, h = handle_spacing);
    }
    handle();
}
