// The bottom (supports, board stop) must not touch any component.
include <../lib/all.scad>

intersection() {
    bottom();
    ghost_parts();
}
