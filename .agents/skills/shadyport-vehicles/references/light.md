# The light car with its own texture

The Lambo is the pilot (23 December 2026), accepted by the player the same day. The undressed car in `Assets/Vehicles/<Car>/Plain` stays the approved source and is never edited. One command makes the game files from it:

```powershell
python -B Tools/Atelier/CarBody/game_car.py <car> --install
```

`--from unwrap|bake|paint|files|install` repeats only the last stages. It works in `output/<car>-light` and installs nothing while the look for holes, `see_through.py` or `Tests/car_light.py` complains. Then `import_atlas.ps1 <car>` brings the textures into Unreal without opening the game: a new drawing is not in the game before that. `import_atlas.ps1 materials` makes the shared `M_CarBody` and `M_CarLens` again, only when their recipe in `atlas_material.py` changes. `show_light.py` draws the files in Blender, by day, with `lights`, in a coat colour or as `chrome`.

## What it makes

| | Full car | Light car |
| --- | ---: | ---: |
| LOD0 triangles | 71 043 | 40 776 |
| LOD1, LOD2, LOD3 | none | 27 097, 12 233, 8 606 |
| Texture | shared finishes, one colour each | one 2048 atlas drawn for the car |
| Materials | paint and finishes apart | one, plus window glass and the lamp cover |

- `T_<Car>_Base`: colour, with the paint mask in alpha. `Normal`. `Mask`: shade, roughness, metal and lacquer.
- `M_CarBody` is one clear coat material and `MI_Car_<car>` its textures. The coat colour and the lamps travel as custom primitive data (0 to 3 the coat, 4 to 7 front, tail, brake and reverse), so no car needs a material of its own.
- Lamps are slots of the file: `LampRun`, `LampHead`, `LampTail`, `LampBrake`, `LampReverse`. The cover is the slot `glass`. The loader turns the lamp slots into vertex colour. `AShadyportCar::UpdateLamps` switches them from motion that is already replicated.

## Do another car

1. Copy `cars/lambo/look.py` and change slots, parts, budgets and density. `HINGED`, `COPIES` and `DOORS` take the part names of that car: four doors, a boot lid, or the two rear leaves of a van. `STEERING` stays `Bay272A30`, the slot the game turns. Drop the corrections that are only for the Lambo (`WHEEL`, `INSERT`, `seat`, `steady`).
2. Draw `lamps.py`, `wheels.py` and `drawing.py` for that car. These three are its character: take the way of working from the Lambo, never the shapes. Look first at the concept image, the source and the installed car, and keep the outline of its lamps and the number and form of its spokes.
3. Bring into `fit()` whatever the loader still corrects for that car, so the file holds the final place.
4. Run `mesh` alone until it is right. It takes half a minute: `game_car.py <car> --to mesh`, then `see_through.py <car> --stage output/<car>-light/low.npz` and `look_for_holes.py <car> --fleet output/<car>-light/named`. Only then draw and unwrap.
5. Go round the car with `spot.py`, which enlarges a place beside the full car and marks in red what is missing: every window from outside and above, every wheel, both pillar feet, the lip, the plate, the sills, the lamps, every lid. Then the same with `show_light.py`: by day, with `lights`, in two coats, as `chrome`, and LOD1 to LOD3.
6. Put accepted places in `cars/<car>/known_light.txt`, each seen enlarged, with its reason.
7. Install, then import. Until both are done the car in the game has new geometry and an old look:

```powershell
python -B Tools/Atelier/CarBody/game_car.py <car> --install
powershell -File Tools/Atelier/CarBody/import_atlas.ps1 <car>
```

No C++ changes: the game takes a car as having its own texture when `MI_Car_<car>` exists. `Tests/car_light.py` holds the budgets, the same for every car. They are a ceiling, not a target.

## Several cars at once

- Files of one car (`cars/<car>/`, `Assets/Vehicles/<Car>/`, `output/<car>-light/`, its `.fvc` files and textures) belong to its session. `game_car.py` lets three runs work at once and `import_atlas.ps1` one. The others wait by themselves: never go round them.
- A need of one car goes in its `look.py`. Change `light.py`, `game_car.py`, `see_through.py`, `atlas_blender.py`, `atlas_material.py` or `dress.py` only for a fault that any car could have, as a small edit made on the file as it is at that moment. A change that an accepted car does not need is an option.
- After such a change, prove that the Lambo stayed as it is: `game_car.py lambo --work output/<car>-light/lambo --same` must say `SAME`.
- Add a lesson here only if it helps another car, as one line in the list below or a correction of a line that was wrong.

