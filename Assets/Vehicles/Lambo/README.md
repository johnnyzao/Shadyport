# Lambo · driving test · Auroch Sturm

The file supplied by the player, "white sports car 3d model.glb", was exported by Tripo. The local original has SHA-256 1DC4D2F74CF81A4B76C5061D81EA1009588A830322B73AFC67A5035D997F9056. The licence for external distribution remains to be confirmed.

Variant 7 uses two seats, 4.70 m of length and the supercar profile. The front wheels steer. Each wheel has its own pivot and its own rubber area. The doors go up when the occupancy changes.

It is a mid-engined car. The luggage is in the nose: the front lid opens with the usual boot command and storage is reached from there. The engine is behind the seats: its cover opens with O next to the tail in local play and during a repair, and smoke comes from there. The game knows it by the negative boot distance in `ShadyportPlayableFleet.cpp`.

## Rebuilding from the root

~~~powershell
python -B Tools/Atelier/CarBody/build.py lambo --install
python -B Tools/Atelier/CarBody/game_car.py lambo --install
blender -b --factory-startup -P Tools/Atelier/CarBody/export.py -- lambo
~~~

The first command takes the measured sheets from `Original.glb`, draws the body from the lines in `Tools/Atelier/CarBody/cars/lambo/`, runs `Tests/lambo_uv.py`, keeps the two undressed FVC files in `Plain/`. The second makes the light game files from them. The rebuild takes cabin and wheels from `Plain/`, never from the game files. The third refreshes `Lambo.blend` and `Lambo.glb`. The game reads only the FVC files. The method is in [shadyport-vehicles](../../../.agents/skills/shadyport-vehicles/SKILL.md).

## Light car, 23 December 2026

The approved shape, with 43 % fewer triangles, its own drawn texture, clear coat, new lamps that switch on, wheels drawn again and three far levels. The method and the lessons are in [the light car](../../../.agents/skills/shadyport-vehicles/references/light.md).

| Level | Triangles |
| --- | ---: |
| LOD0 | 40 776 |
| LOD1 | 27 097 |
| LOD2 | 12 233 |
| LOD3 | 8 606 |

The textures are drawn by `cars/lambo/drawing.py` into `Atlas/` and brought in by `../Surface/atlas_material.py`. The front lamps and the tail are on while somebody drives with the engine running, the brake lamps while slowing or with the handbrake, and the white ones in reverse. They glow and do not light the road. There are no indicators.

Checked without the game: `Tests/car_light.py lambo` (parts, hinges, shape against the full car, lamps on both sides, tyres and budgets in every level), `look_for_holes.py` with the accepted places in `cars/lambo/known_light.txt`, and pictures in Blender. **Not seen in the game**: look of the lacquer and lamps, change of levels, bullet dents and frame time.

## Modelled body, 21 December 2026

The previous body was the scan reduced to 63 400 triangles and then cut on planes. It is replaced by a body modelled from drawn lines, with the scan as a ruler. Cabin, seats, steering wheel and wheels came unchanged from the previous game files.

| | Previous body | Modelled body |
| --- | ---: | ---: |
| LOD0 triangles | 74 641 | 71 043 |
| Loose painted shards | in 6 places | none |
| Painted points without a mirror image | 28.3% | none |
| Paint | fixed white | the player's colour |

`Lambo.py`, `LamboBlend.py`, `LamboReduce.py`, `LamboTopology.py` and `LamboCabin.py` made the previous body and are kept only as a record. The first two stop unless called with `--retired`, because they would overwrite the new one. `LamboLOD0.glb` is still the reference of the tyre check.

## Validation

- `python Tests/lambo_uv.py` checks the UVs of the rims, the solid exterior, the pivots, the tyres, the wheel arches, the continuity of the bonnet, the trims, the spoiler on the engine cover, the side windows, and that luggage and engine are at the right ends. `--fleet FOLDER` tests files not yet installed.
- `python .agents/skills/shadyport-vehicles/scripts/look_for_holes.py lambo` draws the closed car as the game does and lists holes and specks. `--install` refuses the car while one is left.
- `Tests/Lambo.ps1 -Cabin` captures the cabin to check seats, steering wheel, dashboard, console and linings. Use this option separately from `-Panels`.
- `Tests/Lambo.ps1 -Panels` makes a static inspection with doors, bonnet and boot open. Confirm visually that the lining follows each door and that no strips of sheet metal are left in the opening. It does not measure the opening animation.
- `Tests/Lambo.ps1 -Tyres` shows each tyre, with the front wheels turned 32 degrees to each side.
- `Tests/Lambo.ps1 -CloseUp` captures the fit of the bodywork in detail in the TestZone.
- `Tests/Lambo.ps1 -Inspect` captures the front, the side and the rear before and after a dent in the TestZone.
- `Tests/Lambo.ps1` checks the moving parts while driving. To play, use -TestLambo in the local TestZone with administrator or choose Lambo in K at the base.

The places the hole detector may skip are listed with their reasons in `Tools/Atelier/CarBody/cars/lambo/known.txt`: air under the wing and behind the front blades, edges of the plate, and dark steps on dark parts. The engine, the bay linings and the lamps are simplified. The plates and the badge are separate pieces.
