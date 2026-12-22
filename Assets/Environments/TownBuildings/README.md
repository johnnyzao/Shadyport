# Town buildings

27 building models of the TestZone town, made by code from our own measures and shapes. No downloaded or paid source.

| Group | Models |
|---|---|
| Porto/Gaia houses | HouseSlim, HouseNarrow, HouseDeep |
| Villas | HouseLow, HouseWide |
| City blocks | BlockSlim, BlockWide, BlockLow, BlockCorner |
| Houses over a street | Passage, PassageLow |
| Others | Tower, Workshop, Restaurant, Jeweller, Police |
| Upper floors and relief of the rooms that open | OverHouseA to OverHouseD, OverMarket, OverPharmacy, OverJewelry, OverGuns, OverCars, OverWarehouse, OverTerrace |

- `houses.py` is the source: `python houses.py` lists sizes, triangles and collision boxes, and `python houses.py out.json` also writes the meshes for a web preview.
- `Tools/import_town_buildings.py` makes `/Game/Shadyport/Art/Town/SM_Town_<name>` from it, after `Tools/import_town_surfaces.py`.
- Imported on 2026-12-22: 27 meshes with three levels each, materials, collision and shader compilation checked. The look and the cost in the game are not validated.

## What gives a building depth

Textures alone leave a block. Every building here has windows set 20 to 25 cm into the wall with stone surround and sill, volumes that step in and out, lines that throw shadow (plinth, belts, cornice), a real roof with eaves or a parapet, and small life: pipes, chimneys, air conditioning, awnings, antennas. Detail goes to the front; the sides stay simple.

## Weight

Three levels of detail, 900 to 11 500 triangles up close. The whole town adds up to about 341 000 triangles with every building at full detail and 67 000 at the lightest. Painted parts, iron and glass share one material, so a building has about five.

## Collision

Boxes only: bodies, stepped roofs, porch posts, the restaurant terrace and the columns of the public buildings. Sills, awnings, balconies and the relief of the rooms have none. The plan check covers these boxes, requires a visible wall behind each one a player can touch, and keeps fronts clear of lamps, benches and the road.
