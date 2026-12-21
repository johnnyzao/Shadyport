# HD medical items · Medkit, Syringe and Pills

Integration of 20/12/2026 of the three approved PBR studies. The Medkit is the `MedicKit` (id 17) and the Syringe is the `Syringe` (id 20). The Pills are the new item `ShadyportTrade::Pills` (id 21), added at the end of the list so as not to touch the bits of the saved profiles. The player chose this option in the conversation.

## Sources

| Item | Concept (Nano Banana) | Blender PBR model | Source study |
| --- | --- | --- | --- |
| Medkit | `Fontes/MedicKit/kit.png` | `Fontes/MedicKit/kit-pbr.glb`, `kit.blend` | `output/med-pbr` |
| Pills | `Fontes/Pills/pills.png` | `Fontes/Pills/pills-pbr.glb`, `pills.blend` | `output/med-pbr` |
| Syringe | `Fontes/Syringe/syringe.png` | `Fontes/Syringe/syringe-pbr.glb`, `syringe.blend` | `output/syringe-pbr` |

I used only the final `-pbr` versions, never the Before models (`-blender`, `bob`). The copies keep the bytes. SHA-256: kit `98e8204f…441806`, pills `5cc7c12e…ce6159`, syringe `43767a70…67cedd`. The recipes (`kit.json`, `pills.json`, `steel.json`), the painting scripts and the READMEs of the studies go with each source. VibeTextureDesigner 0.1.0 MIT, revision `cd2ed2f5`. Blender 4.5.15. There was no Tripo and no credits.

## Parts, pivots and limits

| Unreal mesh | Use | Reference frame | Triangles | Nanite |
| --- | --- | --- | ---: | --- |
| `MedicKit/SM_MedicKit_Kit` | Box in gesture B (Costelas) | The same as before. The hinge of `SM_MedicKit_Lid` at (0, −9.5, 2.5) cm, X axis | 57 520 | Yes |
| `MedicKit/SM_MedicKit_Lid` | Hinged lid | Pivot on the hinge axis. The lid extends towards +Y | 26 036 | Yes |
| `MedicKit/SM_MedicKit_Closed` | Closed kit in the hand (gesture A) | Frame of the box, with `UBX` collision | 83 556 | Yes |
| `Pills/SM_Pills` | Bottle in the hand | Centre of the box, +Z up, 87 mm | 88 236 | Yes |
| `Syringe/SM_Syringe` | Whole syringe (gesture A) | Centre of the assembled syringe, +X towards the needle, 136 mm | 31 106 | No (glass) |
| `Syringe/SM_SyringeBarrel` | Fixed body (GASP gesture) | Same pivot as the assembled one | 17 496 | No |
| `Syringe/SM_SyringePlunger` | Moving plunger, +X when injecting | Same pivot as the assembled one | 13 610 | No |

- **Kit**: uniform scale of 0.8 to keep the 26 cm span of the previous kit and the radius of the lid animated by `MedicKit.bin`. The parts above the hinge axis open with the lid. The two front guards cross the joint and were cut by the hinge plane, with caps on the cuts, so the upper half goes with the lid. The hinges stay on the box. Limit: in the new kit the handle is at the front, on the side opposite the hinge. In the previous one it was at the side top (+X). The left-hand contacts of gesture B were recorded for the old handle and have to be reviewed in the animation.
- **Syringe**: the reference frame is that of `Tools/Atelier/SyringePartes.py`. The plunger carries the rod, the rubber stopper, the nitrile rings, the upper collar, the knurling and the thumb rest with the cross. The body carries the glass, the serum, the bubbles, the graduations, the lower collar, the flange and the needle. The glass, the amber serum and the air of the bubbles are separate translucent materials (`M_Syringe_Glass`, `_Amber`, `_Air`) with per-pixel lighting. The opaque ones are metals with their own maps or constants. Limit: the 1.1 cm advance of the plunger in the GASP gesture makes the stopper enter the serum, which does not shrink.
- **Pills**: the label keeps the curved 0.16 mm sheet with the raised corner. The amber is opaque, as in the study.

Materials: Base Color in sRGB and OpenGL normal from the study with the green inverted only once in Unreal (DirectX). The RM is linear, with G for roughness and B for metallic, connected without remapping. The kit and the Pills use 2048 px atlases and the syringe 1024 px maps. The opaque ones are all `BLEND_OPAQUE`.

## Icons

