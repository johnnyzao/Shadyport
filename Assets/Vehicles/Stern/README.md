# Stern Kanzler · S-Class

White four-door luxury saloon modelled from the shape of a Mercedes S-Class, without logos. Extra garage car, variant 12, slug `stern`.

- Source: `Original.glb`, exported by Tripo, 74 076 644 bytes, SHA-256 c2c440d99b423a99bbed8d9aa5c9f70e59a4e2352ae6b64f67e7debf3f0f8f99. It is only the ruler for the shape. The licence for external distribution remains to be confirmed.
- Size: 519.4 cm long, 192.1 wide without mirrors, 150.3 high, axles 310.6 apart.
- Parts: body, bonnet, four doors, boot lid, four wheels, engine bay with two bonnet struts. The front wheels steer.
- Triangles: 59 810, 39 706 and 27 414 in LOD0, LOD1 and LOD2. The Urus has 61 181, 39 775 and 25 551.
- Paint is its own section, so it takes the player's colour. Plates read 07-77.

## Rebuilding from the root

~~~powershell
python -B Tools/Atelier/CarBody/build.py stern --install
python -B Tools/Atelier/CarBody/game_car.py stern --install
powershell -File Tools/Atelier/CarBody/import_atlas.ps1 stern
blender -b --factory-startup -P Tools/Atelier/CarBody/export.py -- stern output/stern-body/carfleet Assets/Vehicles/Stern
~~~

The first command runs `Tests/stern_uv.py`, looks for holes and copies the FVC files to `Plain`, the undressed source. The second makes the light game files in `Content/Shadyport/Fleet` from them and the third brings their texture into Unreal: without it the car wears pieces of another place. The detector reads the inner parts from `Tools/Atelier/CarBody/cars/stern/inner.txt`, because bright metal is outside trim here, and the accepted places from `known.txt`.

## Light car, 23 December 2026

The approved shape with its own drawn 2048 texture, clear coat, lamps with depth that switch on, wheels drawn again and three far levels. The method and the lessons are in [the light car](../../../.agents/skills/shadyport-vehicles/references/light.md).

| Level | Full car | Light car |
| --- | ---: | ---: |
| LOD0 | 59 810 | 41 857 |
| LOD1 | 39 706 | 26 895 |
| LOD2 | 27 414 | 12 838 |
| LOD3 | none | 8 418 |

- Headlamps: the long brow and the two hooks stay in their places, behind clear glass, with two projectors that are new. Tail lamps: the three hooks stay, with a line above, a brake light below and a white reversing lamp on the lid, also new. The part on the lid opens with it and has no glass of its own, because the game takes glass on that part for the rear window.
- Wheels: the same ten pairs of spokes. The bright grooved disc, the dark caliper and the wheel bolts are new.
- Drawn in the texture: diamond seams on the seats, studs behind the grille, slats in the lower mouths, tread and side of the tyres.
- The digits of the plates are also drawn flat under the raised ones, and the two reflectors count as lamps, so the far levels keep both.
- The lining above the belt has a slot of its own, `Bay242933`, that keeps its edges: the eye goes past them through the windows.

Checked without the game: `Tests/stern_uv.py` (undressed car, then `Tests/car_light.py`), `look_for_holes.py` and `see_through.py` with the accepted places in `cars/stern/known_light.txt`, and pictures in Blender. **Not seen in the game**: look of the lacquer and lamps, lamps switching with the driving, doors, bonnet and boot moving, change of levels, dents and broken glass, frame time, two players and a packaged game.

## Shared textures, 22 December 2026 (replaced by the light car)

The car wore the [shared surfaces](../Surface/README.md). Geometry and normals are the accepted ones, only the UVs changed. The finish of every slot is in `../Surface/cars/stern.json`.

