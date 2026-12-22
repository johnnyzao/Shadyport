---
name: blender-vtd-pbr
description: Create, redesign and texture ordinary elements of the Shadyport scenery in Blender and VibeTextureDesigner without Nano Banana. Includes urban modules, building interiors and finish studies on existing bases. Excludes decoration pieces and furniture (shadyport-decor), playable items, playable vehicles, clothing, skins and pieces with a Nano Banana concept requested or approved.
---

# Blender and VibeTextureDesigner

In partial copies, first confirm which resources are present. If the catalogue is missing, search for the materials in `Assets/` and `Content/` and state that the complete library could not be checked. Do not infer that a texture is new. Recover the required rules and checkers before the stage that depends on them. To install VTD, consult the [Doca 07 revision](https://github.com/ViniCortez/VibeTextureDesigner/tree/cd2ed2f5855dc8ad30f9e803f1d6fb8758ac8a28#setup).

Follow [Graphics](../shadyport-graphics/SKILL.md) and the [VTD procedure](../../../Docs/Rules/Assets.md#texturas-pbr-com-vibetexturedesigner). Confirm the [preview and art direction](../../../Docs/Rules/Previews.md) conditions before any visual work. Keep the trial in its own folder in `output/`. For modules and spaces also use [City](../shadyport-city/SKILL.md). Follow the process choice in [AGENTS.md](../../../AGENTS.md) by the function of the object. Use local references, documented photographs or the description in the request. No image generation and no PNG request are needed.

## 0. Choose the base and the detail

Before composing maps or looking for external textures, consult the [material library](../../../Assets/Shared/Materials/README.md) and the [catalogue](../../../Assets/Shared/Materials/catalog.json). Search by use and by surface, including synonyms. For a window, for example, check glass, frame and sill separately. Cross-check with the existing instances in Content. Compare scale, channels, repetition and cost at the expected distance. Record in the study the reused IDs or the gap that requires new maps. If adjusting parameters or masks is enough, preserve the common maps and move on to validation. For an approved reusable set, add a folder and update both indexes with the provenance, scale, recipe and hashes.

Also search for reusable models and modules. Record minimum distance, frequency, scale and contacts. For new pieces or an authorised redesign, adapt a copy or model in Blender at real scale. Check the silhouette, thicknesses, bevels that catch light, supports and clearances. Prepare pivots, collisions, moving parts and UVs with margins. Check the neutral mesh from several angles and keep the first version as a control. In a finish-only request, preserve the existing construction.

- On paving and facades use tileable materials at real scale. Break repetition with local variation and decals. Test the joints between modules.
- On repeated objects share meshes and materials. Vary marks with masks or parameters compatible with instances. Avoid an exclusive texture set per copy.
- On pieces seen up close, invest in the contacts and in the areas where wear is legible. Reserve unique maps for what depends on the geometry. The Doca 07 resolution is a study reference, not a production minimum.

## 1. Fix the control

When it exists, recover the delivered textured version, the recipe and the complete mesh. Compare the parts list with that of the file used in the bake. In Doca 07, for example, `bin.glb` contains only the body of the container. The lid, wheels and signage are in the scene. Work on a copy with the same scale, mesh, UVs and pivots. Record separately any limitations that would require remodelling.

Use the existing views or documented photographic references. Distinguish observation from hypothesis. For each component record material, usage event, affected area, protected area, size of the mark and affected channels. Also identify what the current version already gets right. A photograph informs colour and position, but leaves uncertainty about metallic and roughness.

## 2. Build the recipe

- Confirm the VTD version and paths with the Assets guide. Run the scripts from the local installation, with destinations in the trial folder. Consult the `--help` of the installed revision. Use `tools/blender/bake_mesh_maps.py` for position, world normal, curvature, occlusion and IDs. Keep the same frame of reference between sets. Check axes and limits in `maps/mesh_info.json` before locating marks. The base of a suspended piece can be far from the floor.
- Measure the intended size in texels by dividing the metres of the mark by `meters_per_px`. If it falls below one texel, test a higher density with a new bake or tileable detail at physical scale. Enlarging a finished map keeps the limits of the original. Document the working resolution and the delivery resolution.
- Separate by material and piece with IDs, UV islands or local coordinates. Combine general exposure, localised damage and microtexture. For example, restrict the abrasion of a grip to the contact area and the drips to the surface below their origin. Reserve intact areas. Keep unique masks separate from procedural patterns.
- Compose with `tools/layer_composite.py`. Inspect masks with `--preview 512` and isolate problems with `--until`. Check whether a later layer erases the earlier ones. Check dielectric paint, exposed metal and oxide separately. Avoid transferring the same stain to every channel.
- Connect sRGB colour and linear data to the Principled BSDF. Use OpenGL normal in the GLB and linear ORM with occlusion, roughness and metallic in R, G and B. For Unreal convert the normal to DirectX once.

## 3. Measure and correct

Compare the original A and the finished B with the same camera, light, exposure and on-screen size. If the resolution changed, also compare the two recipes at the same resolution and with the same mesh maps. In Doca 07, compare C and B to isolate the recipe, and B and D to isolate lid, wheels and axles. Check at game distance, at 100%, in macro, in profile and from behind. Move the light to detect inverted relief, uniform gloss and painted shadows. Inspect seams, repetition, marks outside the piece and loss of detail. Correct and repeat the affected views.

When there are reference maps, use `tools/vtd_reference.py` to compare regions. With a photo or description, consult `tools/vtd_prop.py` to prepare the recipe. Record failures per component even when the overall score improves. For a standalone GLB run [verify.py](../nano-banana-blender-pbr/scripts/verify.py), [validate-materials.py](../nano-banana-blender-pbr/scripts/validate-materials.py) and Khronos. Confirm that the packed sources reopen.

Keep recipe, masks, scripts, versions, origins, measurements and results next to the study. Report triangles, map sizes and storage cost separately. Only attribute gains in the game after measuring in Unreal. Preserve the controls. On integration, archive the sources in the family and validate in Unreal Development at real game distance, LOD, collisions, materials, draw calls and memory with a representative number of instances. Follow the Basement method before propagating the finish.
