# PX9S (internal id `PX9S`, Compact, Model==1) · delivery of study 01 · 18-12-2026

State: **integrated in the game on 19-12-2026 with the original Tripo mesh (HD, Nanite)** and **approved by the player on the same day**. What is in the game is the section «Integration in the game», at the end. The earlier sections describe the study with the light version.
Preview: `.runtime/previews/shadyport-px9s-01/index.html` (desktop Chrome). The grip trial opens with `?ensaio=pegas`.

## Files

| File | What |
| --- | --- |
| `PX9S_Tripo_Original.glb` | Tripo Image-to-3D (hd v3.1, PBR), about 970k faces, meshopt. Task `01a2887d-bafa-72bd-992b-0226f152841d`. |
| `PX9S_Tripo_LowPoly.glb` | Tripo Smart Low Poly, 13 990 faces, meshopt. Task `01a28880-06f8-7a88-9e66-ef39c8537f97`. |
| `finish_PX9S.py` | Finish in Blender 4.5: scale, orientation, parts, holes, roughness, pivot and export. |
| `PX9S.blend` | Editable file. |
| `SM_PX9S.glb` | Final export with the 4 parts and embedded JPEG textures (1.6 MB). |
| `SM_PX9S.fbx` | Export for Unreal (barrel at +X). **It only embeds the base colour**: connect the normal and the ORM by hand. |
| `T_PX9S_BaseColor.png`, `T_PX9S_Normal.png`, `T_PX9S_ORM.png` | 2K textures. The ORM has G = roughness and B = metal. |
| `PX9S_Parts.png` | Exploded view of the parts. |
| `Audio/` | ElevenLabs takes, prompts, provisional syntheses and the proposal generator (see `Audio/PROMPTS.md`). |

The Tripo GLBs come with `EXT_meshopt_compression`, which Blender 4.5 cannot read. To decode them, use gltf-transform with the MeshoptDecoder (`@gltf-transform/core`, `extensions` and `meshoptimizer`), reading and writing the document. Then run:
`blender -b --factory-startup -P Assets/Equipment/Weapons/PX9S/finish_PX9S.py -- <low descodificado> <saída>`

## Faces, scale and convention

- **16 032 triangles**, within the budget of 8k to 20k. Per part: `SM_PX9S_Body` 8 070, `SM_PX9S_Slide` 4 780, `SM_PX9S_Suppressor` 2 156 and `SM_PX9S_Mag` 1 026 (the magazine base).
- The real scale is 0.37191 over Tripo. Measurements: **37.0 × 17.4 × 4.6 cm** (PX9S: 44.2 × 21.9 × 5.5). The grip is 6.2 cm deep and 3.6 wide (PX9S: 5.5 × 5.2). The slide is 4.0 cm wide and the suppressor Ø 3.6.
- The convention is that of PX9S.glb and the MK4A. In the GLB/Blender the barrel points to −X, with Z up and measurements in metres. In Unreal (FBX with 180° in Z, `axis_forward='-Y'`, `axis_up='Z'`, as in `Tools/export_shipyard.py`) the barrel points to +X, in cm.
- The Tripo roughness had areas at 0, which gave a mirror. It was remapped with a floor of 0.28 on the metal and 0.45 on the polymer: p5 went from 0 to 0.40 and the average from 0.33 to 0.51.

Boxes in Unreal (cm, relative to the pivot):

| Part | X | Y | Z |
| --- | --- | --- | --- |
| Body | −2.66..19.8 | −2.54..1.96 | −6.8..7.54 |
| Slide | −2.51..18.8 | ±2.03 | 4.7..8.95 |
| Suppressor | 19.8..34.46 | ±2.03 | 4.45..8.3 |
| Mag (base) | −2.66..4.02 | ±1.82 | −8.55..−6.8 |

## Pivot, grips and offsets

