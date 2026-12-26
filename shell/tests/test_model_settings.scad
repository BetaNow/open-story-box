// Each model is complete: every color of its parts is defined, and its name is known.
include <../lib/all.scad>

assert(len(model_colors) == 5, str("colors missing for ", model));
assert(has_inlay("NAME"), "a name must always show");
assert(model == "classic" || has_inlay(""), "this model has a drawing even without a name");
