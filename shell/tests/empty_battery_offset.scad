// The battery stuck crooked on its foam (up to 1 mm in any
// direction) touches nothing: not the rim, the posts, the body or the slider.
include <../lib/all.scad>

d = 1 - contact;
intersection() {
    union() { full_body(); bottom(); for (p = [-1, 1]) slider(p); }
    union() for (dx = [-d, 0, d]) for (dy = [-d, 0, d]) translate([dx, dy, 0]) block(battery_block);
}
