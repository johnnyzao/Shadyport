# Street characters

## Wardrobe roster

The local Development Wardrobe offers Hush and Raven when their private assets are installed. [Elias “Hush” Ward](EliasWard.md) uses `SK_Hush`: our own body with the carbon quarter zip, olive cargo shorts, belt and black boots, all in one mesh of 12 326 triangles with three materials (`M_Hush_Outfit`, `M_Hush_Skin`, `M_Hush_Detail`) and three LODs. It replaced the previous 07F mesh on 22 December 2026. His head was rebuilt the same day from the sculpt: the hidden mouth interior and teeth are gone, and `M_Hush_Skin` draws the brows and lash line from `T_Hush_Brows`. He has no `Mouth` morph. The Wardrobe offers him no hair or ten cuts (`HushCuts` in ShadyportStreet.h), eight beards, eleven marks (`HushScars`), eight skin tones (`HushSkinTones`) and fourteen hair colours (`HushHairColours`), which also tint the brows and beard. He never wears make-up. [Menu](../../../../Docs/Identity/Menu.md) describes the pages. The private grooms are in `People/Street/Hair`, each with a scalp shade mask `T_Hush_Scalp_<cut>` read by `M_Hush_Skin`, and share `M_Hush_Hair`. They are written as (-Y, -X, Z) in centimetres around his own rest pose. The Cut field holds 0 for no hair and 1 to 10 for the cuts. He starts with the Crop (1), and the profile keys are `HushCut`, `HushBeard`, `HushMark`, `HushSkin` and `HushHair`. Run the Wardrobe with `-StreetShots=<isolated folder> -HushProof` to exercise every cut. `-StreetCut=N`, `-StreetBeard=N`, `-StreetScar=N`, `-StreetSkin=N` and `-StreetHair=N` pick them in the Test Zone. He has no face variants. Every male profile resolves to him when `SK_Hush` is installed. The original Street skeleton, bot presets and wire layout remain available to their existing consumers.

The approved sources are in `~/Humanoit/PrivateAssets/Shadyport/Hush` (`Base` for the body and rig, `Outfit` for the dressed version, `Engine` for the FBX and the import scripts), next to the card portrait `EliasWard.png`. The mesh is private and stays out of Git. The rig has the 88 bones of `SK_Street_M` with the arms 2.4 cm closer to the body, which the game aligns to `SK_Driver` in matches. `ShadyportSkinClearance` gives him Raven's measures instead of his own, because his loose shirt made it hold his arms out: his poses must stay the same as hers.

Use Tools/Shadyport.ps1 Live -Wardrobe to see him. Use -HushProof with -StreetShots=<folder> for the roster regression.

## Evelyn “Raven” Mercer

The [character record](EvelynMercer.json) reserves the identifier `EvelynMercer` for the [story](EvelynMercer.md). In the Wardrobe she appears as **Raven**. Raven is the only woman in the game. New Raven selections start with the ivory top, charcoal cargo shorts and black boots on the updated private installation. The default has black irises and eyebrows, with the hair, scar, heart, arm tattoo and make-up turned off. Saved layer flags and legacy packets keep their previous meaning. In the Wardrobe you can remove or restore the hair, the heart, the tattoo on the right arm, the scar and the make-up. The vertical arrows change section and the horizontal ones toggle the state. The face view lets you inspect the result. Only Scar03 uses the white left eye. Other choices use the right iris material on both sides. The combined scar material replaces the original baked mark. The arm uses M_RavenArmLayers when the tattoo is removed. Without the private material M_RavenLayers only the hair control appears. The match equipment stays separate.

In Development, the Hair page cycles through No hair and the locally installed cuts. The Wardrobe key `RavenCut` and the existing network Cut field use stable indices 0–5 for Groom_Raven_Wolfcut, RavenBuzz, RavenSweep, RavenCurtain, RavenKnot and RavenCrest. HideHair controls visibility independently. Old profiles without the key retain the original Wolf cut when visible. Missing optional packages fall back to the Wolf cut. Keep these grooms under `Private/Raven/FitLab/Content`. Run the Wardrobe with `-RavenShots=<isolated folder> -RavenCuts` to exercise selection, persistence, packet round trips and undo.

The Development editor uses Raven Tactical Optimized as the sole default female model. The project-relative root is `Private/Raven/FitLab`. It requires `Tactical.ready`, SK_Raven, the Tactical clothing and Groom_Raven_Wolfcut. Earlier installations are never selected automatically. The local portrait is `EvelynMercer.png` next to the Content folder. See the [ownership and hair source record](RavenRights.md). Install Git LFS before cloning, or run `git lfs pull` after updating. See the [Raven asset license](../../../../Private/Raven/FitLab/LICENSE.md). Each client with the base installed interprets the female field of the profile and of the network as Raven, including in old female looks and in bots. The server still validates the existing format. Without the private base, and in every packaged game, a female profile appears as the Inmate, because the current runtime mount is editor-only. The old data only changes on saving. The switch `-NoRaven` starts the editor without her, to test that case.

