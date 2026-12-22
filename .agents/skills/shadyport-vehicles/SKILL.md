---
name: shadyport-vehicles
description: Build, rebuild or repair Shadyport cars and other bodied vehicles with clean panels, paint and seams. Use when a car in the game has defects (paint split across parts, colours bleeding between materials, torn panels, jagged seams, loose triangles, holes when something opens), when a 3D car arrives as a file, from Tripo or elsewhere, and has to become a game car, or when creating a new car. Excludes paint jobs on approved bodies (shadyport-skins), driving physics and audio.
---

# Shadyport Vehicles

Apply the [root rules](../../../AGENTS.md), [shadyport-graphics](../shadyport-graphics/SKILL.md), [Assets](../../../Docs/Rules/Assets.md) and [Tripo polish](../../../Docs/Tripo-Polish.md). For a new or redesigned car also follow the concept image and authorisations of [nano-banana-blender-pbr](../nano-banana-blender-pbr/SKILL.md). A delivered file or an already approved car needs no new concept.

## The rule

**The source mesh is a ruler, never the game mesh.** Material borders and panel gaps are drawn as lines first and become edges of a new mesh. Do not decimate the source and cut it afterwards: decimation moves the edges away from the real borders, and every cut then leaves slivers, teeth and paint on the wrong side. That is what broke the first Urus and Lambo.

The shared builder is `Tools/Atelier/CarBody/`. The Urus and the Lambo were made with it, were accepted by the player in the game, and are the two worked examples, in `cars/auroch/` and `cars/lambo/`. Start a new car from the Lambo: it uses every option learned since the Urus.

## Choose the path

| Situation | Path |
| --- | --- |
| The car is in the game and looks wrong | [Repair](references/repair.md): find the defects, name their cause, then rebuild only what the cause demands |
| A GLB arrives, from Tripo or elsewhere | [Intake](references/intake.md): measure it, split it into solids and skin, then build |
| There is only an idea or a picture | Concept and authorisation first, then the intake path |

Both paths meet in [Drawing the body](references/drawing.md), which holds the lines, the regions and the lessons behind each rule. Read it before writing or changing a `car.py`. Then both go through the five gates of [Closing the body](references/closing.md), which also lists every defect seen so far with its cause and fix. Read it before adding a solid, when the player circles a hole, shard or line, and before installing. Budgets and measurements are in [measurements](references/measurements.md).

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

`--measure` makes new sheets, `--lod 0` builds one level, `--install` copies to `Content/Shadyport/Fleet`. It works in `output/<car>-body`, runs `Tests/<car>_uv.py`, and before installing runs `look_for_holes.py`. Lower levels are installed only for cars whose loader reads them.

```powershell
blender -b --factory-startup -P Tools/Atelier/CarBody/view.py -- output/<car>-body/carfleet <car> output/<car>-body/r 0
```

The last number is the set of views: 0 three quarters and side, 1 front, rear and above, 2 everything open, 3 doors and glass.

After installing, `export.py` refreshes the editable `.blend` and `.glb` of the car. The game reads only the FVC files.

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
- The player has seen it in the game. Until then it is installed, not finished.
- The car README records source, hash, licence, parts, triangles, tests and what was not tested.

## Keep the skill current

Every defect a player finds teaches three places, in the same task: the builder or the car's files, the check that should have seen it, and the table in [closing](references/closing.md). A lesson that lives only in a conversation will be paid for again with the next car.
