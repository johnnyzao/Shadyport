---
name: shadyport-graphics
description: Use in Shadyport when creating, adapting or choosing 3D assets, scenery, materials, lighting and graphical effects, and before each paid operation in Tripo. Searches for reuse and assesses visual and performance cost. Excludes isolated 2D UI.
---

# Graphics decision in Shadyport

Read the root AGENTS.md, including the applicable sections beyond the automatic excerpt. Respect the Astra authorisation for art direction and previews. Technical research does not need a preview.

## Before generating

Define the minimum distance in the game camera, the quantity in the scene and what requires silhouette, collision, articulation or grip. Steps 1 to 5 serve to choose the base. Step 6 is mandatory for creation and redesign. For batches, group only variants with the same base and requirements.

1. Search originals and local content from the root with `python .agents/skills/shadyport-graphics/scripts/search.py caixote crate caixa`. Replace the terms with PT/EN names and internal names. Also search Source and Docs with rg. Confirm in the README, HANDOFF and Unreal references whether the candidate is approved, integrated and usable. An empty result by name does not exhaust the search.
2. Try to adapt a copy or instance. Check scale, pivots, UVs, rig, materials, rights and moving parts. Preserve originals and revisions.
3. For surface differences, try parameters, masks, decal or normal. Consult [techniques](references/techniques.md) to choose and measure. Do not regenerate a mesh for a colour.
   If a shader technique is missing, follow the [Studio lookup](../../../Docs/Rules/Studio.md#referências-externas) to study an example on Shadertoy. Compare the effect and the GPU cost with the local solution in the same scene.
4. For simple or repeated shapes, combine modules, primitives and instances. Ensure real collision and separate interactive parts.
5. Consult the available library, including local packs, Fab and accessible licensed resources. Confirm licence, provenance and adaptation cost before incorporating. Do not buy or publish on your own initiative.
6. For modular clothing and accessories of the Humanoits apply [Wardrobe](../shadyport-wardrobe/SKILL.md) and go to point 7. To change only the skin of an approved piece, keep the geometry and assess the surface on the original. To create, redesign or finish ordinary map scenery without a Nano Banana concept requested or approved for that version, apply [Blender + VTD](../blender-vtd-pbr/SKILL.md) and go to point 7. To create or redesign another 3D asset, always apply [nano-banana-blender-pbr](../nano-banana-blender-pbr/SKILL.md), even when you find a base in the previous steps. Use the Nano Banana image, do the modelling and the PBR finish in Blender, check the GLB and compare the result with the reference. Complete the three passes of version 2.1, the imperfection map, the regression check at normal scale, the two PBR checkers and the visual sheet with corrections before presenting the result. Flat colours, a study mesh or a single front render do not satisfy this stage.
7. Only assess new 3D generation in Tripo if the record shows the failure that remained after correcting and testing again in Blender, the visible or functional impact and how the generation could solve it. The category of the object is never enough. Preserve the authorisations below and apply the Image-to-3D route only in that exception.

For scenery finishes, apply the [Basement method](../../../Docs/Rules/Assets.md#método-da-cave), including the check for materials replaced by Unreal. To compose PBR materials or generate wear from the geometry, follow the [approved VibeTextureDesigner procedure](../../../Docs/Rules/Assets.md#texturas-pbr-com-vibetexturedesigner).

## Spending control

Before each Tripo operation that is paid or of uncertain cost, present the asset, operation, quantity and cost or uncertainty, and wait for the user's explicit authorisation for that operation. An asset request, an artistic approval or an earlier call does not authorise spending. Each repetition requires new authorisation. Never confirm on the user's behalf, change the block, or use Studio, the API, Blender or another route to get around it. If the control prevents execution, leave the submission to the user.

Before submitting, leave in the plan or the asset record a line with the concrete candidates, the limitation of the alternatives, the operation, the quantity and the expected credits when known. Identify unknown costs. Check tasks in progress and recoverable results. Never resend a request whose state is uncertain. Recover by ID first. Test one unit before scaling a family. Only repeat if you identify the defect, the change that solves it and the coverage by the existing authorisation. Do not exceed the authorised budget.

Keep ID, original, observed cost when available and decision in the corresponding README or HANDOFF. In reuse, state the origin and what changed. Distinguish study, import and validation in the game. Do not extrapolate savings. Consult the [initial audit](../../../Docs/Graphics-Audit.md) as a starting point and always confirm the current state.
