# Unreal

```powershell
powershell -NoProfile -File .agents/skills/shadyport-character/scripts/import_body.ps1 -Name SK_Model_M -Fbx output/<work>/game/<Name>.fbx
powershell -NoProfile -File .agents/skills/shadyport-character/scripts/import_body.ps1 -Name SK_Model_M -Levels
powershell -NoProfile -File .agents/skills/shadyport-character/scripts/import_body.ps1 -Name SK_Model_M -Levels -Write
```

The first line brings the mesh in and saves only if materials, skeleton, physics body, shapes and levels stayed the same. It keeps a copy of the previous asset in `output/character`. For a new character add `-Like SK_Model_M`, the asset that lends its materials and skeleton. The second line tries the far levels on a copy, the third writes them.

**Never run yet.** These three were assembled from the tools that installed Raven and Hush and only their syntax was checked. On first use try a new `-Name` with `-Like`, look at the asset, and correct the scripts.

- Shapes made by `faces.py` are called `Face01`, `Face02`. Hush in the game still has `HushFace01` and on. Rename them in the file before replacing him, or the import refuses and the saved faces stop working.
- **Run `-Levels` after every import**, for either character. Importing drops the face shapes of the far levels, and the character changes face a few metres away. The test `Shadyport.HushLook` catches it.
- Import while the game and all builds are closed. The script waits for them and closes neither.

## The shared skeleton

`SK_Model_F` is the skeleton of every player, including Hush. Its joints and axes never change. A new export of Raven must pass through `Tools/Street/fit_model_f.py`, with `SHADYPORT_MODEL_F_SOURCE` pointing at the FBX, which lays her mesh on those joints. Import the result, not the raw FBX.

## Why it looks different there

| In the game | Cause |
| --- | --- |
| Dents lit from the wrong side | Green of the normal map not turned over: Blender bakes OpenGL, Unreal reads DirectX |
| Skin pale or grey | A colour sheet imported as data, or a mask imported as colour |
| Arms stand open, shoulders jump when a weapon is drawn | The game keeps arms clear of the body by measuring it, and loose clothes make it look wider. A new body must use the shared measures, `SharedBands` in `ShadyportSkinClearance.cpp` |
| Different poses from Raven | Another skeleton or another clearance. Every body uses hers |
| Triangles in the texture at a distance | Small islands in the layout |
| Shiny plastic skin | Roughness missing from the corner colour |

Compare the same pose, light and lens in Blender and Unreal before changing the mesh: most differences were materials.