`../Weapons/Icons2D/build_weapon_cards.py` reuses the Sombra pipeline of the ammunition. It writes transparent cutouts (inventory and hotbar, `T_Field_17/20/21`) and neutral Sombra cards (K menu and shop, `T_Supply_<Item>_Card`). The concept of the kit was painted on a light floor with a contact shadow: the floor connected to the edge becomes #18181B before the cutout. No numbers in the images.

## Game

- **Pills**: Uncommon rarity (1), 1×1, stack of 5, 150 cr in the legal shop and 105 cr on the black market. They are used in 2 s with the Eat gesture and give +25 HP. They cannot be used at full health. They go into shortcut 6 with the other healing items and into the field lockers and crates, in place of one can of Sardines in each list. Provisional sound: it reuses the approved Sardines mix until there is an approved take of its own. The Bahia heists (`Gameplay/Heists/`) were not changed because they belonged to another session with uncommitted work.
- **Medkit and Syringe**: gameplay, prices, rarities, times and clips unchanged. Only the meshes and the icons change.

## Painkillers · Lançado gesture

The player chose proposal 5 of the preview `.runtime/previews/shadyport-painkillers-01` on 21 December 2026. The thumb opens the cap, a flick of the wrist tosses the pill and the mouth catches it. It uses only the right hand and fits in the 2 s of the use, with stowing and drawing the weapon. A shot brings the weapon back at once and the use continues, as in the repair and the cocaine.

- `Sources/Painkillers/open.py` generates `pills-open.glb` from the approved `pills-pbr.glb`, which stays intact. `export_pills.py` and `import_pills.py` create `SM_Pills_Bottle`, `SM_Pills_Cap` and `SM_Pills_Pill`. `SM_Pills` still serves the other uses.
- `node Tools/Atelier/BakeGestures.cjs` writes `Assets/Characters/Motion/PillsToss.bin`, which the [converter](../../Characters/Motion/README.md) passes to the game. With `--check` it confirms that it is up to date.
- `ShadyportMedkit::PillProps` places the bottle and the cap in the hand and calculates the arc of the pill to the mouth of the body in game. `Shadyport.PillScale` changes only the size of the pill in flight.
- The mouth opens slightly before catching the pill and closes right after, with the `Mouth` morph of the heads ([how to create it](../../Characters/Models/Street/README.md#abrir-a-boca)). A mesh without that morph does the gesture with the mouth closed.
- `python Tests/plate_gesture.py <pasta> --gesture pills --face` films the face up close at 60 fps.
- The sound is still the provisional one.

## Reproduce

From the root:

```powershell
blender -b --factory-startup --python-exit-code 1 -P Assets/Equipment/Medical/finish_hd.py -- output/medicos-hd
python Assets/Equipment/Medical/Icons2D/build_cards.py
$engine = (Get-ItemProperty 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.9').InstalledDirectory
$root = (Get-Location).Path
python Tools/RunTest.py -n 1 -- "$engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$root\Shadyport.uproject" -run=pythonscript "-script=$root\Assets\Equipment\Medical\import_hd.py" -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics "-abslog=$root\output\medicos-hd\unreal.log"
```

To only check the saved assets, add `-MedicalVerify` to the last line.

## Checks

2026-12-20, Unreal 5.9 Development:

- Shared build of the batch through Bulk: `Result: Succeeded`. Three earlier attempts failed for reasons unrelated to this work (DLL locked by an open Unreal, hot reload file locked, error in `ShadyportFitting.cpp` from another session).
- `import_hd.py`: the 7 meshes passed the comparison of bounds with the manifest (0.05 cm) and of materials per slot. The icons were reimported with `-MedicalPictures` when no Unreal was open, because an open game locks `T_Field_*`.
- `Tests/medkit.py --mode A` and `--mode B`: PASS, with the 9 phases captured.
- Pills (id 21, 2 s) and Syringe (id 20, 4 s) passed with `-PoseSupply` in `ShadyportPoseMotionTest`: 9 phases captured and meshes loaded in the game. The camera is behind the shoulder and the body covers the hand, so the captures do not show the object up close. The hand still needs to be reviewed in game or with a front camera.
- `python Tests/languages.py`: PASS with 0 problems. `Tests/check.ps1`: C++ rules OK.
- `Tests/journey_rules.py` is blocked because `Gameplay/Modes/Home/ShadyportStorage.h` is missing, work of another session.
