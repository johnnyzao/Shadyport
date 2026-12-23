# Tartan Mulligan · Golf

Extra garage car, variant 11, slug `tartan`. A white five-door hot hatch, without logos.

`Original.glb` was generated in Tripo from the approved picture and exported on 21 December 2026. SHA-256 F2CD9AA9C3DF2ADA9C1AF4774B9FB2816C10C59D59A7E3CB878613A871EAA97B. It is only a ruler: no triangle of it is in the game. The licence for external distribution remains to be confirmed, and so does the likeness to the real car.

## Rebuilding from the root

~~~powershell
python -B Tools/Atelier/CarBody/build.py tartan --install
python -B Tools/Atelier/CarBody/game_car.py tartan --install
powershell -File Tools/Atelier/CarBody/import_atlas.ps1 tartan
blender -b --factory-startup -P Tools/Atelier/CarBody/export.py -- tartan
~~~

The first command draws the body from the lines in `Tools/Atelier/CarBody/cars/tartan/`, runs `Tests/tartan_uv.py`, looks for holes, and keeps the undressed FVC files in `Plain/`. The second makes the light game files from them, and the third brings their texture into Unreal. The fourth refreshes `Tartan.blend` and `Tartan.glb`, for looking at. The game reads only the FVC files. The method is in [shadyport-vehicles](../../../.agents/skills/shadyport-vehicles/SKILL.md).

## Light car, 23 December 2026

The approved shape with 24 % fewer triangles, its own drawn texture, clear coat, new lamps that switch on, wheels drawn again and three far levels. The method and the lessons are in [the light car](../../../.agents/skills/shadyport-vehicles/references/light.md).

| Level | Full car | Light car |
| --- | ---: | ---: |
| LOD0 | 54 552 | 41 234 |
| LOD1 | 36 336 | 25 694 |
| LOD2 | 23 716 | 12 614 |
| LOD3 | 11 294 | 8 695 |

- Texture: one 2048 atlas in `Atlas/`, drawn by `cars/tartan/drawing.py`. The grille is a drawn honeycomb, and the seats and door inserts carry a plaid in their own dark colour.
- Headlamps: clear cover, dark housing, two light guides on the curves of the full car and two projectors.
- Tail lamps: three red bands with dark grooves. The upper and lower are the tail light and the middle one is the brake light. The inner lower corner is the reversing light: its lens is slightly red and it shines white. The inner half opens with the tailgate.
- Wheels: the same ten blades, disc and hub, 1 972 triangles each. Still no calipers.

Checked without the game: `Tests/tartan_uv.py`, which also runs `Tests/car_light.py tartan`. `look_for_holes.py`: 0 holes and 0 specks beyond the places in `cars/tartan/known_light.txt`. `see_through.py`: pass. Blender pictures in white, red and blue, with lamps on, as chrome beside the full car, and of every level.

**Not seen in the game**: look of the lacquer and lamps, the tailgate opening with its half of the lamps, change of levels, bullet dents and frame time. In the third far level the edges of the bumper lip and the wheel arches are ragged from close. It is only used when the car takes about 7 % of the screen.

## Body of the full car

| | LOD0 | LOD1 | LOD2 |
| --- | ---: | ---: | ---: |
| Triangles | 54 552 | 36 336 | 23 716 |

Retouched and installed on 22 December 2026.

4.27 m long, 2.03 m wide with mirrors, 1.45 m high, 2.625 m between axles. Eleven moving parts in the order of the Urus: body, four wheels, bonnet, four doors and hatch. Five more in the engine bay. Three seats are used, as in the other cars. Paint follows the colour of the garage.

## Choices to review

- Plain discs replace the badges and the plates are blank.
- There are no brake calipers. The discs turn with the wheels.
- Own engine recordings, gearbox of the compact class (`ShadyportMotorGears.h`).
- 105 km/h and a drive that favours the front wheels. The real car drives only the front ones.

## Validation

- `python Tests/tartan_uv.py`: parts, pivots, round tyres, panes, clearance of the tyres at 32 degrees to each side, and the three levels.
- `python .agents/skills/shadyport-vehicles/scripts/look_for_holes.py tartan`: the accepted places are in `Tools/Atelier/CarBody/cars/tartan/known.txt`.
- `python Tools/RunTest.py -n 2 -- Tests/Tartan.ps1`: captures and driving in Unreal, one mode at a time with `-Mode`.

Results of 22 December 2026, Development editor:

- Hole search: no holes or specks beyond the accepted ones. Every capture mode passes: Compare, Details, Panels, Tyres, Drive, Steer, Admin, Bay (Porto/Gaia), Marina, Far, Colours (amber, blue, dark) and Network (two players enter, one changes seat, both leave).
- `Shadyport.TestRoadDynamics`: 99 of 99, and the 90 rows of the ten older cars are identical to before. `TestRamps`, `TestRampLedge`, `TestWheelTravel`, `TestRollRecovery`: no failures.
- Garage menu: chosen there, delivered in the city, entered and driven.
- Glass and damage: 11 of 11 shots through the panes. The six failures of `TestDamageZones` are the two motorcycles and were there before the Golf.
- `Shadyport.TestSteering` still prints FAIL, as it does for the Urus: the fingers sink 1.9 cm into the rim and the limit is 1.2. Wheel angle, both hands and seat height are inside their limits.
- Frame time beside the Golf in both cities was no higher than beside the Bica or the Urus. Editor samples with other Unreals open: only good for comparing. A packaged game was not measured.
