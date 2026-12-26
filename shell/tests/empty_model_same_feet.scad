// Every handle fits the same body: up to the collar, the legs are those of the rugby handle, which was
// printed and mounted on a real box.
include <../lib/all.scad>

module up_to_the_collar() intersection() {
    children();
    translate([-100, 0, -1]) cube([200, box_depth / 2 + 4, box_height + 2]);
}
// 0.01 mm apart, so that identical faces do not count as a difference
module nearly() for (x = [-0.01, 0.01]) for (y = [-0.01, 0.01]) for (z = [-0.01, 0.01]) translate([x, y, z]) children();

difference() { up_to_the_collar() handle(); nearly() handle_with_feet() rugby_posts(); }
difference() { up_to_the_collar() handle_with_feet() rugby_posts(); nearly() handle(); }
