# Kouki Touge · S14

White two-door coupe with a boot wing, facelift version, without logos. Car 14 of the game, two seats. The integration and its tests are in `output/silvia-s14/Notes.md`.

`Original.glb` was generated in Tripo from the approved picture (task 229b97b6-0f83-4b25-870c-99b38651d733) and exported on 21 December 2026. SHA-256 BF2B7C5E7E78E66FFFB1AFD704927F5CDE950295BC2C4A4AAD998632A411AE17. It is only a ruler: no triangle of it is in the car. The licence for external distribution remains to be confirmed, and so does the likeness to the real car.

`Kouki.blend` and `Kouki.glb` are for looking at. The game reads the FVC files in `Content/Shadyport/Fleet`. They are made from the undressed files in `Plain`, which are the accepted car byte for byte.

## Rebuilding

The lines are in `Tools/Atelier/CarBody/cars/kouki/`. The first command builds, checks and refreshes `Plain`. The second makes the light game files from `Plain`, checks and installs them, the third brings the textures into Unreal and must follow at once, and the last refreshes the editable copy:

~~~powershell
python -B Tools/Atelier/CarBody/build.py kouki --install
python -B Tools/Atelier/CarBody/game_car.py kouki --install
powershell -File Tools/Atelier/CarBody/import_atlas.ps1 kouki
blender -b --factory-startup -P Tools/Atelier/CarBody/export.py -- kouki output/kouki-body/carfleet Assets/Vehicles/Kouki
~~~

## Light car, 23 December 2026

The approved shape with 23 % fewer triangles, its own drawn texture (2048), clear coat, new lamps, wheels drawn again and three far levels. The method is in [the light car](../../../.agents/skills/shadyport-vehicles/references/light.md).

| Level | Triangles |
| --- | ---: |
| LOD0 | 41 341 |
| LOD1 | 26 340 |
| LOD2 | 12 808 |
| LOD3 | 8 888 |

- Head lamps: clear glass over three rooms with a side lamp, a projector and a fluted reflector. Tail lamps: clear glass over the brake, tail, reversing and amber blocks.
- Tail and head lamps are on while somebody drives with the engine running, the brake lamps while slowing or with the handbrake, the white ones in reverse. They glow and do not light the road.
- The amber lenses and the lamps in the bumper are only drawn: the game has no indicators. The third brake lamp stays drawn too, because the game lights only lamps of the body and this one opens with the boot.
- The glass beside the back seat stays in the body. The game tells it from the rear window by a limit at 117 cm, and `Tests/kouki_uv.py` checks every pane in every level. In LOD2 the nearest face is .1 cm from that limit, so check it again after any change of the panes.
- The lining beside the back seat (`Pillar` in `look.py`) is never moved back, or slits open beside the windows. From LOD1 on it crosses the skin by millimetres, seen from behind only. Blender draws its shadow as grey stains on the paint. With the shadows off they are gone. The game material is one sided.

Checked without the game: `Tests/kouki_uv.py`, `Tests/car_light.py kouki`, `see_through.py kouki`, `look_for_holes.py` with the accepted places in `cars/kouki/known_light.txt`, and pictures in Blender of every level, two coats, lamps on and chrome.

Installed and imported on 23 December 2026 at 19:20, after the shared build: `IMPORT PASS kouki`, then `KOUKI_FVC PASS` with the installed files.

**Not seen in the game**: lacquer, lamps, change of levels, shadows in the far levels, bullet dents, broken windows, open doors, frame time, packaged build.

## Undressed body

The files in `Plain`:

| | LOD0 | LOD1 | LOD2 |
| --- | ---: | ---: | ---: |
| Triangles | 53 482 | 35 382 | 24 350 |

4.53 m long, 1.93 m wide with mirrors, 1.295 m high, 2.525 m between axles. Nine moving parts: body, four wheels, bonnet, two doors and boot. Five more in the engine bay.

## Validation, 22 December 2026

- `python -B Tests/kouki_uv.py`: passes.
- `python -B .agents/skills/shadyport-vehicles/scripts/look_for_holes.py kouki`: nothing beyond the accepted places in `known.txt`.
- `Tests/Kouki.ps1`: all thirteen modes pass in Unreal Development, with both cities and two players.
- Not tested: packaged build, network delay, the feel of driving.

## Surfaces, 22 December 2026 (replaced by the light car, kept as a record)

The car uses the [shared surfaces](../Surface/README.md), in all four levels and both files. The finish of each slot is in `Assets/Vehicles/Surface/cars/kouki.json`:

| Finish | Where |
| --- | --- |
| paint | bodywork, takes the five colours |
| metal | wheels, brake discs, exhaust, mirror glass, bright engine parts, hairlines between panels |
| gloss | lamps, number plates, displays, black band round the windows |
| rubber | tyres (tread on the road face), seals, wipers, floor mats, wheel wells, grille and underside |
| leather | seat bolsters, dashboard, door cards, steering wheel, red piping |
| suede | seat centres and door inserts |
| plastic | linings, pillars, grille bars, wheel nuts |
| carpet | door openings, floors of both bays |

The `places` block of the same finish file gives the engine and the wheels their own finish for a shared colour, without touching the geometry: the engine block and struts are metal, the cam cover and radiator plastic, the red strip gloss. Seen in Blender only, not yet in the game. Slots that still share one finish: `Bay414D59` (seat centres, fog lamp housing), `Bay7C828A` (brake discs, panel hairlines), `Bay1C2026` (door openings, bay floors). `fit.py` needed no change, it does not read the game files.

Files, with the installed version:

- `python -B Tests/kouki_uv.py` passes. It reads `Plain` and also runs `dress.py kouki --check` (120 015 dressed triangles in 8 files, same solid as `Plain`).
- `look_for_holes.py kouki`: 0 holes, 0 specks.
- Sections 76 to 17 in the main file and 15 to 5 in the bay, panes apart. This is a count in the files, not a measurement in the game.

In Unreal Development, before the game was closed to tests at the player's request:

- The five colours and the worn car (all windows broken, two tyres gone) were seen in pictures: only the bodywork changes colour. Those pictures have the window band and the grille in plastic. The band looked like stone in the sun, so it became gloss and the grille rubber.
- Details, Panels, Far, Colours, Compare, Tyres, Drive, Steer, Admin, Bay, Marina, Network, Sides and Cargo pass in `Tests/Kouki.ps1`. Bay, Marina, Tyres, Network, Sides and Cargo ran with the final finishes, and the band is a clean black in the pictures of both cities. The others ran with the first ones.

Still to do in the game:

- Draw calls and GPU time, undressed and dressed. Not measured: `python Tools/RunTest.py -n 4 -- Tests/CarSurface.ps1 -Car kouki -Compare`.
- The five colours, the worn car, Details and Panels again with the gloss band and rubber grille.
- `-Mode Hatch`, packaged build and network delay.
- `CarSurface.ps1 -Doors` gives 0 errors but stops at car 7, so it never opens the doors of this car. Panels, Drive and Sides do.
