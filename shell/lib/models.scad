// The four models: what changes from one box to another. The body, the bottom, the wiring and the assembly
// are the same for all of them.
include <../models/classic.scad>
include <../models/rugby.scad>
include <../models/football.scad>
include <../models/space.scad>

model_names = ["classic", "rugby", "football", "space"];
assert(len([for (m = model_names) if (m == model) m]) == 1, str("Unknown model: \"", model, "\". Choose classic, rugby, football or space in settings.scad."));

// The value of the current model, from [classic, rugby, football, space].
function by_model(values) = values[search([model], model_names)[0]];

knob_top = by_model([knob_bottom + classic_dial_h, rugby_knob_top, football_knob_top, space_knob_top]);
knob_sweep = by_model([classic_dial_d / 2, rugby_ball_length / 2, football_ball_r, space_ring_r]);   // radius it covers while turning
knob_beside_name = by_model([classic_dial_d / 2, rugby_ball_width / 2, football_ball_r, space_ring_r]);   // the rugby ball lies flat
knob_clear_r = by_model([0, max(21, nut_recess_d + 3) / 2, football_ball_r + 1, space_ring_r + 1.5]);   // no line under the knob

// Colors of the preview: body, decoration, knob, its second color, handle.
model_colors = by_model([
    ["#C9CDD2", "white", "#44484F", "white", "#44484F"],
    ["#12804A", "white", "#F08A24", "#1A1A1A", "white"],
    ["#4FB03A", "white", "white", "#1A1A1A", "white"],
    ["#1C2A63", "white", "#F58A2C", "#F5C542", "white"]]);

// Classic without a name has no second color on its face.
function has_inlay(name = child_name) = model != "classic" || len(name) > 0;
has_grass = grass_stripes && model == "rugby";

module inlay_2d(name = child_name) {
    if (model == "classic") classic_inlay_2d(name);
    else if (model == "rugby") rugby_inlay_2d(name);
    else if (model == "football") football_inlay_2d(name);
    else space_inlay_2d(name);
}
module knob_main() {
    if (model == "classic") classic_knob_main();
    else if (model == "rugby") rugby_knob_main();
    else if (model == "football") football_knob_main();
    else space_knob_main();
}
module knob_accent() {
    if (model == "classic") classic_knob_accent();
    else if (model == "rugby") rugby_knob_accent();
    else if (model == "football") football_knob_accent();
    else space_knob_accent();
}
module handle() handle_with_feet() {
    if (model == "rugby") rugby_posts();
    else if (model == "football") goal();
    else arch();
}
