# 11. Make your own model

A model is a drawing on the face, a handle, a volume knob, and four colors on the screen. The box itself never changes, so your model fits the same parts and the same wiring.

You need [OpenSCAD](https://openscad.org/downloads.html#snapshots) (development version) and a text editor.

## The shell

Each model is one file in [`shell/models/`](../shell/models). The easiest way is to copy the closest one, for example `space.scad` to `farm.scad`, and to rename everything that starts with `space_`.

A model gives:

| Module | What it draws |
|---|---|
| `farm_inlay_2d(name)` | the drawing on the face, in 2D, name included |
| `farm_knob_main()` and `farm_knob_accent()` | the two colors of the volume knob |
| a handle shape | what you see of the handle; its legs are added for you |

Then add it to [`shell/lib/models.scad`](../shell/lib/models.scad): its file, its name in `model_names`, and one more value in every list of `by_model([...])`. Add its name to `MODELS` in `shell/tests/run.sh`, and its colors to `colors()` in `shell/export.sh`.

Rules that keep it printable and safe:

- The origin is the center of the box. The child is at the bottom (y negative), the handle at the top. Units are millimeters.
- Lines are at least 0.9 mm wide.
- Use `obstacles_2d(name)`, as the other models do: it keeps the drawing away from the screen, the buttons, the knob and the name.
- Draw the knob around the origin with `on_shaft()`, and wrap it in `knob_cut()`. This gives it the right underside and the hole for the shaft.
- The knob stays within 17 mm of the shaft, so that it does not stick out past the box.
- No small part that a child could pull off: colors are set into each other, never glued on top.

Check it:

```bash
bash shell/tests/run.sh
```

The tests turn the knob all the way round, try very long names, and check that every part is a closed solid. Then set `model = "farm";` in `shell/settings.scad` and run `bash shell/export.sh`.

## The screen

- `firmware/lib/storybox_core/src/model.h` and `model.cpp`: add the name.
- `theme.cpp`: add the color of the shell. The other colors are worked out from it. Real screens look lighter than your computer: choose a darker color than you think.
- `scenes.cpp`, function `marker()`: draw the small object that moves along the playback bar, in about 28 × 28 pixels.
- `web/lib/settings.js`: add it to the list on the parents’ page.
- `tools/mock-server.mjs`: add it to the accepted models.

See the result without a box:

```bash
bash tools/screen-preview/preview.sh preview.png farm
```

## Share it

Send a pull request, with a photo if you printed it. Do not use characters, logos or drawings that belong to someone else.
