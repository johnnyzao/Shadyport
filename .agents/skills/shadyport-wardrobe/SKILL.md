---
name: shadyport-wardrobe
description: Create, adapt, equip and test Shadyport modular clothing on the two Humanoits. Use for clothing, bandanas, masks and wearable accessories with changes of shape, fit, weights or attachment. Excludes surface-only skins, props and isolated icons.
---

# Modular clothing of the Humanoits

Work from the Shadyport root. This recipe contains the complete path of a piece. Use the local rules for authorisation, licence, queues and validation. Keep each study in output/ with independent versions. Distinguish concept, mould, proof in the Wardrobe and equipment in a match. Record how far the request went.

## 1. Reference and choice of mould

Search in Assets, Content, Source and Docs by name, synonyms, slot and skeleton. Confirm what is actually installed. Open the original, check licence, coverage, fastenings, contact points, material and scale. Recover a mould by the movement required. A rigid face mask can reuse the rig of a bandana without inheriting the neck weights. Keep the original and control captures. For a change of colour or texture only, preserve geometry, rig and UVs.

Before art direction or preview in Codex confirm explicit authorisation for Astra 6.3 in this task. Visually inspect the reference. Distinguish visible features from hypotheses. If a view that changes the construction is missing, propose a verifiable solution. Prepare a ready-to-use prompt, even without an image. Use the authorised generator or deliver the prompt and ask for the PNG. Do not submit to external services or spend credits without authorisation.

> Draw a single original piece [type and covered area] in [materials, colours and localised wear]. Preserve [outline and identifying elements]. Show orthographic front, profile and back at the same scale on the same neutral mannequin, with no hair hiding the contacts. Show [openings, seams, fastenings and clearance] in the three views, with the same construction. Diffuse light, plain background, whole piece, no text, invented brands, hands or interface.

Confirm the concept before reconstructing. Create a [control sheet](references/proof.md). Mark per view the details to keep, defects to correct and inferred areas.

## 2. Mould, rig and finish

Work on a Blender copy of Hush's private body, SK_Model_M, for the man and of Raven's private body for the only woman. Measure in a common space, test the metres to centimetres conversion and keep the bind pose and the names of the SK_Mannequin skeleton. Build each size from the visible surface, including the face and body variants. Do not scale the first size uniformly.

- Articulated fabric — follow the joint rings, give clearance at the armpits and groin, transfer weights by surface of the same region, normalise and check the twist. Correct the topology before creating pose corrections. Validate the start and end of each correction.
- Rigid accessory — attach to the appropriate bone, separate the flexible areas. Use coherent transforms per plate. Check the stability of the ornaments and the visibility of the eyes, mouth, hair and ears.
- Analyse the layers together. Avoid covering penetrations with global scale. Only hide fully covered skin and restore it when unequipping.

Compare the neutral silhouette in the approved views. Model thickness, cut-outs and reliefs that change shadow or profile. Preserve seams and local marks in the UV, with margins for mipmaps. Separate fabric, metal and lining. Use sRGB base color, tangent normal and linear roughness and metal. In glTF use OpenGL normal, G for roughness and B for metal. Convert the normal once to DirectX in Unreal. Check under moving light, close to the piece and at game distance. Keep a BLEND with packed resources and export a skeletal FBX. Reopen the result and check scale, orientation, morphs, weights and materials. If there is a GLB, validate it with Khronos.

### Lower garments and footwear

Lock approved pieces. For trousers, shorts or boots follow the [lower-body checks](references/proof.md#lower-body-checks) before detailing and again on the final evaluated surfaces. Keep a render with the underlying body visible. A skin mask can conceal a failed fit.

## 3. Proof and integration

Run the matrix of the sheet. Correct, repeat and compare with the previous version at 100% before the details. A visible failure blocks approval even when the measurements pass. For an authorised preview use desktop Chrome with rotation, zoom, comparison, switching between the man and Raven, variants and relevant movements. Preserve the reference and the control.

In the authorised integration create distinct IDs, keep existing pieces and saved choices, validate unequipping, swapping body, undoing and reopening. Expose texts in English and pt-PT. Use Leader Pose when the skeletons are compatible and apply the necessary morphs to the piece itself. Check in Unreal Development the loaded asset and the real materials without fallback. Do not publish licensed local originals. For a match also check LOD, budget of the dressed body, weapons, backpacks, transitions, network observer and cost in the TestZone. Deliver results and gaps per phase.
