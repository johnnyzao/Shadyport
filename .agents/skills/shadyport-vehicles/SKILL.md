---
name: shadyport-vehicles
description: Build, rebuild or repair Shadyport cars and other bodied vehicles with clean panels, paint and seams. Use when a car in the game has defects (paint split across parts, colours bleeding between materials, torn panels, jagged seams, loose triangles, holes when something opens), when a 3D car arrives as a file, from Tripo or elsewhere, and has to become a game car, or when creating a new car. Excludes paint jobs on approved bodies (shadyport-skins), driving physics and audio.
---

# Shadyport Vehicles

Apply the [root rules](../../../AGENTS.md), [shadyport-graphics](../shadyport-graphics/SKILL.md), [Assets](../../../Docs/Rules/Assets.md) and [Tripo polish](../../../Docs/Tripo-Polish.md). For a new or redesigned car also follow the concept image and authorisations of [nano-banana-blender-pbr](../nano-banana-blender-pbr/SKILL.md). A delivered file or an already approved car needs no new concept.

## The rule

**The source mesh is a ruler, never the game mesh.** Material borders and panel gaps are drawn as lines first and become edges of a new mesh. Do not decimate the source and cut it afterwards: decimation moves the edges away from the real borders, and every cut then leaves slivers, teeth and paint on the wrong side. That is what broke the first Urus and Lambo.

The shared builder is `Tools/Atelier/CarBody/`. Ten cars were made with it, each with its lines in `cars/<car>/`. Copy the one whose doors, lids and engine are nearest: the table is in [Drawing the body](references/drawing.md).

## Choose the path

| Situation | Path |
| --- | --- |
| The car is in the game and looks wrong | [Repair](references/repair.md): find the defects, name their cause, then rebuild only what the cause demands |
| A GLB arrives, from Tripo or elsewhere | [Intake](references/intake.md): measure it, split it into solids and skin, then build |
| There is only an idea or a picture | Concept and authorisation first, then the intake path |

Both paths meet in [Drawing the body](references/drawing.md), which holds the lines, the regions and the lessons behind each rule. Read it before writing or changing a `car.py`. Then both go through the five gates of [Closing the body](references/closing.md), which also lists every defect seen so far with its cause and fix. Read it before adding a solid, when the player circles a hole, shard or line, and before installing. A new car then goes through [Putting a car in the game](references/game.md): tables, parts, glass, seats, tests, engine sound and name. It also says how to take a car out. Budgets and measurements are in [measurements](references/measurements.md).

## The build

1. **Measure.** `intake.py` puts the source in game centimetres (+X nose, driver at −Y, ground at z 0), takes out the solids and writes four depth sheets.
2. **Separate.** Name what is not skin: wheels, mirrors, wing, fins, blades, handles, exhausts, badges. Left in, they hide the body behind them and bend it.
3. **Draw.** Outline, arches, glass, lamps, gaps, colour borders and creases, as fair curves through few points on one half.
4. **Build.** One command surfaces, meshes, joins the sheets, folds the panel edges, adds the solids, lines the openings and writes the FVC files.
5. **Close.** Run the detector and enlarge every finding and every corner where three sheets meet. The installer refuses a car with unexplained findings.
6. **Look.** Glossy paint under strip lights, close, from every side, then with everything open.
7. **Test, install, look again in Unreal.** The files in Blender are not the result. The game captures are, and the player's eyes decide: they look from a metre away, so enlarge the captures before saying a car is ready.

```powershell
python -B Tools/Atelier/CarBody/build.py <car>
```

`--measure` makes new sheets, `--lod 0` builds one level, `--install` copies to `Content/Shadyport/Fleet`. It works in `output/<car>-body`, runs `Tests/<car>_uv.py`, and before installing runs `look_for_holes.py`. It also makes the far level (LOD3) with `far.py`. The first time a car is installed, create its empty LOD files in `Content/Shadyport/Fleet`: the installer skips names that are not there. **A retouch that was built and not installed is not in the game**: say so in the README, and install or drop it before closing.

```powershell
blender -b --factory-startup -P Tools/Atelier/CarBody/view.py -- output/<car>-body/carfleet <car> output/<car>-body/r 0
```

The last number is the set of views: 0 three quarters and side, 1 front, rear and above, 2 everything open, 3 doors and glass.

After installing, `export.py` refreshes the editable `.blend` and `.glb` of the car. The game reads only the FVC files.

## Its own texture, levels, lacquer and lamps

A finished body is then made light and gets one texture drawn for it, clear coat, lamps that switch on and three far levels: [The light car](references/light.md). The Lambo was the pilot and the player accepted it. Every other car follows the same path, one session per car, and each is closed only when the player has seen it in the game.

## Where things sit in the real car

Check which end holds the engine before modelling the bays. A mid-engined car carries luggage in the nose and the engine behind the seats. In the game this is one sign: a negative `Boot` distance in the table of `ShadyportPlayableFleet.cpp`. It moves storage, the lid that opens with it, the bag, smoke, repair, the O key and the engine damage zone to the right end. Model the bays to match: a lined empty space where the luggage goes, a recognisable engine at the other end, and the struts under the engine cover.

## Finished means

- `look_for_holes.py` reports 0 holes and 0 specks on the installed files, and every line of `cars/<car>/known.txt` has a reason that was seen enlarged.
- `audit_game_car.py` shows no loose painted shards, no fixed paint and no asymmetry that the design does not explain.
- The car test passes on the built folder and on the installed files.
- Broad panels show one continuous reflection. A wave is a shape defect. Never hide it with colour or normals.
- Doors, bonnet and boot open on closed, lined spaces, with no daylight and no slits from any angle, including from inside.
- Unreal Development captures cover near and game distance, both sides, everything open, steering at both ends, glass, and at least three contrasting paints. White hides dents and black hides seams.
- Rebuilding any other modelled car still gives byte-identical files. A change to the shared builder that a car does not need must be an option of the new car.
- A new car also passes the tests of [game](references/game.md), and the rows of the older cars are identical.
- The player has seen it in the game. Until then it is installed, not finished.
- The car README records source, hash, licence, parts, triangles, tests and what was not tested.

## Several cars at once

- One session per car up to the finished mesh. Lines, builds and renders do not collide.
- Registration goes one car at a time, in the order of the IDs, because all of them write the same tables. The next session adds only what differs.
- Unreal tests share one queue. A job that asks for two or more places holds back the later ones: send the jobs of one place first.
- A pause agreed with the player, such as "stop at the GLB", goes to every session in the same words.
- One session gathers names, sounds and the commit. Commit each car apart when the player wants to follow them, and before the shared changes pile up.

## Keep the skill current

Every defect a player finds teaches three places, in the same task: the builder or the car's files, the check that should have seen it, and the table in [closing](references/closing.md). Notes and tools in `output/` are local and get lost: what the next car needs comes here before the car is closed. A lesson that lives only in a conversation will be paid for again with the next car.
