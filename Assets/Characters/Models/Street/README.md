# Street characters

## Wardrobe roster

The local Development Wardrobe offers Raven, and Hush when his private assets are installed. [Elias “Hush” Ward](EliasWard.md) uses `SK_Model_M`: our own body with the carbon quarter zip, olive cargo shorts, belt and black boots, all in one mesh of 12 326 triangles with three materials (`M_Hush_Outfit`, `M_Hush_Skin`, `M_Hush_Detail`) and three LODs. It replaced the previous 07F mesh on 22 December 2026. His head was rebuilt the same day from the sculpt: the hidden mouth interior and teeth are gone, and `M_Hush_Skin` draws the brows and lash line from `T_Hush_Brows`. He has no `Mouth` morph. The Wardrobe offers him no hair or ten cuts (`HushCuts` in ShadyportStreet.h), eight beards, eleven marks (`HushScars`), eight skin tones (`HushSkinTones`) and fourteen hair colours (`HushHairColours`), which also tint the brows and beard. He never wears make-up. [Menu](../../../../Docs/Identity/Menu.md) describes the pages. The private grooms are in `People/Street/Hair`, each with a scalp shade mask `T_Hush_Scalp_<cut>` read by `M_Hush_Skin`, and share `M_Hush_Hair`. They are written as (-Y, -X, Z) in centimetres around his own rest pose. The Cut field holds 0 for no hair and 1 to 10 for the cuts. He starts with the Crop (1), and the profile keys are `HushCut`, `HushBeard`, `HushMark`, `HushSkin` and `HushHair`. Run the Wardrobe with `-StreetShots=<isolated folder> -HushProof` to exercise every cut. `-StreetCut=N`, `-StreetBeard=N`, `-StreetScar=N`, `-StreetSkin=N` and `-StreetHair=N` pick them in the Test Zone. He has no face variants. Every male profile resolves to him when `SK_Model_M` is installed. The original Street skeleton, bot presets and wire layout remain available to their existing consumers.

The approved sources are in `~/Humanoit/PrivateAssets/Shadyport/Hush` (`Base` for the body and rig, `Outfit` for the dressed version, `Engine` for the FBX and the import scripts), next to the card portrait `EliasWard.png`. The mesh is private and stays out of Git. The rig has the 88 bones of `SK_Street_M` with the arms 2.4 cm closer to the body, which the game aligns to `SK_Model_F` in matches. `ShadyportSkinClearance` gives him Raven's measures instead of his own, because his loose shirt made it hold his arms out: his poses must stay the same as hers.

Use Tools/Shadyport.ps1 Live -Wardrobe to see him. Use -HushProof with -StreetShots=<folder> for the roster regression.

## Evelyn “Raven” Mercer

Since 22 December 2026 Raven has her own light body, `SK_Model_F` in `/Game/Shadyport/People/Street`: 12 192 triangles, three materials (`M_Raven_Outfit`, `M_Raven_Skin`, `M_Raven_Detail`), three LODs and the `Mouth` morph. She appears in the editor and in packaged games. `-NoRaven` starts the game without her, and the Inmate stands in. The approved sources are in `~/Humanoit/PrivateAssets/Shadyport/Raven08`.

The Wardrobe shows her Characters, Face, Hair, Face tattoos, Tattoos, Marks and Makeup. She has no jacket or mask. She uses the shared arm measures of `ShadyportSkinClearance`, and the menu plays `MenuRaven.bin`, Hush's solved motion carried to her joints. Her bag strap is `Equipment/Duffel/SK_Raven_Strap`.

On 24 December 2026 she gained highlights, four full-colour paints, brow cuts and tattoos, all on the same mesh:

- **Highlights.** The field `Tips` (0 for none, N for hair colour N−1) sets `HasTips` and `Tips` in the lock materials. Hair and highlights share 24 colours. Saved as `RavenTips`.
- **Paints.** Clown, Hood, Grease and Half skull took the places of Switchblade, Quill, Afterhours and Solstice. Their texture holds colour and cover, `HasPaint` is 2, and they take no eyeshadow or lipstick. `RavenPaintVersion` is now 2: a saved look with one of the four retired styles comes back without paint.
- **Brow cuts.** `BrowCut` of `M_Raven_Detail` opens the brow under scars 1 and 3.
- **Tattoos.** `T_Raven_Ink` holds all 54 designs. `M_Raven_SkinLayers` places them from the rest pose position, with no extra UV, through `InkLimbs`, `InkTrunk` and `InkFace`. Arm and leg designs close round the whole limb, and the head designs leave the ears clear. The ten fields from `BodyInk` hold one design for each zone (1–5), with one zone for each hand, and the three from `FaceTattoo` hold up to three face tattoos (1–9). The heart uses one of the three places, and the older right arm sleeve excludes the new right arm designs. `Check` enforces both. `RavenInkVersion` is 2: an older saved look gets its hand design on both hands. The network look sends these thirteen bytes only when one is set.

