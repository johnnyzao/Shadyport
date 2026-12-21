# Duffel · shoulder-strap travel bag

It is the backpack of the game, in the five tiers: Common, Uncommon, Rare, Epic and Legendary (`Bica` to `Calafate`, ids 1 to 5). Each tier keeps the price, the space and the shortcuts it already had. The 3D model is the same in all of them and only the colour of the card changes. The five old backpacks left the project and are in the Git history.

## Source

`Original.glb` is the file delivered by the player, generated in Tripo («black duffel bag 3d model», 23 528 triangles, one material, 4096 maps). SHA-256 `67aad5985157d06f2acfbce3574ccc2d8a269ac26220e3aeb1c8a5e05fadb533`.

## What was wrong and what changed

| Defect of the original | Correction |
| --- | --- |
| Missing triangles, seen as black tears | 81 gaps closed in the body of the bag |
| Lilac piping and metallic shine on the fabric | Clean colour and roughness. The metal became a material of its own |
| Floating pad and strap that did not fit a body | Strap redone, with one shape for each of the ten street bodies |
| A single material and a single piece | Fabric, webbing and metal separated. Pieces of the bag separated in the `.blend` |
| The body is patches with gaps next to the zips and at the ends. You could see through the bag | A lining (`Lining`) with the same fabric sits 4 mm inside, only behind the gaps. The handles open at the back got a back. In 1.08 million rays, those that go through dropped from 712 to 93. The fabric is visible from both sides in Unreal, for the remaining slits and the LODs |

## Pieces

| Piece | Parent piece | Movement | Material | Contact |
| --- | --- | --- | --- | --- |
| `SM_Duffel` (body, zips, handles and rings) | `spine_04` | Fixed to the back | `M_Duffel`, `M_Duffel_Metal` | Back, with 6 mm of clearance at rest |
| `SK_Duffel_Strap_M` (webbing, pad, carabiners and slider) | Follows the pose of `SK_Driver` | Weights of the skin underneath, with the ends attached to `spine_04` | `M_Duffel_Webbing`, `M_Duffel_Metal` | Left shoulder, chest and right side |
| `SM_Duffel_Display` | None | Still | All three | Shop and bag set down |

- The bag is 48 cm on men. Raven has a smaller one, with her own private strap `SK_Fit12Strap`. At 53 cm, the arms entered up to 4.4 cm into the corners when running and reloading.
- Triangles in LOD0: bag 10 878, of which 2 724 are the lining, strap 1 992. The bag has four LODs and box collision. The strap has only one, because the reduced version appeared near the camera, all jagged.
- In Unreal everything is in `Content/Shadyport/Equipment/Duffel`. The strap materials need the `MorphTargets` permission. Without it, the game shows the grey default material.
- Textures of 2048 on the bag and of 512 on the webbing.

## Rebuild

```powershell
# 1. Corpos de rua (licenciados, ficam só em output/)
$env:DUFFEL_OUT="output/duffel-1219/bodies"; UnrealEditor-Cmd Shadyport.uproject -run=pythonscript -script=Tools/Atelier/DuffelBodies.py -NullRHI
# 2. Texturas, malhas e ícone
python -I Tools/Atelier/DuffelTextures.py
blender -b --factory-startup --python-exit-code 1 -P Tools/Atelier/Duffel.py -- output/duffel-1219/bodies
# 3. Importar (precisa de -RenderOffscreen, sem -run nem -NullRHI)
UnrealEditor-Cmd Shadyport.uproject -ExecutePythonScript=Tools/Atelier/DuffelImport.py -RenderOffscreen
```

`Duffel.json` stores the distance from the back on each body. If it changes, copy the values to the tables `Men` and `Women` of `ShadyportWearPack.cpp`. If the bones of the strap change, first delete the imported `SK_Duffel_Strap_*`.

## Icon and names

- The inventory uses the 2D drawing supplied by the player, `Icon2D/concept.png`. `Icon2D/build_icon.py` cuts it out and `Tools/import_duffel_picture.py` imports it as `T_Duffel_Icon2D`. Approved on 19 December 2026.
- The `K` menu and the shop show `T_Duffel_<raridade>` (0, 1, 2, 3 and 5), the same drawing over the colour of the tier, like the pouch cards.
- The name is **Duffel bag** in all of them and the description states the rarity. The search also finds it by "backpack" or by the rarity, and in Portuguese by "mochila" or "saco".

## Tests

19 December 2026, in the TestZone, with `-CarryLayers -LocomotionGASP`, the Breaker and 1332 frames per body. `Tests/duffel.py` measures the mesh that the engine draws. The contact limit is 1.2 cm.

| Body | Strap in the torso | Bag in the arm | Bag in the torso or the leg | Maximum clearance from the back |
| --- | --- | --- | --- | --- |
| M athletic / slim / lean / bulky / heavy | 1.2 / 0.5 / 1.1 / 1.2 / 0.6 cm | 0.4 / 0.7 / 0.1 / 0.3 / 0 cm | up to 0.1 cm | 0.6 cm |

- The negative control, with the bag 4 cm into the back, fails as it should.
- Two clients in the Bay: the observer sees the bag and the strap in the five tiers (`Tests/backpacks.py --development`), already without the old backpacks in the project.

### Known limits

- **Sideways slide while aiming:** the thigh folds behind the torso and enters the bag, up to 9 cm, for a fraction of a second.
- To be measured: FPS, other weapons, vehicle occupants, fall and knockdown.
