# TestZone town

The TestZone is a small town in the space it always had. Everything that can be tried in the cities can be tried here, and its furniture and street pieces are made to be reused there.

## What is where

Coordinates are centimetres from `FShadyportBlock::Origin`; +X points at the targets.

| Area | Contents |
|---|---|
| Centre | City blocks around the village crossroads and the middle street: four houses, a flat with a roof terrace and outside stairs, the market, a drive-in warehouse and closed city buildings between them |
| Shops | GUN SHOP, with the nine weapons and ammunition on a table and the same models on three wall boards, and CAR DEALER, with a car on a turntable |
| Warehouse | Drive-in lane and, at the back wall facing the entrance, the loot test corner: the cash table and the chest of drawers |
| Yard | Containers and crates behind the middle street, for close fights |
| North avenue, west block | Closed buildings of both cities along a street with cover, behind the south ramps, with the tower near the village |
| South row | Second street of closed buildings, from the west corner to the link road |
| East quarter | PHARMACY and JEWELRY (both open, with loot), a row of buildings and the long east street behind the targets |
| North-east street | Three buildings beside the impact walls and one at the corner |
| Range | Firing line with benches and ground lines at 25 m and 50 m, facing the existing targets |

The shops exist only in the TestZone. The streets make one circuit around the test areas, and the ramps, run-over lanes, slalom and impact walls keep their open ground, landing included.

The rooms that open wear the upper floors, roof and windows of a city house (`OVER` in the tool). The closed buildings are the real ones of Porto/Gaia and Marina: 16 types, with the same blocks, colours, facade modules and viewing distances. Nobody enters them.

Each type also has a [model with real depth](../Assets/Environments/TownBuildings/README.md): recessed windows, stone, balconies, tiled roofs. It replaces the blocks of its type, collision included, once `Tools/import_town_buildings.py` has made it in Unreal. Until then the blocks stand in, and the relief of the flat with the terrace is absent.

The rooms that open are [dressed](../Assets/Environments/TownInteriors/README.md): wall finishes, floors, kitchens, rugs, stock and warm lamps without shadows, one mesh per room. `Tools/import_town_interiors.py` makes them in Unreal. Streets only have benches, litter bins, dumpsters and lamps. Barriers stay in the yard and at the range, as cover.

At the kiosk of the car dealer the use key looks at the turntable: the pointer turns the car, the arrows and the bar change car and colour, and the delivered car comes in that colour. The shortcut of the car catalogue still works from anywhere. `AShadyportTurntable` is local to each machine, so two players can look at different cars.

Walls, roofs, roads and pavements use the shared surfaces of [Town](../Assets/Environments/Shared/Town/README.md) once `Tools/import_town_surfaces.py` has brought them into Unreal, and the plain city colours until then.

## Where it lives

- [ShadyportTestTownPlan.inl](../Source/Shadyport/Visuals/ShadyportTestTownPlan.inl) is the whole layout: ground, rooms, solids, furniture and props, one per line.
- [ShadyportTestTownBuildings.inl](../Source/Shadyport/Visuals/ShadyportTestTownBuildings.inl) holds the building types. `python Tools/build_testzone_buildings.py` takes them out of the city plans. To add one, name it in `TYPES`, run the tool and place it with `TOWN_BUILDING`.
- [ShadyportTestTown.cpp](../Source/Shadyport/Visuals/ShadyportTestTown.cpp) builds it, on the server and on every client.
- `FShadyportBlock::TendTown` spawns the furniture, one piece per frame. Pieces that open ask for the key held down, without tools ([times](Heists.md#opening-times)). An opened piece closes and refills when the player is more than 6 m away, and all of them hold loot, the fridge included. Shelves show five or ten small things, taken all at once ([rules](Heists.md#shelves)). Alpha-Tester rooms get the buildings without this furniture.
- `TOWN_CASH` places the cash table, which `AShadyportPlayerController::CashTick` builds for an administrator playing alone. One press of **E**, standing still, takes everything within reach that fits in the backpack. While the player can take money, the furniture beside it shows no caption, because the key belongs to the table.

`TOWN_PROP` uses `/Game/Shadyport/Environments/Interiors/SM_<Asset>` when it has been imported and a plain block of the same size until then, so a finished prop appears without a code change. `TOWN_PIECE` draws a model of the furniture block kit; its final meshes take over once imported, through `ShadyportFurnitureMeshes.h`. The seven targets at the end of the range do the same with `SM_RangeTarget`.

To bring in the final look, run `Tools/import_town_surfaces.py` then `Tools/import_town_buildings.py` and `Tools/import_town_interiors.py`, each in a separate editor with `-ExecutePythonScript`. All were run on 2026-12-22; run them again after changing a surface, `houses.py` or `rooms.py`. The town has not been seen in the game with them yet.

## After changing the plan

```
python Tests/testzone_town.py
python Tests/furniture_meshes.py
python Tests/languages.py
```

The first checks that nothing overlaps or blocks a door, a street, a desk or a spawn point, with the blocks, the models and the dressing of the rooms. `--draw plan.png` also draws the floor plan. The second checks that every sign has Portuguese.