The ten scars, seven make-up styles, heart and right arm tattoo were redone for her on 23 December 2026. They keep the saved indices and the network fields. The mesh has a second UV set, `Layers`: the face in U 0–1 and the right upper arm in U 1–2. `M_Raven_SkinLayers` reads `T_Raven_Paint_<style>`, `T_Raven_Scar_01`–`10`, `T_Raven_Heart` and `T_Raven_Arm`, and only the chosen maps are loaded. Without any of them she keeps the plain `M_Raven_Skin`. White eye turns on the clouded iris with the `WhiteEye` parameter of `M_Raven_Detail`. The make-up list starts at None, which is index 1: index 0 was baked into a retired skin.

The faces are the morphs `RavenFace01` to `RavenFace07` of `SK_Model_F`, carried over from the approved R1 to R7 shapes. A face changes only the shape: eyes, brows, lips, skin and light are the same on all eight, and `Gain` of the skin carries only the manual tones. In the Wardrobe they are European, Mediterranean, Asian, Latina, Polynesian, African, Slavic and Caribbean, in the order of the saved index. `T_Raven_Detail_Faces` is no longer used. The fields Eyes (7), Brows (7) and Hair (14) choose her colours, with the approved look at 0 and the values in `RavenTone`. They are saved as `RavenEyes`, `RavenBrows` and `RavenHair`. `M_Raven_Detail` tints the eyes and brows through `T_Raven_Detail_Tint` (shade, iris mask, brow mask, linear). Every material of a cut takes `Color`. The cuts are in `People/Street/Hair`, in her rest pose, so their pivot is only the head joint.

The [character record](EvelynMercer.json) reserves the identifier `EvelynMercer` for the [story](EvelynMercer.md). In the Wardrobe she appears as **Raven**. Raven is the only woman in the game. The default has black irises and eyebrows, with the hair, marks, tattoos and make-up turned off. Saved layer flags and legacy packets keep their previous meaning.

The Hair page cycles through No hair and the installed cuts. The Wardrobe key `RavenCut` and the existing network Cut field use stable indices 0–6 for Groom_Raven_Wolfcut, RavenBuzz, RavenSweep, RavenMullet, RavenKnot, RavenBoxer and RavenStubble. Each cut is a static mesh `Hair/SM_<id>` made from the strands of that cut: curved ribbons with painted strands, a painted scalp and three lighter versions for distance. Shaved areas are the scalp repeated at four heights, and RavenStubble is only the painted scalp with its follicles. HideHair controls visibility independently. Old profiles without the key retain the original Wolf cut when visible. Missing optional packages fall back to the Wolf cut. Run the Wardrobe with `-RavenShots=<isolated folder> -RavenCuts` to exercise selection, persistence, packet round trips and undo.

See the [ownership record](RavenRights.md). The server validates the look without her files. Without them a female profile appears as the Inmate, and the old data only changes on saving.

### Raven scars

Wardrobe > Marks offers None (the default) and ten mutually exclusive choices. Use the horizontal arrows or click a name. The order follows the approved [scar studies](../../Scars/SERIES.md) from Brow cut (01) to Jawline (10). White eye (03) also clouds the left iris.

The Wardrobe key RavenScar stores 0 through 10. Until the first save, retired Mark indices are ignored and the original HideScar flag determines None or White eye. On the wire White eye retains Mark=0 and HideScar=0. None uses Mark=0 and HideScar=1. The other nine options carry their number in Mark with HideScar=1, so a client without these options can hide the baked scar. The packet sizes and male choices stay unchanged. Add -RavenScars to the RavenShots probe to test the menu, eye, materials, undo, save and replication round trips.

The previous female bodies were deleted on 21 and 24 December 2026.

To check the switch, the face, the animation, the undo and the saving, use `-ShadyportWardrobe -RavenShots=<pasta de teste>` on the Menu map. Add -RavenModules to check the 32 combinations. This proof writes the profile only in the test folder.