### Raven scars

Wardrobe > Marks offers None (the default) and ten mutually exclusive choices. Use the horizontal arrows or click a name. The order follows the approved [scar studies](../../Scars/SERIES.md) from Brow cut (01) to Jawline (10). White eye (03) uses the revised surface. The original baked mark is hidden under all ten maps. The private mount must contain M_RavenScars and T_RavenScar01 through T_RavenScar10, built locally with Tools/Street/raven_scars.py. Without the set the previous binary control remains available.

The Wardrobe key RavenScar stores 0 through 10. Until the first save, retired Mark indices are ignored and the original HideScar flag determines None or White eye. On the wire White eye retains Mark=0 and HideScar=0. None uses Mark=0 and HideScar=1. The other nine options carry their number in Mark with HideScar=1, so a client without these options can hide the baked scar. The packet sizes and male choices stay unchanged. Add -RavenScars to the RavenShots probe to test the menu, eye, materials, undo, save and replication round trips.

The previous female body, with her cuts, skins and clothing, was deleted on 2026-12-21. Two files with the old female suffix stay because Raven uses them: `SK_Duffel_Strap_F_Skeleton`, the skeleton of her bag strap, and `fbx/Clothing/Fdriver.json`, which drives the folds of her jacket. The private files still point to material paths from before the English rename. The `[CoreRedirects]` in `Config/DefaultEngine.ini` lead them to the current ones. Do not remove those lines.

To check the switch, the face, the animation, the undo and the saving, use `-ShadyportWardrobe -RavenShots=<pasta de teste>` on the Menu map. Add -RavenModules to check the 32 combinations. This proof writes the profile only in the test folder.

The additional fields 21 to 25 indicate the removal of hair, heart, scar, make-up and the drawing on the right arm, in this order. The old profiles use zero in the five fields. The network keeps the 21 bytes in the original look and uses 26 bytes for variants. Both the server and the clients need this version to transmit variants.

### Raven body

Raven has one body mesh, `SK_Raven`. The current Wardrobe has no Body page. Legacy RavenBody and network body indices resolve to zero without changing the face or other selections. The next Raven save writes zero for compatibility. Use -RavenForms with -RavenShots to check the retired page, packets, profile and male catalogue.

### Raven's clothing

The Wardrobe looks for SK_Jacket_Raven, SK_Mask_Raven and SK_Onda_Raven in the private mount. The fabric mask and the Wave are alternatives and both combine with the jacket. The local selection RavenPieces stays separate from Pieces in Street.ini. Like the other proof pieces, it does not go with the character into matches. Use -RavenClothes with -RavenShots to check the six combinations, the switch, the saving, the movement and the undo.

## Files only on this PC

The meshes and the textures derive from a licensed package and this repository is public. For that reason, Git ignores the FBX and PNG files of this folder and `Content/Shadyport/People/Street/`. Without those files, matches show the Unreal mannequin and the Wardrobe warns that the characters are missing. The cook does not include them for now either, so the same happens in a Windows package. Before packaging the game for distribution, confirm the licence of these resources.

## Try it

Open `Tools/Shadyport.ps1 Live -Wardrobe`. The Wardrobe shows only these characters.

| Key | Action |
| --- | --- |
| Up / Down | Change section |
| Left / Right | Previous or next option |
| Enter | Save |
| Z | Undo |
| Backspace | Return to the saved look |
| Space | Animate |
| Esc | Exit |

The look is kept in `Saved/Street.ini` and is what you take into matches. Each player sends theirs to the server, which validates and distributes it. Bots use the three base characters: Inmate, Raven and Locksmith.

In matches, the body follows the `SK_Driver` skeleton, which has Raven's measurements, stays invisible and still handles the poses, the impacts and the falls. For that reason, everyone has the same height and **you cannot delete `SK_Driver`**. It is in this `Content` folder, only on this PC. In first person, `M_SkinView` shows only the arms.

## How it is assembled

- The men share one mesh, `SK_Street_M`, attached to the `SK_Mannequin` skeleton and with its own reference pose. Raven has her own mesh in the private mount. The bodies are the morphs `Corpo_<id>` and the faces are `Cara_<id>`.
- The hair and the beards are separate meshes, attached to the `head` bone, with the same face morphs.
- The make-up, the marks, the shaved hair and the tattoos are layers of the material `M_Skin`.
- The catalogue is in `Source/Shadyport/Visuals/Characters/ShadyportStreet.cpp` and the page in `Source/Shadyport/Gameplay/Modes/Gallery/ShadyportGalleryStreet.cpp`.

## Rebuild

