// A store-bought USB-C plug and headphone plug, pushed all the way in,
// must not hit the wall (their overmold goes through the opening).
include <../lib/all.scad>

intersection() {
    full_body();
    ghost_connectors();
}
