---
name: nano-banana-blender-pbr
description: Convert Nano Banana images into Shadyport 3D Blender PBR assets. Use automatically when asked for a new item, to redo a model, create a prop or assess 3D generation in Tripo, even with no image attached. Excludes isolated icons, mere import and ordinary map scenery without a Nano Banana concept requested or approved.
---

# Nano Banana → Blender PBR · 2.1

Apply the [root rule](../../../AGENTS.md), the base selection in [shadyport-graphics](../shadyport-graphics/SKILL.md) and the [asset rules](../../../Docs/Rules/Assets.md). Make use of research already done. Distinguish study from implementation. In Codex confirm explicit authorisation for Astra 6.3 before art direction or preview. Do not assume authorisation from another task.

For ordinary scenery without a Nano Banana concept requested or approved for this version, use [Blender + VTD](../blender-vtd-pbr/SKILL.md) without asking for a PNG.

## Before modelling

- Identify the item in Assets, Content, Source and Docs. Recover icon, model, measurements, pivot, interaction and approved state. Keep the original as a control. For new items use the orientation and scale of the family and flag hypotheses.
- Look for the Nano Banana concept approved for this version. If it is missing, deliver the best existing image and a prompt ready to paste, adapted to the object. Without an original, start from the description. Ask for the PNG before the reconstruction. Do not submit files, order 3D or spend credits.
- In the prompt specify silhouette, colours, materials per part, signs of use and details recognisable in game. Ask for the whole piece with visible contacts, uniform background, diffuse light, no hands, invented brands or interface. For complementary views follow the family. Flag inferred faces and ask for another view if an unknown changes the function.
- Visually open the PNG, the syringe as the precision standard and the relevant examples of the [material library](materials/recipes.md). The PNG of the request determines identity and condition. Zoom into each component and start the [control sheet](references/quality-control.md) in the study folder before building. Include all the requested and distinctive details. In Estiva, for example, if visible, separate the fold of the tabs, rivets, wires, ribs, grip texture, brushed finish of the rod and the three rings.

Before any change create the [imperfection map](references/quality-control.md#mapa-de-imperfeições) of the PNG and keep an initial view. Also identify what the previous version already got right. If the request is for materials only, the construction pass checks and preserves the approved base. Work on a copy, without remodelling, redoing UVs or changing pivots.

## Pass 1 · Construction

Work on a copy at real scale in Blender. Separate moving parts, grip, pivots and transparencies. Model what changes outline, shadow, contact, clearance or parallax, including visible thicknesses and engravings. Compare the neutral mesh with the concept at the same angle and in profile and from the back. Correct the shape before texturing. If the PNG enlarges one of the parts, preserve the physical scale and also offer an individual comparison with equal framing.

## Pass 2 · Materials

1. Adapt the library recipes in an isolated folder. Prepare UVs with margins and without overlap in the areas of unique wear. Distinguish materials, orient the grain or brushing and use the [VibeTextureDesigner procedure](../../../Docs/Rules/Assets.md#texturas-pbr-com-vibetexturedesigner) for composition and wear. Combine curvature, occlusion, position and masks with localised painting. Reproduce each distinctive mark of the reference with its own mask in UV or local coordinates, including scratches on smooth panels outside the contact areas. Separate those masks from the procedural wear, so that reducing noise or polishing the material does not erase identified marks. Place secondary wear where there is friction. Avoid uniform noise and light painted into the colour.
2. Connect to the Principled BSDF sRGB base colour, tangent normal and linear roughness/metal. In glTF use OpenGL normal, G for roughness and B for metal. Convert to DirectX exactly once at integration. Choose resolution and detail scale by family. Test each material under moving light, even in a shared atlas. Justify constant parameters for glass, paint or other simple parts.
3. Keep PNG, scripts, versions, BLEND with packed textures and standalone GLB. Reopen without depending on external paths. Check dimensions, pivots, tangents, materials, triangles and cost. Validate with Khronos, investigate warnings and run in the root with Python and Pillow, replacing the path.

```powershell
python .agents/skills/nano-banana-blender-pbr/scripts/verify.py caminho.glb
python .agents/skills/nano-banana-blender-pbr/scripts/validate-materials.py caminho.glb
```

## Pass 3 · Polish and rejection

Run the [complete visual protocol](references/quality-control.md). The connection and pixel tests do not certify artistic quality. Correct each failure on your own initiative, repeat the affected views and the tests of the final file. Compare PNG, previous revision and result at 100% before the enlargements. If a distinctive mark visible in the reference at the same scale disappears, or a detail already achieved is lost, correct it and compare again. A visible failure blocks completion. If a concrete limitation persists, present the study as incomplete with evidence. Do not wait for the player to do the first inspection.

In the authorised preview in desktop Chrome, allow consulting the PNG, and rotating and zooming original and result in sync with equivalent light and scale. Without an original, compare the base without finish with the final piece and identify it as a study. Include macro, profile, back, mesh and an option to turn PBR off. Preserve previous versions. Keep captures in output/ per run.

For authorised implementation archive the sources in the family, follow Caldera and the rules for icons, catalogue, language, contacts and validation in Unreal Development. A preview does not prove integration. Only consider Tripo with a persistent limitation documented after correction. Show the view, impact in game, alternatives tried and expected benefit. Follow the credit control of the graphics skill. Never trigger an operation automatically.
