# Independent characters · resumed on 14 December 2026

## The player's latest directions

Conversation of 13 December 2026 on BitBuddies. The player rejected Sarja because they recognised the previous base and found the movement strange. They asked for the study to stay completely apart from Shadyport.

> «Eu não quero que compres nada.»
>
> «Esquece a nossa base, o nosso projeto.»
>
> «Estas personagens são completamente à parte»

Use public photographs and videos to assess proportions, quality of skin, hair, clothing, textures, posture and movement of original characters. Without buying resources or reusing Shadyport's models, skeletons, animations or art direction. Keep Sarja discarded. The player asked for Astra 6.3 for this art direction. There is no approval of the latest proposals and no integration request at this stage.

## Where to resume

The [independent study](Studies/Urban-Figures/README.md) is stored in the documentation, outside the playable content. To continue, extract the [complete version 01](Studies/Urban-Figures/Urban-Figures-01.zip) to a working folder outside Shadyport. Preserve this version for comparison.

| Reference | Status on 13 December |
|---|---|
| [Nico](Studies/Urban-Figures/references/Nico.png) and [Íris](Studies/Urban-Figures/references/Iris.png) | Image concepts. The 3D models and the movements are missing. |
| [Illustrated Nilo](Studies/Urban-Figures/references/Nilo.png) | Compare with the real renders of the [full body](Studies/Urban-Figures/Nilo-Body.png) and [face](Studies/Urban-Figures/Nilo-Portrait.png). The difference in finish is still visible. |
| [Static scene](Studies/Urban-Figures/Nilo.blend) and [animated scene](Studies/Urban-Figures/Nilo-Walk.blend) | Independent prototype in Blender 5.2.5, 28 bones. The walk in place has 24 frames at 24 fps. Confirmed that the cycle closes and that at least one sole is supported in every frame. |
| [360° video](Studies/Urban-Figures/Nilo-360.mp4) and [walk script](Studies/Urban-Figures/Walk.py) | The video shows three cycles of the real geometry. Travel, speed changes, turns and carrying still have to be validated. |
| [Third person](Studies/Urban-Figures/references/Third-person.png), [Íris with box](Studies/Urban-Figures/references/Iris-cargo.png) and [generation requests](Studies/Urban-Figures/references/Prompts.md) | Illustrations generated to study framing, clothing and weight distribution. They are not game captures. |

## FLUX concept · 14 December 2026

The [thief generated in FLUX.1-schnell](Identity/Characters/Thief-Concept-FLUX/HOW-IT-WAS-MADE.md) is free and has an Apache 2.0 licence. The player chose it as the base. The [prompt for Astra 6.3](Identity/Characters/Thief-Concept-FLUX/PROMPT-ASTRA.md) completes the views and takes the character to 3D inside the game.

**Phase 1 approved for modelling.** [Chosen direction and FLUX references](Identity/Characters/Thief-Concept-FLUX/views/README.md). Face B, hair A and clothing from figures 2 and 5 of sheet 7. The scarf goes up during heists and rests around the neck at idle. The [local series](Identity/Characters/Thief-Concept-FLUX/views/LOCAL.md) uses FLUX.1-schnell (Apache 2.0) in GGUF Q3_K_S with stable-diffusion.cpp and CUDA on the RTX 3060 Ti. There are studies of the scarf down and up. The player chose the first local close-up and the narrow band. The [six-view sheet](Identity/Characters/Thief-Concept-FLUX/views/six-views/revision-02/README.md) was revised with the frontal face preserved, copper hair, larger bag, dark hems and adjusted three-quarter views. The player approved the faces and the size of the bag for the 3D study. Profile separate from C2.

**Phase 2 under review.** [Local gallery](http://127.0.0.1:18754/index.html#frente) · [playback and limits](../.artifacts/ladrao-fase2/LEIA-ME.md). TRELLIS (MIT) preprocessed the six images, but the GPU quota prevented the generation. Independent mesh built in Blender 5.2.5 LTS (GPL), with embedded textures and WebGL inspection in Three.js (MIT). The BLEND and the GLB were reopened. Approval of the volume, retopology for deformation, material finishing and validation in Unreal are missing. No rig or animations.

## What is left to finish

1. Open the Nilo concept and the two real renders side by side. Correct proportions, face, hair, hands, connection of the sleeves to the shoulders and clothing deformation. Work on folds, seams, zips and differences in shine between skin, fabric, metal and nylon.
2. Build the figures that still exist only as images. Check the finish from the front, in profile, from behind and at the distance of the third-person camera, with the same light in all comparisons.
3. Complete idle, walk, run, start, stop, turn and carrying. Review the weight transfer, the contact of the soles, the arms, the strap and the pouch. Compare the free walk with the posture of someone holding a box or carrying a bulky item in each hand.
4. Deliver editable models, real renders and a movement video. Identify whatever is still to be validated. Keep the work independent until the player says otherwise.
