# Putting a car in the game

A rebuilt car needs no code: the FVC files are read at start. A new one goes through every table below. Nine cars were registered this way on 22 December 2026. Work in this order: tables, seats, build, tests, engine sound, name.

## Tables

The new ID is `LastGarageCar`+1. **IDs 0 to 6 are retired: their rows stay empty and are never reused**, because saves and the network know cars by ID. Copy the row of the nearest car. In the rows marked *, a `static_assert` stops the build when one is missing. The others fail in silence.

| File in `Source/Shadyport` | What goes there |
| --- | --- |
| `Gameplay/Vehicles/ShadyportCar.h` | `LastGarageCar`, the variant name, `GarageCars`. When it applies: `DoorLeaves`, `HasCargoDoors`, `HasTailgate`, `PartCount` |
| `Gameplay/Vehicles/ShadyportPlayableFleet.cpp` * | Collision boxes and the row of `Variants`: slug, shown name, paint `foam`, class, distance to the boot |
| `Gameplay/Vehicles/ShadyportFleetHeight.h` * | `{40, height, height}`, without the aerial |
| `Gameplay/Vehicles/ShadyportDrivingPose.h` | `CushionDrop`, `Profiles`, `Radius`, `WheelTilt` |
| `Gameplay/Vehicles/ShadyportPassengerPose.h` | `HasBackSeat`, `Rear`, `RearTop` and `Drop` |
| `Gameplay/Vehicles/ShadyportRoadDynamics.h` | Row of `Chassis` and its last ID |
| `Gameplay/Vehicles/ShadyportDriving.h` | Row of `road`, wheelbase, mass, `FrontDrive`, and the last ID of the range |
| `Gameplay/Vehicles/ShadyportMotorGears.h` | Gears heard, not driven |
| `Visuals/Vehicles/ShadyportFleetMeshes.cpp` * | Row of `DrawnCar`, `Centres` of the steering wheel, `FleetPane` when the glass is unusual |
| `Gameplay/Equipment/ShadyportCombat.cpp` * | Head of the driver |
| `Gameplay/Modes/Simulation/ShadyportBlockShop.cpp` * | Kind of car |
| `Core/ShadyportPortuguese.inl` | Shown name and kind |

Tests: `ShadyportDamageNet.cpp` * (panes), `ShadyportDamageZonesTest.cpp` * (hits by class), `ShadyportDoorPartsTest.cpp` *, `ShadyportAurochTest.cpp` (`Slug`), `ShadyportExitSideTest.cpp`, `Tests/rules.cpp`, `Tests/auroch_unreal.py` (`CARS`, `TWO_SEATS`), `Tests/Auroch.ps1` (`-Car`), `Tests/fleet_network.py`, `Tests/Measure-FleetFrames.ps1`, `Tests/<Car>.ps1` and `Tests/<car>_uv.py`. Tools: `CARS` in `Tools/Atelier/CarBody/far.py`. Text: `Docs/Identity/Vehicles.md`, `README.md` and the README of the car. Then search the last car's slug, name and ID in the project: this list ages.

A longer table cannot go through Live Coding. It needs a normal build and a new game session. Read [shadyport-driving-tests](../../shadyport-driving-tests/SKILL.md) before touching the driving.

## Parts and what moves them

| Car | Parts, in file order | Copy from |
| --- | --- | --- |
| Four doors | Body, Roda_DE, Roda_DD, Roda_TE, Roda_TD, Hood, Front-1, Front1, Rear-1, Rear1, Boot | `tartan`, `stern` for a saloon |
| Two doors | The same without Rear-1 and Rear1 | `nightline`, `sopra` with the rear window in the lid |
| Engine behind | As two doors, `Hood` is always the front lid and `Boot` the rear one | `rennard` |
| Van | Two sliding `Rear` doors and two leaves `Porta_TE`, `Porta_TD` instead of `Boot` | `proxity` |
| Pickup | As four doors, `Boot` is the tailgate and drops | `ironhorn` |

- The bay file has five parts: Body, base-1, rod-1, base1, rod1.
- The steering wheel is alone in the slot `Bay272A30` of the Body. That is how the loader finds it.
- Never pad with empty parts: the reader refuses them, and the car with them.
- In a wheel every slot but `rubber` and `gasket` is rim, and the rim must end 1 cm under the tread. Anything else and the car does not load. The log says only `FLEET_MESH FAIL load`.
- Put each hub at the tyre radius. Two tyre sizes then need nothing else.
- `BootDistance` is negative when the engine is behind. It alone swaps luggage, lids, smoke, repair and the O key.
- Everything that opens for cargo follows `OpenAngle`, already replicated. A part that also changes place needs its closed place in the damage code, as `SlideAnchors`.
- Twelve moving parts is the limit of `Shapes` in `ShadyportPanels.cpp`. One more and the car silently loses damage, glass and bullet marks. The bullet address has 4 bits, so 16 is the end.
- `FrontDrive` does not follow from the class or from a comment. Set it and read it back, and keep the fourth value of `Chassis` in agreement.

