// The E9 test piece holds the whole guide, the tab recess and both Cardputer posts: the
// board mounts on it exactly as on the real bottom.
include <../lib/all.scad>

linear_extrude(1) difference() {
    union() {
        translate(guide_min) square(guide_max - guide_min);
        tab_recess_2d();
        for (i = [0, 1]) for (t = post_centers(i)) translate(t) circle(d = post_d + 1);
    }
    test_e9_area();
}
