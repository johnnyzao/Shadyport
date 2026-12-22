# Tartan Mulligan · Golf

Extra garage car, variant 11, slug `tartan`. A white five-door hot hatch, without logos.

`Original.glb` was generated in Tripo from the approved picture and exported on 21 December 2026. SHA-256 F2CD9AA9C3DF2ADA9C1AF4774B9FB2816C10C59D59A7E3CB878613A871EAA97B. It is only a ruler: no triangle of it is in the game. The licence for external distribution remains to be confirmed, and so does the likeness to the real car.

## Rebuilding from the root

~~~powershell
python -B Tools/Atelier/CarBody/build.py tartan --install
blender -b --factory-startup -P Tools/Atelier/CarBody/export.py -- tartan
~~~

The first command draws the body from the lines in `Tools/Atelier/CarBody/cars/tartan/`, runs `Tests/tartan_uv.py`, looks for holes, keeps the undressed FVC files in `Plain/` and lets [the shared surfaces](../Surface/README.md) write the textured ones in `Content/Shadyport/Fleet`. The second refreshes `Tartan.blend` and `Tartan.glb`, for looking at. The game reads only the FVC files. The method is in [shadyport-vehicles](../../../.agents/skills/shadyport-vehicles/SKILL.md).

## Body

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

## Shared surfaces, 22 December 2026

The eight game files are the accepted car with the [shared surfaces](../Surface/README.md). Geometry, normals and order are identical. The undressed source is in `Plain/`, equal to the committed files of the day. The finishes are in `Assets/Vehicles/Surface/cars/tartan.json`:

- Metal: rim, blades, hub cap, brake disc, exhausts, mirror glass and the bright trims. Gloss: lamps and displays. Rubber: tyres, shut lines and wheel wells.
- Plastic: grilles, window frames, underside, linings and plates. Suede: seat centres. Leather: seat sides, dashboard, door inserts and steering wheel.

The `places` block of the same finish file gives the engine and the wheels their own finish for a shared colour, without touching the geometry: the engine cover, vents and ribs are plastic, the red cap gloss and the struts metal. Seen in Blender only, not yet in the game. In the main file some slots still hold two different things:

| Slot | Finish | Also covers |
| --- | --- | --- |
| `Bay252D38` | leather | parcel shelf |
| `Bay414D59` | suede | cabin vents, central screen and sills |
| `BayB7252C` | plastic | grille line and wing badge outside, seat piping inside |
| `Bay242932` | plastic | roof lining, luggage tub and engine bay lining |

Checked:

- `Tests/tartan_uv.py` reads `Plain/` and then runs `dress.py tartan --check`: pass, 121 132 dressed triangles in 8 files.
- `look_for_holes.py tartan`: 0 holes and 0 specks before and after.
- Surfaces with the panes apart, counted in the files: 96 slots to 24 in the car, 15 to 5 in the bay. These are not draw calls.
- Unreal Development, TestZone: white, and red with broken panes and flat tyres (`CarSurface.ps1`), and `Tartan.ps1 -Mode Far` in white, compared with the captures of the undressed car. The paint covers the body and nothing else. The hub cap and the brake disc are less bright than before, because they are now metal.
- Blender, flat colours without the textures: the five colours change only the painted parts. On red, the tail lamps and the red trims stand out little.

Not checked in the game. The player asked on 22 December 2026 for no more test runs and opens the game later:

- Black, grey and midnight blue, and red with the glass whole.
- Close views of the cabin, engine bay and luggage room with the textures.
- Doors, bonnet and boot with the dressed files: `Tartan.ps1 -Mode Panels`, `Drive` and `Sides`. `CarSurface.ps1 -Doors` tests only the Lambo.
- Draw calls and GPU time before and after: `python Tools/RunTest.py -n 4 -- Tests/CarSurface.ps1 -Car tartan -Compare`. No performance claim can be made until it runs.
- The two cities, network and a packaged game with the dressed files.
