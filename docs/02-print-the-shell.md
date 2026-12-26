# 2. Print the shell

![The four models: Classic, Rugby, Football and Space](images/3d/models.jpg)

*3D pictures. Only the Rugby model has been printed and mounted so far. The other three have the same box, the same holes and the same screws, but nobody has printed them yet: print the test pieces first, and [tell us](https://github.com/BetaNow/open-story-box/issues) how it went.*

## In this order

1. **The test pieces.** Check `test_e1`, `test_e2`, `test_e5` and `test_e7` at once.
2. **The handle, the knob and the plugs**, whenever you like.
3. **The body and the bottom, last.** `test_e3` and `test_e9` need the bare Cardputer board, so wait until you have done [Open the Cardputer](06-open-the-cardputer.md) and checked them. They are the long prints: it would be a pity to do them twice.

## Choose your files

You only need these files. No 3D software is required.

| Part | File | Color |
|---|---|---|
| Test pieces | [`shell/3mf/test_pieces.3mf`](../shell/3mf/test_pieces.3mf) | any |
| Body, with its drawing | `shell/3mf/<model>_body.3mf` | see below |
| Volume knob | `shell/3mf/<model>_knob.3mf` | see below |
| Handle | `shell/stl/<model>/handle.stl` | see below |
| Bottom, with the switch slider inside | [`shell/stl/common/bottom.stl`](../shell/stl/common/bottom.stl) | same as the body |
| Four plugs that hide the screws | [`shell/stl/common/plugs.stl`](../shell/stl/common/plugs.stl) | same as the body |

`<model>` is `classic`, `rugby`, `football` or `space`.

| Model | Body | Drawing | Handle | Knob | Second color of the knob |
|---|---|---|---|---|---|
| Classic | gray | none | dark gray | dark gray | white mark |
| Rugby | dark green | white | white | orange | black laces |
| Football | light green | white | white | white | black patches |
| Space | dark blue | white | white | orange | yellow ring |

**One color only?** Choose Classic. For its knob, load `knob_main.stl` and `knob_accent.stl` together as one object, and print both in the same color.

## Print settings

They worked for the first box, in PLA, on a Bambu Lab printer.

- 0.2 mm layers, 4 walls, 25 % gyroid infill.
- Handle and knob: 100 % infill. They are the parts a child pulls on.
- Every file is already the right way up. Do not turn anything: the body prints with its top against the build plate, which makes the face smooth.
- No supports, except one small spot on the bottom: see below.
- Two-color parts: open the 3MF and give each part its filament. If the program asks whether to load the geometry only, say yes. Do not move one part without the other.

### The bottom needs one small support

The switch slider is printed inside the bottom, and it cannot come out. The end of its arm hangs in the air over about 6 × 6 mm.

1. Turn **automatic supports off**. They would go into the slot and glue the slider.
2. With the support painting tool, paint only the underside of the cap at the end of the arm.
3. Print without a brim.

`test_e9` needs the same support: it is the same piece, smaller.

## What to check on the test pieces

| Piece | What to check | If it does not fit |
|---|---|---|
| `test_e1` | A button clips in. The potentiometer goes into its square sleeve from below without turning, and its nut screws down in the round recess on top. | `button_clearance`, `nut_clearance` |
| `test_e2` | The screen sits on its four pegs and the whole picture shows in the window. | `peg_clearance`, `window_margin` |
| `test_e3_body` + `test_e3_bottom` | With the board screwed on: a USB-C cable and a headphone plug go all the way in. | tell us, with a photo |
| `test_e5` | An insert goes in straight with the iron at 220 °C, and a screw tightens in it. | tell us |
| `test_e7` | A leg of the handle slides in with almost no play, and its screw holds it. | `handle_clearance` |
| `test_e9` | Remove the support and push the slider both ways: a small crack, then it slides. | `slide_clearance` |

The names in the last column are settings in [`shell/settings.scad`](../shell/settings.scad), each with an explanation. To change one, see “Your own files” below. From then on, print the files from `shell/my-box/`, not the ready-made ones: those do not follow your settings.

## Add a name

The files here have no name. There are two ways to add one.

- **In your slicer.** Most have a text tool. Write between the screen and the buttons, 0.6 mm deep, in the second color.
- **With OpenSCAD**, as on the first box. The name is sized and placed for you, accents included. See below.

## Your own files

1. Install the development version of [OpenSCAD](https://openscad.org/downloads.html#snapshots). On a Mac: `brew install --cask openscad@snapshot`. The older 2021 version is too slow and lacks functions we use.
2. Open `shell/settings.scad` in a plain text editor. Choose the `model`, write the `child_name` between the quotes, change clearances if you need to. Save.
3. To see the result, open `shell/shell.scad` in OpenSCAD and press F5.
4. In a terminal, from the project folder, run:

```bash
bash shell/export.sh
```

Your files are in `shell/my-box/`. The script checks first that no parts touch each other. If something is wrong, it says so and exports nothing.

`shell/my-box/` is private: git ignores it, so a child’s name is never published by accident. If you plan to share your changes, put the name in a file called `shell/child_name.txt` instead of `settings.scad`. Git ignores that one too.

Next: [Wire and solder](03-wiring.md)
