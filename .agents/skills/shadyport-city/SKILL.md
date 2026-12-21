---
name: shadyport-city
description: Use in Shadyport to locate urban resources, plan or build modular streets, facades, interiors and blocks, or test modules in the base plantation. Excludes the plantation economy, the HUD and the interface map.
---

# Modular construction of Shadyport

Read [AGENTS.md](../../../AGENTS.md), the applicable rules, the [index](../../../RESOURCE_INDEX.md) and, when present, the local skill `shadyport-graphics`. Use the Basement of the private base as the trial reference. For interior and exterior finishes apply the [Basement method](../../../Docs/Rules/Assets.md#método-da-cave) in the requested area. An investigation does not authorise production, import, preview, art direction or spending.

## Static search and trial

1. Identify the object, viewing distance, quantity, dimensions, moving parts and playable function. Search by function and internal name in the root, for example `rg --files Assets Content | rg -i "prateleira|SM_Shelf|ShopShelf"`. Cross-check with `rg -n "ShelfPlus|ShopShelf" Source Docs`. Also check names composed at run time.
2. Run `python .agents/skills/shadyport-city/scripts/cave.py` to cross-check the catalogue with GLB, FBX and local packages and identify the phases of the pots in Refresh. A failure calls for inspecting the path or a format change. Do not run import_farm.py to repair the inventory.
3. Compare the candidates by function. For example, the Basement shelf goes from 140 to 220 cm. Confirm the space for the wide variant, the bag points and the access to the locker before proposing ShopShelf. Distinguish original, package, reference in the code, validation at run time and artistic approval.
4. Present the simplest option that meets the requirements, what is missing and the test that will decide. Prioritise local reuse, then adaptations, materials, modules and licensed libraries. Keep decisions in the family README and the shortcuts in the index when there is something new.

When creating, redesigning or finishing ordinary scenery follow [Blender + VTD](../blender-vtd-pbr/SKILL.md), without Nano Banana by default. Confirm the exceptions in AGENTS.md by the function of the piece.

## When there is a request for implementation

- Measure in cm from the existing fittings. Record width, depth, height, pivot, front, position of the connections and free volume. Test two adjoining pieces and a corner to detect gaps, overlap, discontinuous UVs or duplicate collision. Separate instanceable decoration from doors, obstacles and objects with state.
- Start in the Basement. In Unreal Development, compare before and after with the same isolated profile, camera and resolution, keeping the light fixed when only the materials change. Walk through trapdoor, stairs, tables, benches, shelf, locker and back. Confirm interaction and camera on both shoulders, initial table and full expansion, irrigation, rotor and large shelf. Record obstructions, CPU/GPU times, draw calls and memory in output/ per run. Follow the queue, Bulk and test rules of the root.
- Only move on to Porto/Gaia or Marina when there is a request to work on the map. Repeat the measurements outdoors, on foot and by car, near and far, with two clients in different areas. Both maps load whole, without a streaming grid. The Basement does not validate traffic, map loading or replication.
