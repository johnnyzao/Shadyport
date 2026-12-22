---
name: shadyport-customization
description: Add or adjust independent options for hair, beard, eyebrows, make-up, eyes, tattoos, scars and skin on existing Shadyport characters, including the preparation of Raven variants and validation in the Wardrobe.
---

# Character customisation

Read AGENTS.md and the applicable rules in the root. Confirm the base, the requested option and whether the delivery involves only the resource, the fitting room or also the match. For a new character use shadyport-character. For clothing or accessories use shadyport-wardrobe. Before producing resources apply shadyport-graphics and the route in Assets.md, including the lookup of existing materials. Keep originals and licensed derivatives in local private storage. Never send them to external services, to public Git or to the package. The skill does not authorise spending. For paid or uncertain Tripo operations follow the per-operation block in AGENTS.md. Before a preview or art direction decision follow Previews.md, with explicit authorisation and Astra 6.3 low.

## Determine what can change

Consult Assets/Characters/Models/Street/README.md and EvelynMercer.json. In Source/Shadyport/Visuals/Characters/ read ShadyportStreet.h and .cpp, ShadyportFitting.cpp and the consumers in Gameplay/Modes/Gallery. Follow Options, Limit, Check, Apply and Wear up to the visible result.

Raven is EvelynMercer, private Fit12. The default appearance keeps the original material. Use HideHair, HideHeart, HideScar, HideMakeup and HideArm to remove elements from Raven. The value zero preserves the element. The hair is Groom_Raven_Wolfcut. On Raven, HideScar also restores the blue iris in the left eye. The white eye and the scar form a single option. The three facial controls require /FitLab/M_RavenLayers. The tattoo on the right arm uses /FitLab/M_RavenArmLayers and keeps the face settings. Check the colour, normal and control textures of both. Run the proof -RavenShots with -RavenModules to validate the 32 combinations. In WITH_EDITOR, RavenAvailable requires SK_Raven. Raven has one body mesh, clears old morphs before applying the selected face and the RuaCorte/RuaBarba pieces, assembles Groom_Raven_Wolfcut with the RavenHair tag and exits before the normal options. A new index in Rua does not, by itself, change Raven. Preserve the Rua path in the absence of FitLab and the behaviour without the Rua resources. Do not convert old profiles into variants or change the narrative identity. If a clean base or an authorisation to change the identity is missing, document the limitation and proceed only with the independent work.

## Build a removable option

Inspect the editable source, materials, UVs, weights and components. Identify what is baked into the final texture. To remove a built-in mark recover the authorised clean base and recompose the original appearance in layers on a copy. A transparent mask over the existing mark does not erase it. Distinguish restoring the original from removing an element.

- **Haircut and beard** — separate Cut, Hair, Tips, Beard and BeardColor. Use one component per piece, reuse or remove the previous one when swapping and clean up when changing base. Check the fit on the head and jaw, with and without a pose leader. The pivot of Groom_Raven_Wolfcut belongs to that piece. Test ears, collar, hats, shadows and LOD.
- **Eyes and face** — isolate the iris from the sclera and the cornea. Preserve the source asymmetry and only create per-side controls when requested. Separate Brows, Makeup, Shadow and Lips with local masks. Test eyelids and corners of the mouth. Avoid changing a material shared by several characters.
- **Marks** — use Mark for scars and InkFace, InkNeck, InkChest, InkBack, InkRight or InkLeft for tattoos. Check anatomical side, mirrored UVs, seams and deformation. Separate pigment, relief and roughness. Always compose from the clean base in a stable order and test the overlap with make-up and Skin variations.

Reuse compatible identifiers. Do not recycle saved indices or confuse the absence of an option with its colour. Before extending EField or limits check serialisation, server validation, bots, old profiles and clients without the base. If a field cannot hold the choice, design the migration and the default value before exposing it. Place the application of the variant in the path actually used by the base. Preserve rig, collisions, equipment and animation.

## Check one change at a time

From the root, choose a unique run name. The helper reads the current EField and creates output/barba-01/appearance.json without replacing an earlier record.

~~~powershell
$script = '.agents/skills/shadyport-customization/scripts/appearance.py'
python -B $script barba-01 --init Beard
# Fill in before, after and undo with the observed identifiers.
python -B $script barba-01
~~~

Record each value as text, including numeric indices. Use a stable identifier for confirmed absence. Do not invent measurements. The helper compares the three complete records and requires that only the target changes and that undo restores everything. It does not measure pixels or confirm engine support. For two options A and B repeat the proof of A with B active and inactive, then reverse the order. Compare the combined result and remove each layer separately.

For integration follow Bulk and Development. Keep the K catalogue when applicable, English and the PT-PT translation, and run python Tests/languages.py. Use Tools/RunTest.py for Unreal Development tests in the Menu with -ShadyportWardrobe and -RavenShots=<absolute run folder in output/>. Check face, base swap, undo, save and reopen. Confirm in the TestZone in motion on both shoulders, with and without private resources and on two clients if it affects the network. Report separately the record, the private resources available, the engine proof, the approval and what was left to integrate.
