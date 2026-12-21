# Damage by model and zone

The values below are Shadyport balance decisions for characters with 100 health points. Players and bots use the same profile per model.

## Models in the game

| Model | Profile | Head | Upper body | Legs | Contacts per event |
| --- | --- | ---: | ---: | ---: | ---: |
| MK4-A | Conventional rifle | 35 | 30 | 22 | 1 |
| PX9-S | Support pistol | 16 | 12 | 9 | 1 |
| R-880 | Conventional shotgun | 17 | 16 | 11 | up to 7 |
| AWX | Conventional sniper | 150 | 95 | 62 | 1 |
| KA-47 | Automatic rifle, 400 rounds/min | 35 | 28 | 21 | 1 |
| MX7 | Conventional SMG | 24 | 17 | 13 | 1 |
| GR-12 | Semi-automatic shotgun | 10 | 8 | 6 | up to 7 |
| VX-9 | Suppressed SMG, 1000 rounds/min | 21 | 15 | 11 | 1 |
| Desert Hawk | Heavy pistol | 90 | 48 | 34 | 1 |

Each trajectory that hits a character contributes the value of its zone. The server adds up per character and issues a single confirmation. With seven contacts on the torso at point-blank range, the R-880 reaches the ceiling of 110 and the GR-12 adds up to 56. The GR-12 ceiling is 65. One contact on the head is enough for the confirmation to indicate a headshot. The confirmation uses the actual loss of vest and health. The X on the crosshair always keeps the size and thickness of the white cross. It turns orange on headshots and red on the shot that eliminates the opponent, even if it hits the head. Damage absorbed by the vest appears in blue and damage to health in white. When the same shot depletes the vest and takes health, the two values appear separated by a plus sign, first the vest and then the health. An exact break shows only the blue number. The sound priority stays the same.

The server preserves the restrictions on teams, initial protection and civilian immunity in the city. Area effects, vehicles and scoring targets follow their own rules. This table expresses direct damage without distance modifiers or protective equipment.

## Balance by distance · 19 December 2026

The [damage by distance identity](Identity/Damage-Distance.md) sets the curves, the shotgun spread and the time to kill with and without a vest.

The Desert Hawk (tuning of 21 December 2026) fires at most every 225 ms, with 7 rounds in the magazine. To the head it takes 90 up to 25 m and drops to 45 at 60 m, a value it keeps from there on. To the torso and legs it keeps its damage up to 40 m and drops to 80% at 100 m. Without a vest, two headshots are needed up to about 55 m and three further away. To the torso three are needed, in 450 ms at the maximum rate. The recoil rises from the third consecutive shot.

## Pre-V2 references for future models

The historical examples below need review before being used.

Select the profile below or one of those already applied. Look for a variation of about 10% within the subcategory and record exceptions. Visual variants keep the profile. These examples do not add equipment to the catalogue.

| Family | Additional profile | Head | Torso | Arms | Legs |
| --- | --- | ---: | ---: | ---: | ---: |
| Rifles | Light | 84 | 28 | 22 | 20 |
| Rifles | Heavy · AK style | 100 | 34 | 27 | 24 |
| Pistols | Compact | 48 | 20 | 16 | 14 |
| Pistols | Heavy | 85 | 35 | 28 | 25 |
| Pistols | Heavy revolver | 100 | 45 | 36 | 32 |
| Pistols | Special · Deagle style | 100 | 48 | 38 | 34 |
| Precision | Light DMR | 90 | 45 | 36 | 32 |
| Precision | Heavy DMR | 100 | 55 | 44 | 39 |
| Precision | Light sniper | 120 | 75 | 60 | 53 |
| Precision | Heavy sniper | 180 | 100 | 80 | 70 |
| SMGs | Ultralight | 36 | 16 | 13 | 11 |
| SMGs | Light | 40 | 18 | 14 | 13 |
| SMGs | Heavy | 50 | 23 | 18 | 16 |
| LMGs | Light | 60 | 25 | 20 | 18 |
| LMGs | Conventional | 68 | 28 | 22 | 20 |
| LMGs | Heavy | 78 | 32 | 26 | 22 |
| Shotguns | Automatic | 12 | 8 | 6 | 5 |
| Shotguns | Semi-automatic | 15 | 10 | 8 | 7 |
| Shotguns | Heavy | 21 | 14 | 11 | 10 |

## Zones and validation

The server checks the head with its own volume that follows the pose. The body uses a simplified volume. Below −0.15 on the longitudinal axis the legs count. From there to the head the upper body counts, which joins torso and arms with the same damage. The player approved these three zones on 20 December 2026.

In third person, the server rebuilds the view with the orientation sent with the shot. The first surface under the reticle determines the aimed point. An obstacle between the character and that point can block the contact. The players' test range is 200 m. Bots keep 45 m. The resolution uses the server's current pose, without going back in time to compensate for latency.

