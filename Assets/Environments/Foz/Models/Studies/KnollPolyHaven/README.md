# Wharf bollard · Blender + Poly Haven trial

Study of 13 December 2026. It tests the path between Blender, Poly Haven and Unreal with a small part of the wharf. **It does not go into the match.** Compare with the C2 · Matte clay guide and get the player's approval before spreading it.

| Blender (Cycles) | Unreal 5.9 |
| --- | --- |
| ![Blender](comparison_blender.png) | ![Unreal](comparison_unreal.png) |

On the left is the Poly Haven PBR finish, on the right the matte clay with `M_Clay`. Paint `#1E2B3C` on the iron and `#A8BDD0` on the concrete.

## Files

- `Knoll_PolyHaven.blend`: editable scene with the two variants, light and camera.
- `SM_Knoll_PolyHaven.fbx/.glb` and `SM_Knoll_ClayMatte.fbx/.glb`: base of 80 × 80 × 16 cm and bollard of 47 × 57.5 cm. The UVs are cylindrical on the bollard.
- `Textures/`: 1K maps converted to JPG (diffuse, OpenGL normal and ARM) and the HDRI `small_harbour_morning_1k.hdr`.
- In Unreal everything is in `/Game/Shadyport/Environments/Studies/KnollPolyHaven`: meshes, materials, textures and the capture level `L_Cabeco_Captura`.

## Repeat

1. Blender 5.2.5, the same as the MCP one:
   `blender -b --factory-startup -P Tools/Blender/knoll_polyhaven.py -- <Texturas> <esta pasta>`
2. Unreal 5.9, as a commandlet. It does not touch the open windows. Set `FUGA_CABECO_CAPTURE` to a PNG and run:
   `UnrealEditor-Cmd.exe Shadyport.uproject -run=pythonscript -script=Tools/import_knoll_polyhaven.py -AllowCommandletRendering -unattended -nosplash -nop4 -NoSound -NoLiveCoding`

## Migration notes

- Export the FBX with `apply_scale_options="FBX_SCALE_NONE"`: Blender metres reach Unreal as centimetres. With `FBX_SCALE_UNITS` the part arrived 100 times smaller.
- The Poly Haven normals are OpenGL. In Unreal, `flip_green_channel` converts them to DirectX.
- In commandlets, `spawn_actor_from_object` returns `None`. Use `spawn_actor_from_class(StaticMeshActor)` and assign the mesh afterwards.

## Credits (CC0, polyhaven.com)

- Rusty Metal 04: Amal Kumar
- Brushed Concrete: Dimitrios Savva (photography), Dario Barresi (processing)
- Small Harbour Morning: Greg Zaal (photography), Jarod Guest (processing)
