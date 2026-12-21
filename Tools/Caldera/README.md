# Shadyport · Caldera

To test the integration with characters in Shadyport, open [Shadyport - Caldeira na Baia](../../Docs/Organization.md#atalhos-técnicos). Consult the [Dock 09 controls](../../Docs/OpenBay.md#caldeira). The instructions below concern the original room.

Isolated playable study for Unreal Engine 5.9 on Windows. The folder Tools/Caldera is a review project inside the Shadyport root. It uses the empty map /Engine/Maps/Entry and builds the wharf, the lighting, the marker and the camera in Bench.cpp. It does not require a copy of the Bay. The study does not change the Shadyport package, the match inventory, the network or the scoring rules.

## Open

1. Extract the whole kit, keeping Tools and Assets side by side. You need Unreal 5.9, Visual Studio 2022 with the C++ game tools and the Windows SDK.
2. In PowerShell, in the folder Tools/Caldera, run `./Caldera.ps1 Compilar`. If the installation is not registered, add `-EngineRoot 'E:/EpicGames/UE_5.9'` with your Unreal folder. The same parameter works in the other commands.
3. Run `./Caldera.ps1 Jogar`. To edit the materials and inspect the meshes, open Caldera.uproject after compiling. The room appears in game mode.
4. From 1 to 7 you select Mist, Tremor, Glare, Pitch, Beacon, Kelp or Echo. Each choice repeats the throw. R restarts, Space pauses, M turns the sound off or on, Esc closes the room. In Mist, T opens a cut and H causes an explosion. If the cloud has already dispersed, the trial restores the cloud. The gallery video lets you select the same three situations in captures with fixed timing.

## Reproduce the capture

The kit includes the ready UE resources in Content/Caldera. You only need to import if you change the originals. From Tools/Caldera, with Python 3 and `python -m pip install numpy scipy Pillow imageio-ffmpeg`:

- The seven FBX and GLB pairs and the palette are in Assets/Grenades/Caldera/Models. To regenerate the meshes in Shadyport, use the [Blender Lab MCP](../../Docs/Organization.md#blender-mcp) with the code of `modelos.py`.
- `python sounds.py` synthesises the original audio again, without external samples, in mono PCM at 44.1 kHz.
- `./Caldera.ps1 Importar` imports FBX and WAV, assigns matte materials and builds the volumetric material from tide.hlsl. The colours come from the palette, without external textures. Close the Caldera instance before importing or compiling again.
- `./Caldera.ps1 Teste` goes through the keys in the rendered room. To repeat the renders and the review mix, use `./Caldera.ps1 Captar -Destino 'output/caldeira-captura-01'`. Choose a new subfolder per run in the Shadyport root. The capture contains 48 angles, profile and top per piece and nine clips of 6 s at 24 fps. The gallery audio uses the same WAV files synchronised with the instants of the simulation. The native sound is played by Unreal.
- The scale in the inspection is normalised per piece. On the wharf the pieces appear enlarged so they can be told apart in the isometric framing. The importable files keep the source proportions.

## Proposed trial

The idea of the cut and recomposition comes from the reference to CS2 described by the player. The code, the art and the audio are original. The goal is to be able to tell a narrow cut from a wide opening and see the cloud return before the final dissipation. Compare the target in the same framing in Fumo, + Tiro and + HE. If the openings look the same or erase the cloud permanently, the test failed.

The shader integrates volumetric density along the fixed isometric direction. It uses three-dimensional noise, drift, a floor limit and two zones of lower density that shrink over time. The field is calibrated for this wharf and this camera. The trajectory and the bounces of the room are animated for comparison. The concept was approved by the player. Collisions, interaction with characters and replication are tested in the main project, in the Bay and in Dock 09.

