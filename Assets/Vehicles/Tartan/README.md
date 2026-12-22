# Tartan Mulligan · Golf

Extra garage car, variant 11, slug `tartan`. A white five-door hot hatch, without logos.

`Original.glb` was generated in Tripo from the approved picture and exported on 21 December 2026. SHA-256 F2CD9AA9C3DF2ADA9C1AF4774B9FB2816C10C59D59A7E3CB878613A871EAA97B. It is only a ruler: no triangle of it is in the game. The licence for external distribution remains to be confirmed, and so does the likeness to the real car.

## Rebuilding from the root

~~~powershell
python -B Tools/Atelier/CarBody/build.py tartan --install
blender -b --factory-startup -P Tools/Atelier/CarBody/export.py -- tartan
~~~

The first command draws the body from the lines in `Tools/Atelier/CarBody/cars/tartan/`, runs `Tests/tartan_uv.py`, looks for holes and copies the six FVC files to `Content/Shadyport/Fleet`. The second refreshes `Tartan.blend` and `Tartan.glb`, for looking at. The game reads only the FVC files. The method is in [shadyport-vehicles](../../../.agents/skills/shadyport-vehicles/SKILL.md).

## Body

| | LOD0 | LOD1 | LOD2 |
| --- | ---: | ---: | ---: |
| Triangles | 54 552 | 36 336 | 23 716 |

Retouched on 22 December 2026 and not installed yet: the game still has 54 138, 36 054 and 23 716. Install with the first command above.

4.27 m long, 2.03 m wide with mirrors, 1.45 m high, 2.625 m between axles. Eleven moving parts in the order of the Urus: body, four wheels, bonnet, four doors and hatch. Five more in the engine bay. Three seats are used, as in the other cars. Paint follows the colour of the garage.

## Choices to review

- Plain discs replace the badges and the plates are blank.
- There are no brake calipers. The discs turn with the wheels.
- Own engine recordings, gearbox of the compact class (`AShadyportCar::GearVoice`).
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
