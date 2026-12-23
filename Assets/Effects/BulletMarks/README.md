# Bullet marks

The hole a shot leaves in the scenery, with the round of its calibre stuck in it. Requested by the player on 22 December 2026 to replace the two flat clay pads. The player approved the look the same day ("Ficou incrível"). Performance and two-player play were not measured.

| Surface | Break | Round |
|---|---|---|
| Stone, brick, render | Chipped flake, inner crater, dark hole and hairline cracks | Stuck, leaning towards the shooter |
| Metal | Lost paint, bare sheet folded up around the entry | Stuck |
| Wood | Fibres torn along the grain, always upright | Stuck |
| Glass | Hole, crushed ring and cracks | None, it goes through |

The rounds follow the approved [ammunition pictures](../../Equipment/Ammo/Icons2D/HANDOFF.md) and are larger than life so the third-person view reads them. What shows is the base: copper with lead for the pistol, black with a copper centre for the SMG, plain copper for the rifle (the green was removed at the player's request on 23 December 2026), black with a bronze ring for the sniper. The shotgun leaves one hole and one lead ball per pellet.

## Files

- `textures.py` paints the shared 1024 sheet (base colour with cut-out, OpenGL normal, ORM). Own procedural work, no external source.
- `build.py` builds the 12 marks (2 triangles each) and the 5 rounds (84 to 132 triangles), exports `fbx/` and renders a review sheet.
- `import_unreal.py` imports everything into `/Game/Shadyport/Effects/BulletMarks`, one masked material for all.
- The game code is `Source/Shadyport/Gameplay/Equipment/ShadyportBulletMarks.cpp`.

## In the game

Up to 96 marks for 25 seconds, the last half second shrinking. The oldest gives way. Each screen draws its own marks, with no new network traffic. Marks and rounds are drawn in instanced batches without shadows or collision; rounds are not drawn beyond 25 m and holes beyond 60 m. Marks stay on fixed scenery only, as before. Cars keep their own marks (`ShadyportPitting`).

`MarkCount()` in the walkthrough test counts these marks.
