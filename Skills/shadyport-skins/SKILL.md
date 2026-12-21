---
name: shadyport-skins
description: Create, adapt or review skins, patterns, paint jobs and PBR finishes on already approved Shadyport 3D pieces, including clothing, weapons, objects and vehicles. Use when only the surface changes. Excludes new models, shape changes, body fitting, rigging and icons.
---

# Shadyport Skins

Start from the approved piece. This skill contains the necessary Blender flow. It needs no concept generation, reconstruction or clothing fit. Follow the [project rules](../../AGENTS.md), including graphics, art direction and preview authorisations, and [materials](../../Docs/Rules/Assets.md). Approving a skin does not authorise changing the game, publishing or spending credits.

## 1 · Fix the base in Blender

- Confirm the revision, origin, licence, measurements and use. Keep the original, the hashes and an initial view. Work on a copy in output/ per run. If the request requires changing outline, contact, clearances, rig or UVs, separate that change from the skin and identify the pending decision.
- Open the reference and the previous version. Record per component the area, colour, orientation, real dimension, finish, marks to keep and intact areas. Keep dedicated masks for symbols, scratches and distinctive wear, separate from secondary noise. Without a new reference, preserve the approved identity.
- Inspect on the copy the islands and the UV channel actually used, density, mirrors, overlaps, mipmap margin, seams, slots and behaviour under deformation. Use a temporary grid to check distortion. A total UV area of 1 does not rule out overlap. Preserve pivots, hierarchy, indices, normals, tangents, groups, weights, corrective shapes, controllers and LOD.
- To share a texture between variants, compare per-corner coordinates, faces, orientation and physical correspondence of the panels. Test each variant worn or assembled. If there is a conflict use masks or maps per variant. Never correct the original to make the drawing fit.

## 2 · Prepare and connect the maps

Reuse the base material and the valid channels. Separate substrate, pigment, relief and wear. Orient the weave or the brushing at the scale of the piece. Avoid shadows and reflections painted into the colour. For specific wear use the maps of the mesh itself and a VibeTextureDesigner recipe as described in Assets. Do not confuse synthetic micro-occlusion with geometry AO. Preserve glass, transparency, emission and materials outside the request.

### Approved textile profile

The bandana SK_Mask_M from 97a2b750 uses a horizontal 2048 × 512 atlas across the five panels. Front at U 0.5, nose at V 0.672 and join at the nape at U 0/1. Make the repetition match at the ends or fade the pattern near the join. Compensate in the drawing for the vertical compression observed on the piece.

Use Python with NumPy, Pillow and OpenCV and a local installation of [VibeTextureDesigner](https://github.com/ViniCortez/VibeTextureDesigner/tree/cd2ed2f5855dc8ad30f9e803f1d6fb8758ac8a28). The example starts from the root with a new working folder, an opaque RGB PNG already aligned and the copied FBX. Adjust the paths. Pass --cli if the executable is outside target/release.

~~~powershell
$s = "Skills/shadyport-skins"
$d = "output/ensaio-skin"
python -B "$s/scripts/fabric.py" "$d/estampa.png" "$d/mapas" --preset 1 --vtd output/rua-vtd/vtd
~~~

The profiles in [bandana.json](assets/bandana.json) follow the order Azulejo, Brasa, Maré, Mordida and Solstício. Each line contains U/V cycles, fabric roughness, reduction by ink and relative ink height. For variants pass --recipe with an adjusted copy. The profile applies weave, fibre variation, hem and stitches at the horizontal edges. Use --ink-mask with a grey mask that is white on the ink for new drawings. The luminosity estimate reproduces the study and fails on dark pigments. The drawing is a separate input.

For other atlases adapt the recipe on a copy, measure the scale and locate the seams with masks. For paint, polymer, wood or metal use maps of that family. Avoid fabric on rigid surfaces. Zero metallic for fabric and common opaque paint, metal only where the metal substrate is exposed.

### Blender 4.5

~~~powershell
$b = @("-b","--factory-startup","--disable-autoexec","-t","3","--python-exit-code","1","-P","$s/scripts/blender_skin.py","--")
blender @b "$d/SK_Mask_M.fbx" SK_Mask_M
blender @b "$d/SK_Mask_M.fbx" SK_Mask_M --maps "$d/mapas" --slots 0 1 2 3 4 --out "$d/M.blend"
~~~

The first command inspects the object by name. The second applies an opaque atlas only to the indicated slots, packs the three PNGs, reopens and compares the data in the adjacent JSON. Use new destinations. It accepts FBX, GLB and BLEND. The comparison starts after the import and covers the chosen object. Check separately the import, other objects, animations, controllers and external dependencies. For special shaders duplicate the material and preserve the specific connections instead of replacing the whole slot.

In the Principled BSDF use BaseColor.png sRGB, NormalGL.png tangent through Normal Map and linear ORM.png with G roughness and B metallic. Reserve R for occlusion at the destination, without darkening the albedo. The helper does not connect AO to the Principled. For Unreal use NormalDX.png with the green already inverted once. If you export a standalone GLB, also connect the occlusion to the exporter, preserve the OpenGL normal, validate with Khronos and reopen to compare channels, tangents and geometry. Do not redistribute private meshes.

## 3 · Check and correct

Compare reference, previous version and result at 100% before zooming to 200% and 400%. Keep camera, light and exposure. Check front, profile, back, game distance, and diffuse and grazing light in motion. Check seams, repetition, legibility, flicker, compression, relief, gloss and marks on each component. Record deviation, correction, before/after and limitations. Correct regressions and repeat the affected views after exporting.

In the authorised preview use desktop Chrome with rotation, zoom, side light, original base and a plain colour/PBR toggle in the same framing. For clothing synchronise the two Humanoits. Keep in output/ the captures, versions, recipe, parameters, provenance and tests. Preserve the previous reference. Distinguish study, artistic approval and integration tested in Unreal Development. Only integrate when requested.
