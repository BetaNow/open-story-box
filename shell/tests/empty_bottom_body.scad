// The bottom, in place, must not go into the body.
include <../lib/all.scad>

intersection() {
    bottom();
    full_body();
}
