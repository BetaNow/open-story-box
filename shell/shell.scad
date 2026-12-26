// ============================================================================
// SHELL OF THE STORY BOX: open this file in OpenSCAD.
// The settings are in settings.scad. To export the STL files: bash shell/export.sh
// "part" selects what is shown or exported. Parts are rendered in their
// print position (the top of the box against the build plate).
// ============================================================================
include <lib/all.scad>

part = "preview";

// render(): without it, the quick preview of OpenSCAD mixes up the two colors of a part.
module preview() {
    color(model_colors[0]) render() { body(); slider(1); }
    if (has_inlay()) color(model_colors[1]) render() body_inlay();
    if (has_grass) color("limegreen") render() body_grass();
    color(model_colors[2]) render() knob_main();
    color(model_colors[3]) render() knob_accent();
    color(model_colors[4]) render() handle();
    preview_ghosts();
}

// Flips a body part: the top of the box ends up against the build plate.
// It is a rotation (never a mirror), so the name is not reversed.
module flipped() translate([0, 0, box_height]) rotate([180, 0, 0]) children();

module knob_on_bed() translate([-pot_center[0], -pot_center[1], -knob_bottom]) children();

module render_part(p) {
    if (p == "preview") preview();
    else if (p == "ports_check") ports_check();
    else if (p == "body") flipped() body();
    else if (p == "body_inlay") flipped() body_inlay();
    else if (p == "body_grass") flipped() body_grass();
    else if (p == "bottom") bottom_with_slider();   // the slider is printed inside it
    else if (p == "knob_main") knob_on_bed() knob_main();   // both together, like the face
    else if (p == "knob_accent") knob_on_bed() knob_accent();
    else if (p == "handle")   // lying flat
        translate([0, -box_depth / 2, -(handle_z - handle_tube / 2)]) handle();
    else if (p == "plugs") plugs();   // the visible face against the build plate
    else if (p == "test_e1") flipped() test_piece("e1");
    else if (p == "test_e2") flipped() test_piece("e2");
    else if (p == "test_e3_body")   // upside down: the cut face against the build plate, like the body
        translate([0, 0, 30]) rotate([180, 0, 0]) test_piece("e3_body");
    else if (p == "test_e3_bottom") test_piece("e3_bottom");
    else if (p == "test_e5") flipped() test_piece("e5");
    else if (p == "test_e7") flipped() test_piece("e7");
    else if (p == "test_e9") test_piece("e9");   // like the bottom: underside on the build plate, slider inside
    else assert(false, str("unknown part: ", p));
}

render_part(part);