- **The pivot is the palm, the equivalent of the `HandGrip_R` socket.** In the reference frame of the centred box of the PX9S it is at (−15.9, 0, −0.2) cm.
- It was chosen in the grip trial: starting from the point equivalent to the PX9S one, (−13.9, 0, −2.7), the **weapon goes 2 cm forward and 2.5 cm down** in relation to the hand. On the model, the palm is therefore 2 cm further back and 2.5 cm further up. Pitch {0, −5, −9.4°} × dx {0..2.5} × dz {−2.5..0} were tested. Aligning the grip angle (−9.4°) does not improve it (1.20–1.21 cm), so the pitch stays at 0.
- **Proposed `Designs[1].Centre`: (15.9, 0, 0.2)**, instead of {15, 0, 3}. It is the vector from the palm to the centre of the box, keeping the PX9S convention (model pivot at the centre of the box and `ModelGrip` with `Grip=FRotator(.97,2.88,-8.1)`, `Rest=FRotator(0,0,-1)`). If the mesh is imported with the pivot in the palm, as it is in the file, the Centre becomes (0,0,0). Choose one of the two options, not both.
- **Sight line:** the sights are 8.94 cm above the palm (PX9S: 12.52), that is **3.6 cm lower**. The barrel axis is at 6.36 cm (PX9S: 9.85). The compact aim `Centre` of the Rig (`FVector(0,.53,3.10)`, in `ShadyportRig.cpp`) and the PX9S `ViewHandling` (`{ .7f, 1.8f, 2.5f, 11.f, 7.f, 1.4f, 3.2f }`) have to make up for about 3.6 cm in Z so that the sight stays aligned. **Validate in Unreal.**
- **Draw:** it stays the same, unchanged.
- **Reload, parts:** the PX9S base (Mag) is about **4.7 cm in front** of the PX9S one (X −22..−16 in the `ShadyportReloadBake.cpp` island), at the same height. The reload bake has to use the PX9S box: in the palm reference frame, X −2.66..4.02 and Z −8.55..−6.8.
- **Reload, left hand:** from t ≥ 0.5 s, move the left hand target **+2 cm forward and −1 cm sideways** (item axes: x forward, y sideways, z up). Without this correction, the fingers go 1.89 cm into the front of the grip on 14 frames (0.533, 0.55 and 0.867–1.05 s). With it, the maximum is 0.78 cm, on 0 of 34 frames.
- **Slide:** it is its own part (`SM_PX9S_Slide`). In the preview it moves back 2.4 cm on the shot. The PX9S only moved the base.

## Grip and anatomy trial (preview, `?ensaio=pegas`)

The trial runs 95 frames of the UE 5.9 capture of the pistol (Gesture 11: aim, low, draw and reload). It measures 5 222 skin vertices of the Thief's hands, with the skinning applied, against the visible mesh of the weapon. The tolerance is 1.2 cm.

| Configuration | Right hand (max.) | Left hand (max.) | Palm contact <0.5 cm |
| --- | --- | --- | --- |
| Current PX9S (approved) | 1.51 cm | 1.32 cm | 346 |
| PX9S with the PX9S point | 1.62 cm | 1.56 cm | 251 |
| **Final PX9S (pivot above)** | **1.19 cm on every frame** | 0.78 cm with the left hand correction (1.89 without it) | 325 (94 % of the PX9S) |

- `anatomia.js` (knockdown study), on the same poses: **no collisions of the body with itself above 1.2 cm**. It reports the **spine rotation at 52.6°**, above the ±40° limit. It comes from the PX9S pistol capture, which the PX9S reuses unchanged; it is not from the PX9S. It has to be reviewed in Animation before integrating.
- Limits: the body is the Thief's, not the competitive Lean/Slim. The left hand correction is a rigid offset that approximates an IK, not a true IK. `anatomia.js` measures the body, not the prop. Confirm in Unreal.

## Contact marks

| Gesture | Marks |
| --- | --- |
| Shot | Attack at 0–10 ms, damping at 20–40 ms, **bolt at ~50 ms** in both takes. Synchronise the slide recoil with the 50 ms. |
| Empty shot | Hammer click at 45 ms (provisional synthesis). |
| Reload | Direto 06 `02-brasa.wav`: 208 and 667 ms (frames 5 and 16 at 24 fps), 1.06 s. In the capture, the magazine seats near 0.78 s, ~110 ms after the 667 ms mark. It is a discrepancy that already existed on the PX9S and has not been corrected yet. |

## Sounds

**Approved by the player (18-12-2026): Direto for every gesture.** Final files in `Audio/Approved/` (WAV PCM 16 bit, mono, 48 kHz), equal sample by sample to those heard in the preview:

| File | Origin | Samples | SHA-256 (16) |
| --- | --- | --- | --- |
| `PX9S_Shot.wav` | ElevenLabs take B, tail faded out 95–200 ms, peak −3 dBFS, −17.9 LUFS | 9 600 (200 ms) | `b2b171807ace3721` |
| `PX9S_ShotEmpty.wav` | Direto synthesis (hammer click at 45 ms), peak −6 dBFS | 10 560 (220 ms) | `e4e0bf2647dca4a3` |
| `PX9S_Reload.wav` | Direto 06 `02-brasa.wav`, original bytes (marks 208/667 ms) | 50 880 (1.06 s) | equal to Direto 06 |

When importing, check again the sample by sample match with these WAVs. The approved empty shot is the synthesis, and not an ElevenLabs take.

- **Shot:** 2 ElevenLabs takes (`Audio/PX9S_Shot_EL_A.wav` and `_B.wav`, WAV PCM 16 bit, mono, 48 kHz). The original MP3s, the prompts and the ids are in `Audio/PROMPTS.md`. The preview has five proposals: Direto (dry B), Cinema (A with reflections), Polpa, Trinco and Camurça. The current PX9S (Estalo `shot1_0`) stays apart as a reference, and the preview has matching to −23 LUFS.
- **Empty shot: provisional (synthesis).** The ElevenLabs take is still to be generated; the prompt is ready.
- **Reload:** Direto 06, no change.
- **Impacts** in the preview: Estalo (surfaces) and Polpa (Head and Body), from the approved bank. Protection, Stone, Unknown, Sheet metal, Window, Tyre and Headlight are approximations.
- Chosen proposal: **Direto** (see above). It can be integrated.