## Glass

Each window is one bit: windscreen 1, rear window 2, front doors 4 and 8, rear doors or quarter panes of a coupe 16 and 32, quarter panes of an SUV 64 and 128. Most cars add up to 63, the van to 13.

- The rear window of a four-door body needs its own line in `FleetPane`, or it counts as something else. The pickup's would have been a windscreen.
- In a coupe, quarter panes are what lies beyond `|Y| + Z/2` of the limit in `DrawnCar`. Measure it in the three levels with `prove_car.py panes <car>`, and choose the middle of the gap. The four coupes needed 109.4 to 117: never copy the limit of another car.
- Glass that opens belongs to its lid. Test it with `-Mode Hatch`.

## Seats

1. Take the row of a car with the same cabin. The Urus cabin moved by dx and dz moves driver, rim, rear seat and steering centre by the same amounts.
2. Under a roof of about 1.30 m, lower the cushion in the mesh (`cabin.py`) before the first run in Unreal. At 1.275 m the cushion sits 27 cm over the road.
3. `STEERING` in `steer.log`: `pan` is the height over the cushion, limit 1.2 cm. Lower the face Z and `CushionDrop` by the same amount. `skinGap` near 1.9 fails in every car with this wheel.
4. `prove_car.py heads <car>`: three characters, and the last one has the tall cut, 4.6 cm over the scalp. The default character is shaved and proves nothing.
5. If the head behind goes through roof or glass, leave the car out of `HasBackSeat` and draw the bench only.

## Tests, in this order

`<Car>.ps1` runs through `python Tools/RunTest.py -n 1 --`, one `-Mode` at a time. `Network`, `Sides` and `Cargo` have two players and take `-n 2`.

1. Compare, Details, Panels, Tyres, Drive, Steer, Far, Colours, Admin, Bay, Marina, and Hatch where the window opens. **Look at every capture**: a mode passes when the pictures exist, not when they are right.
2. Network, Sides, Cargo.
3. The older cars. Keep their rows before touching the loader or the driving, and compare after:

```powershell
python Tools/RunTest.py -n 1 -- .agents/skills/shadyport-vehicles/scripts/prove_car.py rows <folder>
```

4. Garage list, delivery in the city, and every street for a car larger than usual: `prove_car.py garage`, `city` and `roads`, with the car.
5. `Tests/GarageStudio.ps1` for the picture of the garage.
6. Frame time last, with no other Unreal open. Fix the place with `-BayEntry=8` or compare only runs with the same number of draw calls. The starting place is random otherwise, and a run beside other Unreals is worthless.

Results that are not from the new car: the two motorcycles in `TestDamageZones`, `skinGap` in `STEERING`, and `TestRepairHood` where it expects walking to cancel a repair. A mode that fails once and passes in four repeats is still a finding: write it down with the numbers.

Say what was not tested. So far no car was measured in a packaged game or over a real connection with delay.

## Engine sound

Seven layers per car: Idle, KeyStart, Torque, Bass, Exhaust, Intake and Shift, mono PCM16 at 48 kHz, all looping but KeyStart. Generating spends credits.

1. Ask for two takes only: a cold start that settles into idle, and the running engine **held at one constant speed under load**. Describe engine, exhaust and character, "close exhaust microphone, dry, no wind, no traffic". Do not name the car brand.
2. Cut the seven layers from them with a script in `Assets/Vehicles/Audio/Engines/Sources/<car>/`. Close loops where the pulses match, and set the levels of the table in the README of `kouki`.
3. Mix a demo as the game does and let the player choose. **After the yes, never regenerate or retune.**
4. Import with `Tools/Audio/import_car_motors.py`.

The game finds the files by the shown name: `Content/Shadyport/Audio/Engines/<Name_With_Underscores>_<Layer>`. A wrong name gives no error, only the generic engine. After importing or renaming, drive the car with sound on and look for the layers in the log.

## Name

The player chooses it, a maker plus a nickname: Auroch Koloss, Tartan Mulligan, Nightline Kaiju. No real maker or model, no words that look Portuguese, and a flavour of where the real car comes from. Offer names early: the slug, folders and tests follow the maker, and renaming nine cars at the end touched hundreds of files.

To change only the shown name, keep the slug and change: `Variants`, both sides of `ShadyportPortuguese.inl`, the sound files (WAV and asset), the import lists in `Tools/Audio/`, `Tests/fleet_network.py`, `Tests/Measure-FleetFrames.ps1` and the documents.

## Taking a car out

Only when the player asks. Empty its rows and keep the ID. Remove its meshes, sounds, sources, picture, exporter, tests and documents, and give its jobs to another car first: starting car, missions, events and targets of tests. Then search by name, slug, ID and variant name in `Source`, `Tests`, `Tools`, `Config`, `Content`, `Assets` and `Docs`. Ranges such as `Model<=7` do not show up in a search by name.

Some files look like leftovers and are not. `SM_TideBag` is the mission case, `Audio/Rivet` holds the shared rolling and skidding sounds, and Bica is also a backpack.
