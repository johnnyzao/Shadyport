# Making the piece

Work in `output/<piece>/` until the player approves. Blender is 4.5, in the background, never two heavy renders more at once than the machine takes.

## Image

```powershell
blender -b --factory-startup -P .agents/skills/shadyport-decor/scripts/reference_sheet.py -- Assets/Environments/Interiors/<Piece>/boxes.json output/<piece>
```

Attach the two views to a prompt in the shape of the ones in [nano-banana.md](../../../../Docs/Shipyard/Bay-Interiors/nano-banana.md): same proportions and camera as the block, closed on the left and open on the right, real measurements, materials part by part, two or three marks of use, plain grey background, soft even light, no text, brands, hands or interface. Name the visual language, and for a piece of a room that already has furniture say it belongs to the same family. Save the prompt there. The player generates the image. Do not submit it or spend credits.

A piece without `boxes.json` needs a simple one first: `id`, `size` as W × D × H, `boxes` with `center`, `size`, `group` and `material`, and `motions` with `pivot`, `offset` and `yaw`.

When the PNG arrives, open it, enlarge it and write `CONTROL.md` like the one of the chest of drawers: component, shape and material, technique, control, and the imperfection map with position and size. List the faces you had to infer.

## prop.json

Copy the [example](../assets/prop.json). Axes are Unreal: X forward out of the front, Y, Z up, in centimetres. `boxes.json` uses the same ones, so its numbers can be copied.

| Key | Meaning |
|---|---|
| `id`, `title` | Asset name in English, title shown to the player in the viewer |
| `family`, `sheet` | Texture family and folder that holds it. `.` owns the sheet. Another path borrows it and never changes it |
| `size_cm` | W × D × H, handles included |
| `mount` | `floor` by default, `wall` skips the floor check |
| `budget` | Most triangles allowed in level 0, everything open |
| `content` | Folder under `/Game/Shadyport/Environments`, `Interiors` by default |
| `moves` | Per moving part: `offset_cm` for drawers and slides, `pivot_cm` and `yaw` for doors, `roll` about X for dials and wheels, `label` for the viewer button. `parent` names the part that carries it, `phase` its share of the opening and `through` the parts it may cross, as a bolt does |
| `meshes` | What the game receives. `""` is the closed piece in one mesh, with `hide` for faces nobody sees until it opens. The others split what stays from what moves. A door takes its hinge as `pivot_cm` |
| `collision` | Boxes per mesh, `centre_cm` and `size_cm` |

## Sheet

A piece that borrows a sheet needs no texture work: point `sheet` at it and pick regions from its `regions.json`. If one material is missing, make a small 256 or 512 sheet or a new family. Never repaint a region that another piece uses.

A new family starts from `textures.py` of the chest of drawers and the [material library](../../../../Assets/Shared/Materials/README.md). It writes `T_<family>_BaseColor`, `_Normal` in OpenGL and `_ORM`, plus `regions.json`. Keep a `bevel` strip for worn edges. No light painted into the colour. Take only the general tone from the image.

## Build

Write `build.py` with `prop_kit`. The docstring shows the shape. The `build.py` of the chest of drawers shows a full piece with bevels, trays, runners and handles. It predates the kit and carries its own copy of the same functions.

- Real thickness wherever it opens. Leave out every face that can never be seen.
- 3 mm bevels on level 0 only. They catch the light and make a simple box look built.
- Level 1 drops bevels and small metal, level 2 keeps the outline and the main colours.
- Projections stop at the edge of the region. A face projected the wrong way collapses, and the check calls it a geometry failure: flip `su` or `sv`.
- The kit makes one material. For glass, add a second one by hand and say so in the sheet.

```powershell
blender -b --factory-startup --python-exit-code 1 -P build.py
python .agents/skills/shadyport-decor/scripts/check_prop.py output/<piece>
blender -b <Piece>.blend --python-exit-code 1 -P .agents/skills/shadyport-decor/scripts/render_prop.py -- open.png pair 1 0
```

Also run the GLB checks of nano-banana-blender-pbr. Then look: image beside model at the same angle, profile, back, closed, open, `clay` for the shape, `graze` for the marks, and game distance on each level. Correct what you see before showing it.

## Show

Follow the [preview rules](../../../../Docs/Rules/Previews.md), including the warning that there is no approved base. The [viewer](../assets/viewer.html) goes in a folder as `index.html`, with `prop.json`, `concept.png`, the three GLBs and a copy of a local three.js `lib`, for example the one in `.runtime/previews/shadyport-gr12-01/lib`. The image is expected with the closed view on the left half and the open one on the right. Add the server to `.claude/launch.json`, open it for the player and do not send them a path to hunt for.

Say the triangles, what was inferred and what is still open. Then wait.
