# Herbarium · PortoGaia and Marina

Proof of concept applied to 664 trees in PortoGaia and 986 in Marina. The FBX files are the import sources of the five specimens from the Shadyport Blender study. L1, L2 and L3 correspond to Unreal LODs 0, 1 and 2, with 45 684, 17 844 and 12 276 source triangles. Initial screen size thresholds of 1, 0.32 and 0.105. There is no transition to the 119 924 triangle version.

The variants are Atlantic edge, Avenue, Exposed hillside, Autumn garden and Damp wood. Leaf colour per vertex, bark and leaves with the project's procedural maps in Blender and VibeTextureDesigner 0.1.0. OpenGL normals converted on import. The wind in the web viewer is not part of the materials in the game.

## Use in the Development 5.9 editor

Use the project's test queue with UnrealEditor-Cmd and -ExecutePythonScript, in a separate process per step. The saved maps already have trees. To reimport the meshes, run Tools/import_herbarium.py with -RenderOffscreen. After regenerating the original maps, run Tools/plant_herbarium.py with -NullRHI. Repeat in a new process with -VerifyHerbarium to check the two maps without saving.

The processing matches solid trunks to the crowns by their position in centimetres. The original groups become invisible and keep their collision. Thin posts stay visible. The choice of specimen and orientation uses the city and the position. There are five decorative HISM groups per map. The validation requires the positions and the variants to match. Rendering speed in dense areas has not been measured yet.
