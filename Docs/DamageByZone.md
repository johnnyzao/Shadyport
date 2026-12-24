# Damage by model and zone

The values below are Shadyport balance decisions for characters with 100 health points. Players and bots use the same profile per model.

## Models in the game

| Model | Profile | Head | Upper body | Legs | Contacts per event |
| --- | --- | ---: | ---: | ---: | ---: |
| MK4-A | Conventional rifle | 35 | 30 | 22 | 1 |
| PX9-S | Support pistol | 28 | 20 | 15 | 1 |
| R-880 | Conventional shotgun | 22 | 18 | 13 | up to 8 |
| AWX | Conventional sniper | 150 | 95 | 62 | 1 |
| KA-47 | Automatic rifle, 400 rounds/min | 40 | 33 | 25 | 1 |
| MX7 | Conventional SMG | 29 | 21 | 16 | 1 |
| GR-12 | Semi-automatic shotgun | 13 | 10 | 7 | up to 8 |
| VX-9 | Suppressed SMG, 1000 rounds/min | 25 | 18 | 13 | 1 |
| Desert Hawk | Heavy pistol | 71 | 38 | 27 | 1 |

Each trajectory that hits a character contributes the value of its zone. The server adds up per character and issues a single confirmation. With eight contacts on the torso at point-blank range, the R-880 adds up to 144 (ceiling 145) and the GR-12 adds up to 80. The GR-12 ceiling is 90. One contact on the head is enough for the confirmation to indicate a headshot. The confirmation uses the actual loss of vest and health. The X on the crosshair always keeps the size and thickness of the white cross. It turns orange on headshots and red on the shot that eliminates the opponent, even if it hits the head. Damage absorbed by the vest appears in blue and damage to health in white. When the same shot depletes the vest and takes health, the two values appear separated by a plus sign, first the vest and then the health. An exact break shows only the blue number. The sound priority stays the same.

The server preserves the restrictions on teams, initial protection and civilian immunity in the city. Area effects, vehicles and scoring targets follow their own rules. This table expresses direct damage without distance modifiers or protective equipment.

## Balance by distance · 19 December 2026

The [damage by distance identity](Identity/Damage-Distance.md) sets the curves, the shotgun spread and the time to kill with and without a vest.

The Desert Hawk (tuning of 21 December 2026, all zones lowered on 24 December) fires at most every 225 ms, with 7 rounds in the magazine. To the head it takes 71 up to 25 m and drops to 45 at 60 m, a value it keeps from there on. To the torso and legs it keeps its damage up to 40 m and drops to 80% at 100 m. Without a vest, two headshots are needed up to about 52 m and three further away. To the torso three are needed, in 450 ms at the maximum rate, and four from about 76 m. With a full vest six are needed. The recoil rises from the third consecutive shot.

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

The server checks three volumes that follow the pose: a sphere for the head, a capsule for the torso and another for the legs. The volume struck decides the zone. The torso includes the arms, with the same damage. The player approved these three zones on 20 December 2026.

In third person, the server rebuilds the view with the orientation sent with the shot. The first surface under the reticle determines the aimed point. An obstacle between the weapon and that point blocks the shot only when it is less than 3.5 m from the weapon. The players' test range is 200 m. Bots keep 45 m. The resolution uses the server's current pose, without going back in time to compensate for latency.

The `Tests/DamageNet.ps1` trial compares the health on the server, the confirmation on the HUD and the health replicated on two clients. It includes stationary targets at 5, 44, 46, 80 and 120 m, height differences and lateral misses. The `-LagMs` parameter asks Unreal for simulated latency.

When adding a model, record the profile in [ShadyportRules.h](../Source/Shadyport/Gameplay/ShadyportRules.h) in the Shipyard order and update the [in-engine test](../Source/Shadyport/Tests/ShadyportDamageZonesTest.cpp). Open the TestZone in development in an isolated local session with `/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1 -game` and run `Shadyport.TestDamageZones`. The expected result is `SHADYPORT_DAMAGE PASS checks=174/174`. The test uses 200 temporary points to measure the raw damage of 150 and tests the cap by remaining health separately.

## Vehicle glass

Each cabin window breaks on the first impact. The simulation repeats the query after the break and preserves the obstacles between the camera, the character and the target. The occupants have head and torso volumes attached to the seat. Repairing and resetting restore the windows. The replicated mask belongs to the car and is independent of the history of the marks.

A bullet that enters through a broken window goes through seats, headrests, linings, seals and thin seat hardware. It breaks the window on the opposite side and carries on to whatever is behind the car. The sheet metal, the pillars, the rigid interior parts and the occupants still stop it. The `Shadyport.TestDamageZones` trial logs `SHADYPORT_GLASS_CROSS PASS` for each model.

