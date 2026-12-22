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
blender -b --factory-startup -P Tools/Atelier/CarBody/export.py -- stern output/stern-body/carfleet Assets/Vehicles/Stern
~~~

The first command runs `Tests/stern_uv.py`, looks for holes and copies the six FVC files to `Content/Shadyport/Fleet`. The detector reads the inner parts from `Tools/Atelier/CarBody/cars/stern/inner.txt`, because bright metal is outside trim here, and the accepted places from `known.txt`.

## Choices to review

- Name Stern Kanzler. No badges.
- Own engine sound. Drivetrain, gearbox and 120 km/h of the sedan class (`AShadyportCar::GearVoice`, `FleetProfile`), on the real wheelbase.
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
