---
name: shadyport-decor
description: Take a decoration piece for the Shadyport world from an idea to a finished, light object in the game, the way the chest of drawers was made. Covers furniture, shop, bank, hospital and street props, fixed or opening, with a Nano Banana image, Blender PBR, shared textures, three levels of detail, opening movement, sound and TestZone. Use whenever a decoration, piece of furniture or world-filling prop is to be created, replaced or put in the game. Excludes vehicles, weapons, clothing, collectable items, building modules and paving.
---

# Shadyport decoration

Approved model for the method: the [chest of drawers](../../../Assets/Environments/Interiors/DrawerChest/README.md), with its [control sheet](../../../Assets/Environments/Interiors/DrawerChest/final/CONTROL.md) and `final/build.py`. Open them before starting. Every new piece should sit beside it and look like the same game.

Apply the [root rules](../../../AGENTS.md). Read [nano-banana-blender-pbr](../nano-banana-blender-pbr/SKILL.md) for the image, the imperfection map and the visual control, [shadyport-sound](../shadyport-sound/SKILL.md) for any sound and [Development](../../../Docs/Rules/Development.md) before touching the game. This page gives the order, the limits and what the chest of drawers taught.

## The rules

- **One piece at a time.** Finish it in the game before starting another, unless the player asks for several.
- **The player opens each gate.** Approval of a list, an image or a budget does not approve the model, and approval of the model does not approve the sound. Do not ask again for what is already approved.
- **Light first.** Detail goes to the outline and to what the player opens. Screws, grain and wear stay in the texture. Budgets and order are in the [light world study](../../../Docs/Studies/World-Filling.md).
- **Share the sheet.** Look for a material family that already covers the piece before painting a new one. `HouseFurniture` has slatted and plain wood, plywood, blackened steel, runner and dark interior. `SteelProps` has painted steel in nine colours, brushed steel, brass, two woods and velvet.
- **Nothing foreign.** Do not name, link or copy another game in files, commits or messages, and never bring its assets in.

## The path

| Step | What is done | Gate |
|---|---|---|
| 1. Choose | Find the piece in the [inventory](../../../Docs/Bay-Interiors-Inventory.md), its folder and `boxes.json`. If it is not there, propose size, use and movement, and add it once accepted | Player confirms the piece |
| 2. Image | Grey reference, closed and open, with a prompt ready to paste | Player sends the PNG |
| 3. Model | Blender piece, sheet, three levels, checks and captures in `output/<piece>/` | None, correct it alone |
| 4. Show | Viewer beside the image: open, turn, mesh, without PBR, levels | Player approves the model |
| 5. Game | Sources archived, import, placement, movement and one in the TestZone | None |
| 6. Sound | Only if it opens or moves: five clean proposals in sync with the movement | Player chooses one |
| 7. Close | Sheet, inventory, tests, honest list of what was not tested | Player asks for the commit |

Steps 2 to 4 are in [Making the piece](references/make.md). Steps 5 to 7 are in [Putting it in the game](references/game.md). Read each one when you reach it.

If the player sends an image of a piece that is already on the list, start at step 3. If the model is already approved, start at step 5. Something that never opens skips the movement and the sound.

## Budget

| Class | Examples | Triangles up close |
|---|---|---:|
| Small | sensor, camera, siren, lamp | 100 to 400 |
| Plain | table, bed, counter, bookcase, bench | 150 to 600 |
| Opens | drawers, wardrobe, small safe, fridge | 400 to 1 200 |
| Detailed | ATM, jewelry counter, server | 1 000 to 2 500 |
| Large | vault door, container | 1 500 to 4 000 |

The chest of drawers has 386 closed and 518 open. These limits are proposals: say so if the player asks, and treat them as a ceiling and not a target. One material, one shared 1024 sheet, LOD1 near 40% and LOD2 near 20 to 25%, box collision, no Nanite.

## Tools

In [scripts](scripts/), all driven by one `prop.json` per piece. The [example](assets/prop.json) is the chest of drawers.

| Script | Does |
|---|---|
| `reference_sheet.py` | Grey pictures from `boxes.json`, closed and open, to attach to the prompt |
| `prop_kit.py` | Bevelled boxes, UVs on the sheet, three levels, GLB and `.blend`. Imported by the `build.py` of the piece |
| `check_prop.py` | Size, floor, budget, flicker, normals, and each moving part followed along its travel |
| `render_prop.py` | Captures from fixed views, with PBR, without it, or under low side light |
| `export_prop.py` | Closed mesh, body and moving parts as FBX, three levels each |
| `import_prop.py` | Textures, material, meshes, levels and collision in Unreal |
| [viewer.html](assets/viewer.html) | The page the player approves on |

The kit rebuilt the approved chest of drawers identically on 22 December 2026, and a trial cupboard with a hinged door on a borrowed sheet passed the checks. `import_prop.py` generalises the importer that brought the chest in. It imported 24 pieces on 22 December 2026, every one with PASS; their look in the game is not checked.

## Finished means

- The three levels pass `check_prop.py` and the piece was seen enlarged beside the image, closed, open, from behind and at game distance.
- It stands in its place and in the TestZone, and it opens with E in both if it opens.
- The sheet of the piece, the inventory row and the tests are updated.
- What was not tested is written down: sound heard in the game, second player, frame cost, packaged build.
