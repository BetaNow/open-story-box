// The name font is really there (OpenSCAD would replace it silently)
// and accents are drawn.
include <../lib/all.scad>

assert(font_loaded(font), str("font not found: ", font));
assert(textmetrics("ÉÀÎÖ", size = name_size, font = font).size[1]  // check-release: allow
       > textmetrics("EAIO", size = name_size, font = font).size[1] + 1, "accents are not drawn");
