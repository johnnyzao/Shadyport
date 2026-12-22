# Chest of drawers

Final model approved by the player on 22 December 2026, from their Nano Banana concept (`final/concept.png`). Modelled in Blender 4.5.15 without Tripo credits. W × D × H 80 × 48 × 90 cm, pivot on the floor, front −X in Blender and +X in Unreal.

| Mesh in `/Game/Shadyport/Environments/Interiors` | Use | Triangles near / mid / far |
|---|---|---|
| `SM_DrawerChest` | Closed, one component, hidden trays removed | 386 / 142 / 90 |
| `SM_DrawerChest_Body` | Open, shell | 92 / 40 / 36 |
| `SM_DrawerChest_Drawers` | Open, the three drawers together, slides 32.64 cm. Used until the separate ones are imported | 426 / 162 / 84 |
| `SM_DrawerChest_Drawer0` to `2` | One drawer each, from the bottom. Exported, imported in Unreal on 22 December 2026, not checked in the game yet | 142 / 54 / 28 each |

One material, `M_HouseFurniture`, with a 1024 sheet meant to be shared by the other wooden pieces of the house. One collision box per mesh. No Nanite.

## Reproduce
From `final/`: `python textures.py`, then `blender -b --factory-startup --python-exit-code 1 -P build.py`, `python check.py`, `blender -b DrawerChest.blend --python-exit-code 1 -P export_unreal.py`. Import with `import_unreal.py` through `Tools/RunTest.py`, it ends with `DRAWER_CHEST_IMPORT PASS`. The source normal is OpenGL and the importer inverts green once. Details and imperfection map in [CONTROL.md](final/CONTROL.md).

## In the game
`AShadyportFieldCache` uses it for model 0 of the block kit: the houses and the administrator pieces. One press opens the window and the drawers open [one at a time, from the bottom up](../../../../Docs/Heists.md#how-loot-appears). Each leaves quickly and eases out in 0.8 s, with the [approved slide](../../../Shared/Audio/Furniture/README.md). Until `SM_DrawerChest_Drawer0` to `2` are imported, the three move out together in three steps. The piece in the TestZone and those of menu K open the same way. If the meshes are missing the blocks come back. Tests: `Tests/drawer_chest.py` in house H1, `Tests/testzone_furniture.py` in the TestZone and `Tests/furniture_photo.py 0` outdoors.

Known: in the shade and inside the houses the wood turns almost black, because the only light there is blue. In the sun it has the approved brown. The material is right, the houses have no light of their own. Not measured yet: frame cost, packaged build, second player.

## Technical block (replaced)

Measurements W × D × H in cm · 80 × 48 × 90. Origin centred on the floor, front −X in Blender and +X in Unreal. Neutral materials.

Blender 4.5.15 LTS · GLB reimported, 20 boxes, 240 triangles, maximum error 0.000003 cm. SHA-256 34dcb52e57c0e90e4b794239ad6b4d709f4375a63827bfbaf6e061f98180dcad.

Each box is also a proposed collision volume. Movements in boxes.json, in the UE reference frame. In-game tests, opening clearances, dynamic collisions and readability at a distance pending.

|Box|Group|Material|
|---|---|---|
|Side_00|fixed|body|
|Side_01|fixed|body|
|Back_02|fixed|dark|
|Deck_03|fixed|body|
|Deck_04|fixed|body|
|Front_05|drawer0|face|
|Pull_06|drawer0|trim|
|Tray_07|drawer0|dark|
|Rail_08|drawer0|body|
|Rail_09|drawer0|body|
|Front_10|drawer1|face|
|Pull_11|drawer1|trim|
|Tray_12|drawer1|dark|
|Rail_13|drawer1|body|
|Rail_14|drawer1|body|
|Front_15|drawer2|face|
|Pull_16|drawer2|trim|
|Tray_17|drawer2|dark|
|Rail_18|drawer2|body|
|Rail_19|drawer2|body|