The `Tests/DamageNet.ps1` trial compares the health on the server, the confirmation on the HUD and the health replicated on two clients. It includes stationary targets at 5, 44, 46, 80 and 120 m, height differences and lateral misses. The `-LagMs` parameter asks Unreal for simulated latency.

When adding a model, record the profile in [ShadyportRules.h](../Source/Shadyport/Gameplay/ShadyportRules.h) in the Shipyard order and update the [in-engine test](../Source/Shadyport/Tests/ShadyportDamageZonesTest.cpp). Open the TestZone in development in an isolated local session with `/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1 -game` and run `Shadyport.TestDamageZones`. The expected result is `SHADYPORT_DAMAGE PASS checks=174/174`. The test uses 200 temporary points to measure the raw damage of 150 and tests the cap by remaining health separately.

## Vehicle glass

Each cabin window breaks on the first impact. The simulation repeats the query after the break and preserves the obstacles between the camera, the character and the target. The occupants have head and torso volumes attached to the seat. Repairing and resetting restore the windows. The replicated mask belongs to the car and is independent of the history of the marks.

A bullet that enters through a broken window goes through seats, headrests, linings, seals and thin seat hardware. It breaks the window on the opposite side and carries on to whatever is behind the car. The sheet metal, the pillars, the rigid interior parts and the occupants still stop it. The `Shadyport.TestDamageZones` trial logs `SHADYPORT_GLASS_CROSS PASS` for each of the six models.

| Model | Cabin windows |
| --- | --- |
| Tidal GT | 4 |
| Bica | 6 |
| Wharf | 3, with no rear window |
| Thunder | 6 |
| Apex | 8, including the two small rear side windows |
| Regent | 6, separated by the centre pillar |

With the DebugGame build, run in PowerShell from the project root.

- `./Tests/GlassNet.ps1 -DebugGame -AllPanes` compares 45 states per client, including each break and the repair of the six models. The server uses a short segment over each pane to check the collision. The files synchronise the stages and each client reads its own replicated car.
- `./Tests/GlassNet.ps1 -DebugGame` and `./Tests/GlassNet.ps1 -DebugGame -Windshield` exercise the shot at the driver's window and at the windscreen, respectively.
- If the engine is not in the Windows registry, give the installation folder with `-EngineRoot`. The captures and logs are kept in `output/glass-net-*`.

## Running people over · 17 December 2026

Whoever is run over is flattened on the ground at the same instant, in the place where they were, and the car passes over them. They get up right after. They lose no health or vest and are never pushed, at any speed.

Any car moving against someone at more than 5 km/h flattens them, from the front, from the side or in reverse. Speed lent by a push from another car also counts, because there is no longer any damage. Below 5 km/h the person holds the car like a wall, without being pushed.

The person is flattened in 0.1 s, spends 0.3 s on the ground and gets up in 1.6 s with the “Getting up alone” of the Knocked study (Elbows): pushes up the chest, gets on all fours, sits on the heels, plants a foot, rests a hand on the thigh and stands up. The clip was recorded from the preview to `Content/Shadyport/Motion/Rise.bin` with `node Tools/Atelier/BakeLift.cjs` (the study lasts 3.5 s and is recorded at 1.6 s), which also stores the height of the hands, knees and feet in the study. Because the street body has other proportions, the game settles those supports on the ground in every frame: it lowers the body down to the knees and feet, tilts the torso from the waist up to 30° and stretches the arms until the hands touch the ground. During those 2 s they are out of action. They stay intact where they fell until they are standing: the car that ran them over passes over them without moving them and, if it stops on top of them, they get up beside it, on the nearest side, which can be the front or the rear. A new pass while they are out of action, from the same car coming back or from another, counts as abuse: a moving car pushes them aside to the nearest side, without dragging them along the road, and a stationary car (below 0.5 m/s) puts them outside it at once. That way nobody can keep them on the ground by driving over them again and again. It skips exits blocked by a wall or by another person. They do not move, jump, shoot, aim or interact. The fall cancels the reload, the use of an item and a revive. Flattened people and occupants do not slow the car. The same car only touches the same person again 0.6 s later.

Rules in `ShadyportImpact::RunOver` ([ShadyportImpactRules.h](../Source/Shadyport/Gameplay/ShadyportImpactRules.h)), applied in `AShadyportCar::RunOver` and `AShadyportCharacter::KnockOver`, pose in `UShadyportBodyMesh`. Tests in the TestZone: `Shadyport.TestRunOver` and `Shadyport.TestRunOverDrive`, the latter with the game running. Fixed scenario in the TestZone, to the right of the entrance: a car of yours, a stationary car with a target in front, and an isolated target in the lane beside it.
