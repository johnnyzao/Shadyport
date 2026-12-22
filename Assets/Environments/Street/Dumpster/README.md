# Dumpster

Approved by the player on 22 December 2026, from `final/concept.png`. W × D × H 180 × 105 × 135 cm, pivot on the floor, front −X in Blender and +X in Unreal. Exported, imported in Unreal on 22 December 2026, not checked in the game yet.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Triangles near / mid / far |
|---|---|
| `SM_Dumpster` | 496 / 224 / 140 |
| `SM_Dumpster_Body` | 410 / 172 / 96 |
| `SM_Dumpster_Lid` | 96 / 62 / 54 |

Sheet `T_StreetFurniture`, 1024, borrowed from [StreetLamp](../StreetLamp/final/). Used by the [TestZone town](../../../../Docs/TestZone.md). Until the import the game shows blocks of the same size.

From `final/`: `blender -b --factory-startup --python-exit-code 1 -P build.py`, then `export_prop.py` of the [decoration skill](../../../../.agents/skills/shadyport-decor/references/game.md). Differences from the image in [CONTROL.md](final/CONTROL.md).
