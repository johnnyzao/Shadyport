# Filling the world without weight · 22 December 2026

Budgets and order for the [42 interior pieces](../Bay-Interiors-Inventory.md). The budgets below are proposals until the player confirms them.

## What gives acceptable graphics at low cost

Few triangles, small textures, shared materials and early LODs. The look comes from correct proportions, bevelled edges that catch light, clean materials with distinct roughness, and many different small objects. Detail goes to the outline and to what the player opens. Screws, grain and wear stay in the texture.

## Where Shadyport stands

- The inventory allows 5 000 triangles and 2K textures per piece, far more than a small prop needs.
- A set of three 2K maps takes about 16 MB. For 42 pieces, about 670 MB. Six shared 1K sets take about 24 MB.
- The Herbarium trees have 45 684 triangles at the first level. Fixing them probably buys more than any furniture saving, but the [city study](City-Performance.md) has not yet proven their cost in milliseconds.

## Proposed budget

| Class | Examples | LOD0 triangles |
|---|---|---:|
| Small | sensor, camera, siren, alarm panel | 100 to 400 |
| Plain furniture | table, bed, counter, bookcase | 150 to 600 |
| Opens | chest of drawers, wardrobe, small safe, fridge | 400 to 1 200 |
| Detailed | ATM, jewelry counter, server, gold cart | 1 000 to 2 500 |
| Large | vault door, deposit boxes, container | 1 500 to 4 000 |

- **Textures.** One 1K set (colour, DirectX normal, ORM) per material family, shared by every piece in it: wood, painted metal, bare metal, fabric, plastic, details. Unique marks go in a 256 or 512 map. Start from the [shared materials](../../Assets/Shared/Materials/README.md).
- **Materials.** One per piece, two at most, plus glass. Colour variants are instances.
- **Levels.** LOD1 near 50%, LOD2 near 20%, then cull. Tune the distances in Unreal.
- **Repeats** as ISM/HISM. Moving parts stay separate. Simple box collision. Shadows off on small props.
- **Gate.** Measure both cities before and after each batch.

## Order

1. **House H1**, the first robbery: chest of drawers, wardrobe, small safe. Sets the wood and painted metal families.
2. **Rest of the house**: bedside table, kitchen cabinet, fridge, bookcase, bed, sofa, table, doors and window.
3. **Shops and ATM**: cash register, shelf, counter, display case, ATM.
4. **Hospital, police station, bank, warehouse.**

Only start a batch after the previous one is approved in the game. The first piece is the pilot for the method and the budget.

The chest of drawers is done. Every next piece follows the skill [shadyport-decor](../../.agents/skills/shadyport-decor/SKILL.md).