| Finish | Where |
| --- | --- |
| paint | body, handles, upper mirror, antenna |
| metal | rims, wheel barrel and backplate, chrome, grille bars |
| gloss | window frames, lower mirror, lamps, mirror glass, displays |
| rubber | tyres (tread on the road face), seals, wipers, cabin black parts, wheel arches |
| plastic | grille back, plates, cabin lining, walls of both bays |
| leather | bolsters, dashboard, steering wheel, red trim |
| suede | seat centres |
| by place (`places` in the finish file) | brake discs and struts metal, engine cover and ribs plastic, red cap gloss. Seen in Blender only, not yet in the game |
| carpet | boot floor, door sills |

Checked:

- The undressed files equal the ones in git. `Tests/stern_uv.py` passes in LOD0 to LOD2 and runs `dress.py stern --check`: 134 260 dressed triangles in 8 files. Hole search, before and after: 0 holes, 0 specks.
- In the game, `Tests/CarSurface.ps1`: white, black, grey, midnight blue and red, and broken glass with flat tyres on one side. Paint covers the body and nothing else changes with the colour.
- `Tests/Stern.ps1` modes Compare, Details and Panels pass and their captures were looked at. Panels shows the doors, bonnet and boot open.

Not checked, because the player asked every session to stop opening the game: draw calls and GPU time before and after (`Tests/CarSurface.ps1 -Car stern -Compare`, no run was made), and `Tests/Stern.ps1` modes Drive and Sides (live doors, one and two players), Tyres, Steer, Far (colour match of the lower levels) and Colours. The two cities and a packaged game were not tried either.

Seen in the captures, and already so before the textures: stepped shadow edges on dark paint, and the plate digits disappear when the end of the car is dented.

## Choices to review

- Name Stern Kanzler. No badges.
- Own engine sound. Drivetrain, gearbox and 120 km/h of the sedan class (`ShadyportMotorGears.h`, `FleetProfile`), on the real wheelbase.
- The cabin is the one of the Urus, 13 cm lower, with its red accents.
- Three seats are used, as in the other cars.

## Validation, 22 December 2026, Development editor

- `Tests/stern_uv.py` passes in the three levels. Smallest gap between tyre and body 0.89 cm, 0.45 cm in LOD2, at up to 32 degrees to each side.
- Hole search: none in LOD0 beyond the accepted places. LOD1 has one finding of 2 cm2 beside the chrome of the front inlet and three specks, LOD2 four specks, all under 3 cm2 and none by the windows.
- After those checks the user marked the strip over the rear side window. The strip now sits on the finished door skin (`frame` in `extras.py`) and turns into the belt in one piece, and the painted strip under the shut line is dark inside the windows (`finish` in `fit.py`). Only door trim and that strip changed. Pictures: `output/classe-s/window`.
- `Tests/Stern.ps1`: every mode passes and every capture was looked at. Compare, Details, Panels, Tyres, Drive, Steer, Far, Colours, Admin, Bay (Porto/Gaia), Marina and Network with two players.
- `Shadyport.TestRoadDynamics`: 108 of 108, and the 99 rows of the older cars are identical to before. `TestRamps` 72, `TestRampLedge` 44, `TestWheelTravel` 44, `TestRollRecovery` 72: no failures.
- Garage menu: chosen there, delivered in the city, entered and driven.
- `Shadyport.TestDamageZones` still FAILS six rows, all of the two motorcycles, the same as before this car.
- `Shadyport.TestSteering` FAILS one limit, as in the Urus and the Golf: the fingers sink 1.9 cm into the rim and the limit is 1.2. Driver height is 0.76 cm, inside its limit.
- `check_car.py` on the GLB FAILS border teeth, 5.7% for a limit of 2%. The accepted Lambo has 8.0%.
- Frame time beside it, editor with other Unreals open, only for comparing: Porto/Gaia 7.4 ms (Urus 7.9, Bica 8.6), Marina 8.3 and 12.1 ms from two random places (Urus 8.3, Bica 8.3). The 12.1 ms view had 2329 draw calls instead of about 1380, so the place differed.

Not tested: a packaged game, network with real delay, damage seen by two players, luggage in the boot, engine sound by ear, driving by a person.
