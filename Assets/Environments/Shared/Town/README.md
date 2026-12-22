# Town surfaces

Six shared tiling surfaces for the houses and streets of the TestZone town, reusable in the cities. Made by code, with no paid or downloaded source.

| Surface | Real size | Colour |
|---|---|---|
| Plaster | 3 m | Neutral, takes the house colour |
| RoofTile | 2 m, slope runs down +V | Neutral, takes the roof colour |
| Brick | 2 m | Neutral, takes the wall colour |
| Concrete | 3 m | Neutral, takes the slab colour |
| Asphalt | 4 m | Its own |
| Paving | 2 m | Its own |

Each has BaseColor (sRGB), Normal (DirectX, so the green channel is not flipped on import) and ORM (linear), 1024 x 1024.

- `make_textures.py` rebuilds the maps in under a minute, `verify.py` checks seams, sizes and averages, `sheet.py` draws a sheet to look at.
- `Tools/import_town_surfaces.py` brings them into `/Game/Shadyport/Art/Town` with one material and one instance per use and colour. Run on 2026-12-22; the look in the game and its cost are not validated.
- Known limits: asphalt patches repeat every 4 m and dark bricks every 2 m on long bare stretches.