## Risks and pending items

1. Sights 3.6 cm and barrel 3.5 cm lower, in relation to the palm, than on the PX9S: correct the aim in the Rig/ViewHandling and validate in Unreal.
2. Reload: redirect the base (+4.7 cm) and the left hand (+2, −1 cm from 0.5 s) in the reload bake.
3. The spine rotation at 52.6° comes from the PX9S capture, and not from the PX9S.
4. The PX9S grip is ~9.4° more vertical than the PX9S one. The shared `GripFingers` (`ShadyportBodyMesh.cpp`) suit both, but it is worth looking at the fingers up close in Unreal.
5. The FBX only embeds the base colour. Connect `T_PX9S_Normal` and `T_PX9S_ORM` when importing.
6. The approved empty shot is synthetic (the player's choice). The bolt of the shot lands at ~50 ms, and the slide recoil has to coincide.
7. Web trial with the Thief's body and a rigid offset: validate on Lean/Slim, in first and third person.
8. Registration in the Admin menu: the PX9S takes the id `PX9S`, so it already appears once the model is replaced. Update the visible name and the PT-PT translation, if applicable.

## Integration in the game · original HD mesh · 19-12-2026

**State: in the game and approved by the player on 19-12-2026.** The player asked for the M4 route: «segue o que fizemos com a m4! Ficheiro original dentro». It replaces the light version of 16 032 triangles.

**Steps to redo it**
1. Decode `PX9S_Tripo_Original.glb` (`npx -y @gltf-transform/cli@4 copy <entrada> <saída>`).
2. `blender -b --factory-startup -P finish_PX9S_hd.py -- <descodificado>` → `HD/PX9S.blend` and `Unreal_HD/` (three FBX files and 2K textures `T_PX9S_HD_*`, as they come from Tripo).
3. `import_PX9S.py` by commandlet → `Content/Shadyport/Equipment/Weapons/PX9S/`, with Nanite on the three meshes and the two sounds in inline PCM.

**Parts:** body with 919 274 triangles (slide and suppressor included) and magazine base with 54 166. The mesh was not reduced. Only the base is separate, because it is the only part the game moves. Both cuts have a cap. The slide does not move back on the shot, as on the PX9S.

**Code**

| File | Value |
| --- | --- |
| `ShadyportShipyard.h` | Slot 1: Centre {0,0,0} (pivot in the palm), Tag {6,-2.5,5}, mesh, shot at gain 1 and PX9S empty shot. Finish «Blackened steel» / «Aço enegrecido». |
| `ShadyportShipyard.h`, `BodyGrip` | The weapon is offset (0.8; -0.4; 1.6) cm in the hand, measured on the street body. Without this the fingers went into the grip. |
| `ShadyportAccessories.cpp` | `Layout[1]` {7,1.6,-9,6.4,.31,1.25}: optic on the slide between the sights, magazine at the bottom of the grip and muzzle at the tip of the suppressor. |
| `ShadyportReloadBake.cpp` | Island of the base {-3,5,-9,-6.7,8}. |
| `ShadyportReloadView.cpp` | Body of the magazine tilted -12° (the angle of the PX9S grip) and centred in it. |

The shot plays at gain 1: the 50 ms peak is at -12.4 dBFS, between the MK4A (-13.9 already with gain) and the previous PX9S (-10.7). The draw did not change. First person was removed from the game, so the aim compensation in this document no longer applies.

**Validation, without opening a game window**
- `PX9S_IMPORT PASS`: Nanite on the three meshes and PCM equal to the approved WAVs (±1 step). `Tools/Shadyport.ps1 Build` with no errors and `Tests/languages.py` with 0 problems.
- `Walkthrough ViewTest -Render`: PASS, with the weapon in the hand in third person. `-ShadyportPoseMotionTest`: PASS.
- Skin against the mesh (1606 frames, 11 actions, both shoulders, street body with Mochila05). The criterion of `Tests/skin.py` was used, with the distance calculated by a BVH tree:

| Holding hand | Before the adjustment | After |
| --- | --- | --- |
| Aim | 1.8 cm, 32 vertices above 1.2 cm | 1.3 cm, 2 vertices |
| Carry | 1.9 cm, 70 vertices | 1.6 cm, 12 vertices |
| Reload | 2.0 cm, 111 vertices | 1.9 cm, 70 vertices |

**Outside the limit**
- Carry and reload are still above 1.2 cm. The fingers need to be tuned per weapon.
- In the up carry the fingers are open around the grip. The MK4A shows the same, because the pose is shared.
- `Tests/amplitudes.py` fails on the wrists, ankles, hips and shoulders. It comes from the pistol and body poses, which the integration did not change.
- The collisions of the body with itself and with Mochila05 (up to 8.6 cm when aiming) also come from the poses.

**To be checked**
- Sound, reload and empty shot, seen and heard in the game by the player.
- Mounted attachments: the positions were only seen in Blender.
- Network with two clients, FPS, and the Lean and Slim bodies.
- Windows package: it only shows the new PX9S after being rebuilt.
