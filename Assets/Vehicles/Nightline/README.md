# Nightline Kaiju · R34, car 13

White two-door coupe with a boot wing, standard version, without logos. Two doors and two seats: the back bench is only for looking at, because a tall haircut goes through the roof there.

`Original.glb` was generated in Tripo from the approved picture (task 9513a72f-c534-4958-87bf-11f67921ee0d) and exported on 21 December 2026. SHA-256 52D427EA191E62C5741488A1C994A03159EEA2FD9858546153A10BA713A40108. It is only a ruler: no triangle of it is in the car. The licence for external distribution remains to be confirmed, and so does the likeness to the real car.

`Nightline.blend` and `Nightline.glb` are for looking at. The game reads the FVC files.

## Rebuilding

The lines are in `Tools/Atelier/CarBody/cars/nightline/`. The first command builds, checks and refreshes `Plain`. The second makes the light game files from `Plain`, checks and installs them, the third brings the textures into Unreal and must follow at once, and the last refreshes the editable copy:

~~~powershell
python -B Tools/Atelier/CarBody/build.py nightline --install
python -B Tools/Atelier/CarBody/game_car.py nightline --install
powershell -File Tools/Atelier/CarBody/import_atlas.ps1 nightline
blender -b --factory-startup -P Tools/Atelier/CarBody/export.py -- nightline output/nightline-body/carfleet Assets/Vehicles/Nightline
~~~

## Light car, 23 December 2026

The approved shape with 24 % fewer triangles, its own drawn texture (2048), clear coat, new lamps, wheels drawn again and three far levels. The method is in [the light car](../../../.agents/skills/shadyport-vehicles/references/light.md).

| Level | Triangles |
| --- | ---: |
| LOD0 | 41 734 |
| LOD1 | 27 673 |
| LOD2 | 12 633 |
| LOD3 | 8 286 |

- Head lamps: clear cover over a dark housing with two ringed projectors and the amber guide in the corner. Tail lamps: red rings with a dark groove, braking in the middle of the big one, amber in the middle of the small one.
- The small lamps in the rear bumper were all red. The inner third is now white, for reversing.
- Tail and head lamps are on while somebody drives with the engine running, the brake lamps while slowing or with the handbrake, the white ones in reverse. They glow and do not light the road.
- Amber never lights: the game has no indicators. The third brake lamp does not light either, because the game lights only lamps of the body and this one opens with the boot.
- The game tells the glass beside the back seat from the rear window by a limit at 116 cm. `Tests/nightline_uv.py` checks every face in the four levels. The nearest is 2.6 cm away.
- `look.py` parts slots that share a colour but not a role: window frames, wheel wells, dash furniture, and the small boxes of the cabin that stay whole.

Checked without the game: `Tests/nightline_uv.py`, `Tests/car_light.py nightline`, `see_through.py nightline`, `look_for_holes.py` with the accepted places in `cars/nightline/known_light.txt`, and pictures in Blender of every level, two coats, lamps on and chrome.

Installed and imported on 23 December 2026: `IMPORT PASS nightline`, then `Tests/nightline_uv.py` passed on the installed files.

**Not seen in the game**: lacquer, lamps, change of levels, shadows in the far levels, bullet dents, broken windows, open doors, frame time, packaged build.

## Undressed body

The files in `Plain`:

| | LOD0 | LOD1 | LOD2 |
| --- | ---: | ---: | ---: |
| Triangles | 54 572 | 36 356 | 24 424 |

The door gap was closed on 22 December 2026 (`FOLD_BACK`).

4.61 m long, 1.91 m wide with mirrors, 1.36 m high, 2.665 m between axles. Nine moving parts: body, four wheels, bonnet, two doors and boot. Five more in the engine bay.

## Validation, 22 December 2026

- `python -B Tests/nightline_uv.py`: passes.
- `python -B .agents/skills/shadyport-vehicles/scripts/look_for_holes.py nightline --fleet output/nightline-body/carfleet`: nothing beyond the accepted places in `known.txt`.
- Seen in Blender from every side, from below, with everything open and in the three levels.
- In Unreal Development, before the shared surfaces, `Tests/Nightline.ps1` passed in every mode, including two players and a passenger in and out on both sides. Results in `output/skyline-r34/Notes.md`.

## Shared surfaces, 22 December 2026 (replaced by the light car, kept as a record)

Dressed with `Assets/Vehicles/Surface/dress.py nightline`. `Plain/` holds the undressed files, identical to the accepted car at commit fe7dacd4, and is the source for the tools. The game files were written from it. The finish of each slot is in `Assets/Vehicles/Surface/cars/nightline.json`:

| Finish | Where |
| --- | --- |
| body paint | body, bonnet, doors, boot, mirrors, wing |
| metal | rims, brake discs, exhausts, silver trim |
| gloss | lamps, blinkers, dashboard lights |
| plastic | splitter, wing blade, window surrounds, grille, underside, linings, plates |
| rubber | seals, gaps, wheel wells, tyre sides (the road face takes the tread) |
| leather | seat sides, dashboard, steering wheel, red trim |
| suede | seat centres |
| carpet | bay floors, walls of the door openings |

The `places` block of the same finish file gives the engine and the wheels their own finish for a shared colour, without touching the geometry: the engine block and struts are metal, the red cam covers gloss and the strip between them plastic. Seen in Blender only, not yet in the game. In the main file the cooler fins still share the suede of the seat centres (`Bay414D59`), and `Bay1C2026` is the bay floors and the door openings (carpet).

Checked without opening the game:

- `Tests/nightline_uv.py` on `Plain/` and `dress.py nightline --check` on the files of that day passed. Same solid in all eight files.
- `look_for_holes.py nightline`: 0 holes, 0 specks before and after.
- Sections per main file, panes apart: LOD0 75 to 17, LOD1 73 to 17, LOD2 and LOD3 72 to 17. Each bay file 15 to 5. This counts the files. It is not a measurement of draw calls or GPU time.
- The five colours in Blender, on flat materials: only the painted parts change.

**Not done, the player asked for no game runs on that day.** Nothing of the dressed car was seen or measured in Unreal: the finishes, the five colours, broken glass and tyres, the far levels, the doors (`Tests/Nightline.ps1` in Panels, Drive and Sides) and the comparison of draw calls and GPU time. To do it:

~~~powershell
python Tools/RunTest.py -n 1 -- Tests/CarSurface.ps1 -Car nightline -Coat 0   # 0 to 4, then -Worn
python Tools/RunTest.py -n 2 -- Tests/Nightline.ps1
python Tools/RunTest.py -n 4 -- Tests/CarSurface.ps1 -Car nightline -Compare
~~~