The additional fields 21 to 25 indicate the removal of hair, heart, scar, make-up and the drawing on the right arm, in this order. The old profiles use zero in the five fields. The network keeps the 21 bytes in the original look and uses 26 bytes for variants. Both the server and the clients need this version to transmit variants.

### Raven body

Raven has one body mesh, `SK_Model_F`. The current Wardrobe has no Body page. Legacy RavenBody and network body indices resolve to zero without changing the face or other selections. The next Raven save writes zero for compatibility. Use -RavenForms with -RavenShots to check the retired page, packets, profile and male catalogue.

## Files only on this PC

The men derive from a licensed package and this repository is public, so Git ignores their FBX, PNG and `Content/Shadyport/People/Street/` files, Hush's included. Raven is the exception. Without the ignored files, matches show the Unreal mannequin and the Wardrobe warns that the characters are missing.

## Try it

Open `Tools/Shadyport.ps1 Live -Wardrobe`. The Wardrobe shows only these characters.

| Key | Action |
| --- | --- |
| Up / Down | Change section |
| Left / Right | Previous or next option |
| Z | Undo |
| Space | Animate |
| Esc | Exit |

Every choice is saved at once, and each character keeps its own look when you change to the other. There is no save button: to take something off, choose None or undo. The look is kept in `Saved/Street.ini` and is what you take into matches. Each player sends theirs to the server, which validates and distributes it. Bots use the three base characters: Inmate, Raven and Locksmith.

In matches, every body follows an invisible copy of `SK_Model_F`, Raven herself, which handles the poses, the impacts and the falls. For that reason, everyone has the same height and **the joints and axes of `SK_Model_F` must never change**. `Tools/Street/fit_model_f.py` puts a new export of her on them. It replaced the private `SK_Driver` on 24 December 2026, with the same joints. A player who has not chosen yet starts with her, and previews show her by default. In first person, `M_SkinView` shows only the arms.

## How it is assembled

- The men share one mesh, `SK_Street_M`, attached to the `SK_Mannequin` skeleton and with its own reference pose. Raven has her own mesh. The bodies are the morphs `Corpo_<id>` and the faces are `Cara_<id>`.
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

1. `blender -b --factory-startup --python-exit-code 1 -P Tools/Street/mouth.py -- <Rua>/fbx <saida>` calculates the shape of each mesh.
2. With `SHADYPORT_MOUTH=<saida>`, run `Tools/Street/add_mouth.py` in `UnrealEditor-Cmd` with `-run=pythonscript -EnablePlugins=GeometryScripting`. First close the game and the editor, which lock the meshes. `SHADYPORT_MOUTH_ONLY` accepts a name filter.
The matching is done by vertex order and fails if a position differs by more than 0.01 cm.

## Clothing fit

The [local modular clothing trial](../../../../Tools/Street/Clothing/HANDOFF.md) applies the aiming and fabric corrections to the male Humanoit and validates the jacket and the mask in Unreal. Run it with `python Tools/Street/Clothing/fit_stage.py` from the root. It uses the local subfolder `fbx/Clothing/`, separate from the body import and from the playable catalogue.

### Raven faces and skin

Faces 1 to 7 are morphs of `SK_Model_F`. It uses SK_Mannequin and is also the skeleton of the matches.

Wardrobe portrait framing uses a longer lens and softer studio lighting. Match camera settings are independent.

Wardrobe → Raven → Face offers the eight faces. The arrows cycle them. The skin swatches on Face set the same manual tone on the head and body. The first skin restores her own complexion. Changing face preserves a manual choice. The neutral face remains the default.

RavenFace and RavenSkin in the Wardrobe section default to zero on old profiles. The existing network fields Face and Skin carry 0–7 and 0–6 for Raven. The server validates both without her files.

Use -RavenFaces with -RavenShots to exercise the seven faces, six manual tones and original complexions, profile reload, packet round trips, undo and face morphs. For a Development match test use -StreetHero=1 -StreetFace=5 -StreetSkin=4.


### Wardrobe comparison

Run the Development Wardrobe probe with `-RavenShots=<isolated folder> -RavenCost` at 1280 × 720, with real time, VSync off. Modes 0–3 show Inmate, clean Raven, R5 with Hood, White eye and both tattoos, then the same look with Groom_Raven_Wolfcut. Each 300-frame block discards 120 warm-up frames, samples 160 wall-clock frame intervals and captures a screenshot after sampling. Repeat in reverse order. Check the RAVEN_COST markers and screenshots. LOD0 triangle counts cover the main mesh only. This is a foreground character comparison, not a match or multiplayer benchmark.
