Provisional, with no original available. Pot Ø32 cm, height 24 cm, soil at 21 cm. Pivot at the centre of the base. Ready plant ~90 cm.

## State of delivery F7
19/12/2026. No GLB with coca or plant turned up in Downloads. Simple original test model generated in Blender 4.5.15. No Tripo or credits. There is no original to archive, compare or polish. Repeat the search at each integration and preserve the received GLB and its SHA-256 before replacing the provisional one.

| Part | Attachment, pivot and contact | Material and state |
|---|---|---|
| Pot | Fixed root, bottom centre Z0, rim Z24 | M_Pot, all except Wild |
| Soil | Fixed in the pot, surface Z21 | M_Soil, exposed in Empty |
| Stem and branches | Fixed to the root, rest on the soil or on Z0 in Wild | M_Stem, exposed in Harvested |
| Leaves | Attached to the branches, UV V zero at the contact | M_Leaf with T_CocaLeaf and M_Dry on the dry one, absent after harvest |
| Fruit | Fixed to the branches | M_Fruit only in Ready and Wild |

## Reproduction
In this folder run in order, with Blender 4.5 and Python with Pillow.

    blender -b --factory-startup --python-exit-code 1 -P build.py
    blender -b --factory-startup --python-exit-code 1 -P verify.py
    python views.py

The .blend lays out the collections side by side in metres. The individual GLB and FBX files have their local origin at the support point. manifest.json holds materials and counts. checks.txt records the 14 reimports. verify.py also generates a temporary faces.json for views.py. views.png shows six-sided geometric projections by section colour, in the order of the manifest, without lighting or engine simulation. The first check detected the height of the soil instead of the rim in the Empty manifest. Fixed. I reduced the reach of the branches for the 60 cm spacing. Checked: height, support, lower radius at 28.66 cm, materials, UVs of the green leaves, triangles, open perimeters of the leaves and closure of the solids at generation. Maximum 2772 triangles.

## Import into Unreal 5.9

The test import was done with UnrealEditor-Cmd.exe, -ExecutePythonScript, -NullRHI and an isolated content folder in the F7 import project. To repeat it, copy this folder to F7/Assets/Environments/Farm/Coca and use F7/Content with no link to the game content. The import converts metres to centimetres with convert_scene_unit. The -run=pythonscript option does not load the StaticMeshEditorSubsystem in time.

The seven meshes, the height and support limits of the manifest, four LODs with strict reduction and box collision all passed. The ready plant has 2772, 1801, 1108 and 610 triangles. The leaf material is two-sided and has the Ventilation parameter. Compiling the materials requires rendering. Lighting, readability at 5 m, movement and performance in the game remain to be checked. This model is still provisional.
