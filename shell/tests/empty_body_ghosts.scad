// The body must not touch any component (Cardputer, plugs, screen, buttons, volume).
include <../lib/all.scad>

intersection() {
    full_body();
    ghost_parts();
}
