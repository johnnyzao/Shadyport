# Street characters

Human characters of the game, with body, face, hair, beard, make-up, marks and tattoos to choose. They were made in Humanoit from the MetaHuman base.

## Evelyn “Raven” Mercer

The [character record](EvelynMercer.json) reserves the identifier `EvelynMercer` for the story. In the Wardrobe she appears as **Raven**. Raven is the only woman in the game. She keeps the original look by default, with the scar, the heart tattoo, the asymmetric eyes and the stiff silver hair of Fit 12. In the Wardrobe you can remove or restore the hair, the heart, the tattoo on the right arm, the scar and the make-up. The vertical arrows change section and the horizontal ones toggle the state. The face view lets you inspect the result. The white left eye goes with the scar. Without the scar, the left iris uses the blue of the right one. The original skin stays active with the four skin layers on. The arm uses M_RavenArmLayers when the tattoo is removed. Without the private material M_RavenLayers only the hair control appears. The match equipment stays separate.

In the Unreal Editor in Development, the private mount uses `~/Humanoit/PrivateAssets/Raven-Fit10-Blender/Fit12/Unreal/FitLab/Content`. The local portrait is `EvelynMercer.png` next to the Content folder. Do not distribute these files. Each client with the base installed interprets the female field of the profile and of the network as Raven, including in old female looks and in bots. The server still validates the existing format. Without the private base, and in every packaged game, a female profile appears as the Inmate, because Raven's licence does not allow her to be cooked or distributed. The old data only changes on saving. The switch `-NoRaven` starts the editor without her, to test that case.

The previous female body, with her cuts, skins and clothing, was deleted on 2026-12-21. Two files with the old female suffix stay because Raven uses them: `SK_Duffel_Strap_F_Skeleton`, the skeleton of her bag strap, and `fbx/Clothing/Fdriver.json`, which drives the folds of her jacket. The private files still point to material paths from before the English rename. The `[CoreRedirects]` in `Config/DefaultEngine.ini` lead them to the current ones. Do not remove those lines.

To check the switch, the face, the animation, the undo and the saving, use `-ShadyportWardrobe -RavenShots=<pasta de teste>` on the Menu map. Add -RavenModules to check the 32 combinations. This proof writes the profile only in the test folder.

The additional fields 21 to 25 indicate the removal of hair, heart, scar, make-up and the drawing on the right arm, in this order. The old profiles use zero in the five fields. The network keeps the 21 bytes in the original look and uses 26 bytes for variants. Both the server and the clients need this version to transmit variants.

### Raven body types

In Wardrobe → Raven → Body, use the arrows or click Slim, Lean, Athletic or Bulky. Slim uses the original Fit12. The other three use private morphs on copies of the body, jacket and bag strap. Height and the driver skeleton stay unchanged. These variants share the original skin detail. The male catalogue is independent.

The Wardrobe reads the RavenBody key in the Wardrobe section of Street.ini, defaulting to zero for older profiles. Network field 1 carries 0–3 for Raven. The server validates the range without loading FitLab. Clients with the original Fit12 but without the full set of variants display Slim.

For a rebuild run Tools/Street/raven_forms.py in UnrealEditor-Cmd with GeometryScripting and FitLab enabled on a fresh private staging copy of the original plugin. Keep the six *_Forms assets together in the private mount, outside Git and packaged builds. Add -RavenForms to the RavenShots test above to check cycling, undo, profile reload, packet round trips and matching jacket weights.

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
