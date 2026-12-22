# Range target

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 60 × 50 × 180 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported, imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_RangeTarget` | 248 / 100 / 86 |

Sheet `T_YardProps`, 1024, borrowed from [YardProps](../../Shared/YardProps/). Used by the [TestZone town](../../../../Docs/TestZone.md). Until the import the game shows blocks of the same size.

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).