## Lessons

- **Reduce by piece, not by car.** Skin moves at most .12 cm and keeps its drawn normals. Lining and cabin can lose three quarters. Wheels and lamps are drawn again light instead of being reduced, and keep a bigger share in the far levels, because they are what one recognises from afar.
- **Keep the borders between colours, seams and parts locked near.** Unlocked borders open cracks of light. Only the far levels may cross them.
- **The lining lies against the back of the skin.** Once both are coarser it comes through as dark ticks. Move it back .6 cm (`sink`), drop what is shut inside a thin sheet such as the splitter (`boxed_in`), and do both again after reducing.
- **Leave the lining out of the shade bake**, or it stains the paint in front of it.
- **Hidden faces are found by looking from many directions, finely**: a 1 cm grid, 128 directions, and the neighbours of every face that is seen. A 2 cm grid with 48 directions lost pieces of the dash, the rear bulkhead and the rim, and the user saw the ground through the windows and the wheels. Keep all of the inside above the belt line too.
- **Compare with the full car through the clear glass.** The look for holes takes the windows as closed, so it misses all of this. `see_through.py` draws both cars without glass and back faces and lists where the eye goes further than before. A picture of the whole car is not enough: go close to every window and wheel.
- **Give each finish its own piece of the texture.** When white and blue shared one, their slanted border came out as a staircase of texels. Apart, the border is the edge of the faces.
- **Test long faces along their whole length.** `boxed_in` with four points threw away plates of the dash. What was in plain view on the full car is never thrown away.
- **In a thin plate the lining stops before the other side** when it is moved back, or it frames the plate from the front.
- **Lacquer shows twisted normals** that matt paint hid: a fan of long faces flashes like a white patch. Give the ledge one normal (`steady` in `look.py`).
- **Do not smooth drawn normals again.** It broke the long highlights of the fenders. Compare reflections in `chrome` with the full car.
- **A face thinner than a texel reads its neighbour** and shows as a dark thorn on white paint. `own_texels` gives it a point of its own finish.
- **The game file no longer names its finishes**, so the look for holes runs on the same mesh written with the old slot names (`named/`).
- Check the outline with every face of the car, never through the texture.
- **Tell the texture streamer the scale.** The atlas covers about 1000 cm in one repeat, not 100 like the shared surfaces. With the wrong number the game would load a blurred copy.
- **What the player circled in the pilot**, to look for first in the next car: stairs along the border of two colours at the foot of the pillar, ground seen through the windscreen base, the rear window and the spokes, and a pale patch on the sill. Every automatic check of that day had passed.
- **Pull a sheet back only as far as needed.** A rule that took away any lining crossing the skin opened 8 cm² in the roof. The dark line it was meant to cure was one shelf touching the skin behind the lip: move that piece in `steady`.
- **Hold the borders of the inside in LOD1.** It is still near enough to look in, and a loose lining opened 49 cm² behind the door.
- **Geometry and texture go in together.** A new unwrap with the old atlas paints the car with pieces of another place.
- **Say which picture is from Blender and which from the game.** They have other light, and only the player's look in the game closes a car.
- **Paired parts mirror into each other.** Struts come in pairs without being in `COPIES`, and half of the left one of the Lambo swung on the right hinge. `whole` now sends every image to its own side and `Tests/car_light.py` checks it.
- **Nine cars at once emptied the usage limit in about forty minutes and none was finished.** Three at a time, each to the end. Whoever has to stop writes where it stands before stopping.
- **A lamp may sit on a lid.** `LAMP_PARTS` in `look.py` lets the boot carry its half of the tail lamp. Put no `glass` cover there: on the part `Boot` the game takes that slot for the rear window.
- **Leave small boxes of the cabin whole.** Reduced, the bars of the screen and the slats of the vents become wedges.
- **If a far level tears a grille or a mouth, look at its grid first.** On the Tartan a 4 cm grid had dropped the thin faces, and more triangles did not cure it. `STAYS` keeps near faces that show only through a slit.
- **Two-sided sheets need a crease angle in `budget`.** Panes and folds with their drawn normals hardly reduce, because both sides share their corners. With 40 degrees the sides come apart.
- **Lining round a window must not be moved back.** It is seen against the sky, and .6 cm opens a slit beside the glass. Give it a slot of its own in `steady`, with a small error, and put the seam to the moved part out of sight.
- **Grey stains on the paint in LOD1 may be only Blender.** Lining a millimetre outside the skin is invisible from there but casts a shadow. Turn the shadows off before looking for a fault in the texture or the normals.
- **A small window that changes shape in LOD1** has a flat frame sliding over its glass. `PANES_APART` in `look.py` reduces the glass on its own, near only.
- **Look for a backing sheet behind the old lamp lens** and remove it with the lens, or it draws a dark hairline round the new lamp.
- **One colour may play several roles.** Give a role its own slot in `steady`, a hair apart in colour (`Bay131920`, `Bay131921`). On the Nightline the wheel wells shared the colour of the grille: apart, they hold their border in LOD1 and stay with `FAR_STAYS` in the far levels.
- **Name every new piece of a lamp `Lamp...`, amber too.** A slot outside the names the game lights stays dark but keeps the bigger share of the lamps in the far levels.
- **Carpets and boot walls belong in `LINING`, not in `CABIN`.** What stays in `CABIN` casts shade in the bake and left grey smudges on the rear quarter of the Stern.
- **Draw the digits of the plate flat under the raised ones.** The far levels lose pieces that thin and the plate went blank. Small reflectors get a `Lamp...` slot in `steady`, and the far levels keep them.
- **The floor of a curved lamp follows its lens.** A flat one comes through the glass or leaves the pocket open: on the Stern it is made from points inside the outline, each as deep as the lens there (`cover` in `lamps.py`).
- **Clear lamp covers keep their drawn normals.** The crease angle that lets the two-sided windows reduce breaks the reflection on a curved lamp. The solid pieces under the cover do need a crease (`soft` in the Ironhorn `lamps.py`), or a folded face flashes.
- **Look at LOD2 and LOD3 as pictures, not only as numbers.** With the budgets and the outline passing, the Ironhorn had a torn grille and a black tick on the fuel lid. A larger error with a 2 cm grid gave fewer triangles and a cleaner car.
- **The lining that frames a window stays where it is.** Moved back with the rest, its edge opened slits of sky along the pillars, under the windscreen and beside the back seat. Give it a name of its own in `steady`, out of `BEHIND` and still in `LINING`.
- **A lamp inside another lamp melts away in LOD3.** The brake middle of a round tail lens fell into its ring. Give it an edge of its own, a millimetre in front, and count the lamp slots in every level.
- **Black gaps in LOD2 and LOD3 are small faces that the look threw away**, at door handles and round the plate. Lower the cells a face must win to 1 or 2 and pay for it with more error, not with a coarser grid.
- **A load space is also seen open from far away.** `OPEN_FAR` in `look.py` names the doors that open on it, and LOD2 and LOD3 keep its walls and floor. Without it a loaded van went hollow at 16 m.
- **What stands on one side only stains the other.** Both halves share their texture, so the shade of the plate and of the fuel flap showed on the bare side. `alone(m, slots, parts)` in `look.py` gives those faces a piece of their own.
- **Grey patches on large flat sides in LOD2 and LOD3 are the lining coming through.** `FAR_SINK` moves it back some centimetres in those levels only.
- **Never lose skin in the far levels.** Black thorns along the bonnet were white faces of a few millimetres that the look threw away, 120 in all. `FAR_STAYS` keeps the whole `paint` and the mesh behind a grille, and the simplifier then ends with fewer triangles, not more.
- **A sheet that faces opposite ways on the two sides is mirrored wrong.** On the Auroch the left roof rail faced up and the right one down, so the copy let the sky in above the doors. Turn it in `steady` and give it a slot of its own.
- **Lamps may sit on the boot lid and the rear doors.** Until the evening of 23 December 2026 the game lit only those of the body, so the reverse lamps of three cars and a third brake lamp could never come on. `AShadyportCar::UpdateLamps` now lights every part but the wheels, so a third brake lamp on a lid is a real `LampBrake`. When it is a loose lens, renaming its slot in `steady` is enough: see the Kouki, the Sopra and the Rennard.