1. With `SHADYPORT_STREET` pointing to this folder, run `Tools/Street/import_street.py` in `UnrealEditor-Cmd` with `-run=pythonscript`. `SHADYPORT_STREET_ONLY` accepts `tex`, `mat` or `mesh`.
2. For the thumbnails, open the Wardrobe with `-StreetThumbs=<pasta>`, put them together with `Tools/Street/sheet.py <pasta> <Rua>/out/T_Street_UI.png` and import again with `tex`.
3. To check, open the Wardrobe with `-StreetShots=<pasta>`. The log ends with `STREET_PROBE PASS`.
4. To see them in game, open `TestZone?Admin?Parque?Kit` with `-StreetRun=<pasta>`. It photographs the three standing, crouched, at the wheel and fallen, and ends with `STREET_RUN PASS`. Use `-StreetHero=0` to `2` to fix one character.

<a id="abrir-a-boca"></a>
## Opening the mouth

The heads have no jaw bone. The morph `Mouth` rotates the jaw, the lower teeth and the beard up to 9°. The game turns it on in the Painkillers gesture (`OpenMouth` in `ShadyportMedkit.cpp`). After reimporting the meshes, create it again:

1. `blender -b --factory-startup --python-exit-code 1 -P Tools/Street/mouth.py -- <Rua>/fbx <saida>` calculates the shape of each mesh. Add the path of the private Raven `Fit 12.blend` to include Raven.
2. With `SHADYPORT_MOUTH=<saida>`, run `Tools/Street/add_mouth.py` in `UnrealEditor-Cmd` with `-run=pythonscript -EnablePlugins=GeometryScripting`. First close the game and the editor, which lock the meshes. `SHADYPORT_MOUTH_ONLY` accepts a name filter.
3. Raven lives in the private mount `/FitLab`. The header of `add_mouth.py` lists the options. Run it first with `SHADYPORT_MOUTH_DUMP=1`, then `mouth.py`, then again without that variable. It changes `SK_Fit12` and the materials `M_RR12_Skin`, `M_RR12_Teeth`, `M_RavenLayers` and `M_RavenArmLayers`: without the morph flag, Unreal swaps the skin and the teeth for the default material.
4. Always rehearse on a copy of the mount and film it with `Tests/plate_gesture.py --gesture pills --face --sex 1 --raven-from <cópia>/FitLab.uplugin`. The original only changes with the player's authorisation and with a backup.

The matching is done by vertex order and fails if a position differs by more than 0.01 cm.

## Clothing fit

The [local modular clothing trial](../../../../Tools/Street/Clothing/HANDOFF.md) applies the aiming and fabric corrections to the male Humanoit and validates the jacket and the mask in Unreal. Run it with `python Tools/Street/Clothing/fit_stage.py` from the root. It uses the local subfolder `fbx/Clothing/`, separate from the body import and from the playable catalogue.

### Raven faces and skin

On the updated private mount, SK_Raven preserves the R3 positions with Blender-derived normal rotations. This is the only supported female body mesh. It uses SK_Mannequin and follows SK_Driver in matches. Keep the shared driver, animation skeleton and fitted strap skeleton. Retired private mesh sources belong in RavenBackups outside the mounted plugin. Faces R1 through R7 use M_R3_Eye, M_R3_Brows and M_R3_Layers, M_R3_Paint or M_R3_Scars according to the active layers. The cloudy eye follows its scar. Original makeup on a numbered face enables the R3 graphite lip contour and its individual gloss. None leaves the lips unpainted. An explicit makeup style keeps its own colours. The original face keeps the previous materials.

Wardrobe portrait framing uses a longer lens and softer studio lighting. Match camera settings are independent. Add -RavenPortraits to the RavenShots command to capture the seven fronts and three-quarter views with the V26 groom and Original makeup. Use a fresh folder.

Wardrobe → Raven → Face offers Original and R1–R7 in the approved R3 selection order. The arrows cycle faces. The skin swatches on Face set the same manual tone on the head and body. Original in the skin row restores the selected face's own complexion. Changing face preserves a manual choice. The neutral face remains the default.

RavenFace and RavenSkin in the Wardrobe section default to zero on old profiles. The existing network fields Face and Skin carry 0–7 and 0–6 for Raven. The server validates both without private content. Missing optional face layers keep the neutral face on the final mesh. The local SK_Raven mesh adds RavenFace01–07 to the body and mouth targets. M_RavenFaceLayers uses T_RavenFold for the R3 nasolabial transition. The mask is specific to the approved mesh UVs. Keep these private assets out of packages and Git.

Use -RavenFaces with -RavenShots to exercise the seven faces, six manual tones and original complexions, profile reload, packet round trips, undo and face morphs. For a Development match test use -StreetHero=1 -StreetFace=5 -StreetSkin=4.


### Wardrobe comparison

Run the Development Wardrobe probe with `-RavenShots=<isolated folder> -RavenCost` at 1280 × 720, with real time, VSync off and the approved private mount. Modes 0–3 show Inmate, clean Raven, R5 with Switchblade, White eye and both tattoos, then the same look with Groom_Raven_Wolfcut. Each 300-frame block discards 120 warm-up frames, samples 160 wall-clock frame intervals and captures a screenshot after sampling. Repeat in reverse order. Check the RAVEN_COST markers and screenshots. LOD0 triangle counts cover the main mesh only. This is a foreground character comparison, not a match or multiplayer benchmark.