The panes of each car come from the glass parts of its mesh files.

With the DebugGame build, run in PowerShell from the project root.

- `./Tests/GlassNet.ps1 -DebugGame -AllPanes` compares 45 states per client, including each break and the repair of each model. The server uses a short segment over each pane to check the collision. The files synchronise the stages and each client reads its own replicated car.
- `./Tests/GlassNet.ps1 -DebugGame` and `./Tests/GlassNet.ps1 -DebugGame -Windshield` exercise the shot at the driver's window and at the windscreen, respectively.
- If the engine is not in the Windows registry, give the installation folder with `-EngineRoot`. The captures and logs are kept in `output/glass-net-*`.

## Leaving a moving car · 24 December 2026

Anyone can leave at any speed, with the same hold as before. Up to 30 km/h it is free. Above that the person loses health by the square of the speed, on the same curve as a fall:

| Speed | Health lost |
| --- | --- |
| 30 km/h | 0 |
| 50 km/h | 8 |
| 80 km/h | 26 |
| 100 km/h | 42 |
| 120 km/h | 62 |
| 150 km/h or more | 100 |

The vest does not absorb it. Reaching zero follows the normal rules for being knocked. Driver and passengers count alike. Forced exits, such as an arrest or a wrecked car, never hurt. Rule in `ShadyportImpact::Exit`, applied in `AShadyportCharacter::Dismount`. Checks in `Tests/ImpactRules.cpp` and `Shadyport.TestExitSide`.

## Running people over · 22 December 2026

The direction of the contact decides whether a car knocks someone down. Nobody loses health or vest. People never slow or stop a car. Any of these knocks:

- **Hit.** The contact lies within about 45° of the car's nose or tail axis (cosine .7) and the car closes at 7 m/s (25 km/h) or more. Only the car's speed counts.
- **Crushed.** The car presses down on them and overlaps by 10 cm. Only someone on the ground or swimming, never in the air.
- **Pinned.** The car shoves them against an obstacle and 12 cm of overlap remain. Any speed, in the air too.

Every other contact shoves the person out of the way: slower cars, doors and sideways slides.

Jumping gives no immunity. With the feet no more than 11 cm below the edge of the bonnet, the contact points up past 45° and the person goes over the car. The collision boxes are steps, so for feet at that height the contact uses the slope that joins each box to the one below it, and the feet follow that slope. An upright tail or grille still knocks. Someone knocked in the air drops to the ground first. A car never carries whoever stands on it (`AShadyportCharacter::SetBase`): it drives out from under them and they drop onto the road behind. A parked car can still be stood on.

The person goes down in 0.8 s, spends 0.2 s on the ground and gets up in 1 s with the “Getting up alone” of the Knocked study (Elbows): pushes up the chest, gets on all fours, sits on the heels, plants a foot, rests a hand on the thigh and stands up. The clip was recorded from the preview to `Content/Shadyport/Motion/Rise.bin` with `node Tools/Atelier/BakeLift.cjs` (the study lasts 3.5 s and is recorded at 1.6 s and played faster to fit), which also stores the height of the hands, knees and feet in the study. Because the street body has other proportions, the game settles those supports on the ground in every frame: it lowers the body down to the knees and feet, tilts the torso from the waist up to 30° and stretches the arms until the hands touch the ground. During those 2 s they are out of action. They stay intact where they fell until they are standing: the car that ran them over passes over them without moving them and, if it stops on top of them, they get up beside it, on the nearest side, which can be the front or the rear. A new pass while they are out of action, from the same car coming back or from another, counts as abuse: a moving car pushes them aside to the nearest side, without dragging them along the road, and a stationary car (below 0.5 m/s) puts them outside it at once. That way nobody can keep them on the ground by driving over them again and again. It skips exits blocked by a wall or by another person. They do not move, jump, shoot, aim or interact. The fall cancels the reload, the use of an item and a revive. The same car only touches the same person again 0.6 s later.

Rules in `ShadyportImpact::RunOver` ([ShadyportImpactRules.h](../Source/Shadyport/Gameplay/ShadyportImpactRules.h)), applied in `AShadyportCar::RunOver` and `AShadyportCharacter::KnockOver`, pose in `UShadyportBodyMesh`. Tests in the TestZone, run together by `Tests/RunOver.ps1`: `Shadyport.TestRunOver` and `Shadyport.TestRunOverDrive`, the latter with the game running. Fixed scenario in the TestZone, to the right of the entrance: a car of yours, a stationary car with a target in front, and an isolated target in the lane beside it.
