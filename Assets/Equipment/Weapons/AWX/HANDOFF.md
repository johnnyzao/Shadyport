# AWX · study 01 · delivery for integration

Status: **in the game and approved by the player on 19-12-2026**. See [Integration in the game](#integração-no-jogo--malha-original-hd--19-12-2026), at the end. The sound is approved (Direto). The sections up to there describe the light version of 18-12-2026, with the bolt on the left, and stay as a record.
Replaces the model of the AWX (internal id `AWX`, `Shipyard::Designs[3]`, precision) with the scoped bolt-action sniper of the concept `output/concepts/icon_awp.jpg`.
Preview with actions: `.runtime/previews/shadyport-awx-01/index.html`. Opens with a double click (`file://`) in desktop Chrome: the model and the sounds are embedded in `offline/*.js` and the code in `AWX.bundle.js`. The source is `AWX.js`, bundled with esbuild (`--bundle --format=iife --alias:three=./three.module.min.js`).

## Files

| File | Content |
| --- | --- |
| `Tripo/AWX_Tripo_Original.glb` | Image-to-3D HD v3.1 with PBR (task `01a2887e-c8ec-71b8-98cb-ff61a1780920`). It uses EXT_meshopt, so Blender 4.5 cannot read it |
| `Tripo/AWX_Tripo_LowPoly18k.glb` / `.fbx` | Smart Low Poly with 17 398 triangles and 2048 textures (model `01a28881-bc7f-768d-b63a-1ab9cd9825c1`). The FBX was the source of the finish |
| `AWX.blend` | Editable with the objects `AWX_Body`, `AWX_Magazine` and `AWX_Bolt`. The textures are in `Textures/` with relative paths |
| `AWX.glb` | Three nodes with their own pivots, used by the preview |
| `AWX.fbx` | Single mesh with the origin at the grip |
| `AWX_Parts.fbx` | Three separate objects (body, magazine and bolt) |
| **`AWX_ShipyardFrame.fbx`** | **Single mesh in the AWX reference frame, translated (−22, 0, −6) cm. The `Centre {22,0,6}` stays valid. I recommend importing this one** |
| `Textures/T_AWX_*.png` | Basecolor, Normal, Roughness (remapped) and Metallic, all at 2048 |
| `AWX_Spec.json` | All the measurements below, in machine-readable format |
| `Audio/` | ElevenLabs shot (takes A and B, original MP3 and 48 kHz WAV) and `AWX_Shot_EL.txt` with the prompt and the credits. Also includes `sound_bench.py`, the recipe of the preview bench |
| `Anatomy.md` + `Anatomy/` | Report and reproducible bench for the anatomy and the collisions (the GLB files are not included; see `Anatomy/README.txt`) |
| `Audio/Approved/` | Approved Direto WAV files for the four gestures |

## Geometry

- **Triangles:** 18 372 in total, within the weapon budget of 8k to 20k. The body has 17 118, the magazine 818 and the bolt 436.
- **Scale:** 118 cm of real length, against 111 cm for the old AWX, after applying the factor 1.1823 to the Tripo output. The limits, in the grip reference frame, go from [−32.8, −5.81, −8.89] to [85.2, 7.52, 20.89] cm.
- **Orientation:** the front is at +X. In Blender, Y points to the left of the weapon and Z up. In Unreal the mesh is at (X, −Y, Z), because the FBX comes out with `axis_forward='-Y'`, `axis_up='Z'`, as in `Tools/export_shipyard.py`.
- **Pivot:** it is at the `HandGrip_R` point of the grip, 3.9 cm behind the face of the trigger (in the old one it was 3.65 cm). In `AWX_ShipyardFrame.fbx` the pivot is that of the AWX, so the `Centre {22,0,6}`, the `Tag`, the `Layout[3]` of the accessories and the `Pins[3]` keep their meaning.
- **Materials:**
  - `M_AWX_Body` uses the Tripo textures, with the roughness remapped by mask: the green is between 0.62 and 0.80, the metal between 0.32 and 0.50 and the rest between 0.55 and 0.85.
  - `M_AWX_Lens` covers 131 faces of the lens, with an almost black base, roughness 0.05 and clear coat 1.
  - `M_AWX_Steel` (metal 1, roughness 0.38) covers the bolt and the caps of the magazine cut.
- **Clean-up:** 143 duplicate vertices were merged with a tolerance of 0.2 mm. There were no loose islands with fewer than 12 faces.

## Grips and offsets, in the grip reference frame in cm (in Unreal, invert Y)

| Point | AWX | Old AWX | Δ |
| --- | --- | --- | --- |
| Scope axis (Z) | 15.70 (Y −0.02, tube radius 1.96) | 13.55 | **+2.15** |
| Eyepiece, rear (X) | −3.94 | 0.10 | **−4.04** (closer to the eye) |
| Objective, front (X) | 37.63 | — | — |
| Muzzle | X 85.2, bore at Z ≈ 9.0 | — | — |
| Centre of the magazine | [15.76, 0.08, −1.48] | [16.35, 0, −1.55] | [−0.59, 0.08, 0.07] |
| Bolt contact | ball at [7.48, 6.52, 6.52], r 1.0 | proxy at [16.6, 2.6, 9.4] | [−9.12, 3.92, −2.88] |
| Trigger | [3.9, 0, 0] | [3.65, 0, −0.1] | +0.25 X |
| Handguard (x 21–50) | lower face at Z 3.34, half-width 3.12 | ~3.4 / 2.9 | +0.2 cm on each side |

### Proposed adjustments in the code (to be applied)

1. **ADS and aim:** the scope axis rose 2.15 cm in relation to the grip. Instead of moving the hand, I propose adding 2.15 to the term `(bCompact?5:11)+ShadyportAccessories::Top(...)` of `ViewOffset` in `ShadyportRig.cpp`, only for design 3. In the preview, the camera at Z 15.7 sees the eyepiece centred (view **Mira**). The lens overlay with radius 136 stays.
2. **Eyepiece 4 cm closer:** it must be confirmed in Unreal that the near clip does not cut the eyepiece in first person. If it does, pull the camera back about 4 cm in X when aiming.
3. **Magazine (`ShadyportReloadBake.cpp`, AWX Moving `{-8.5,-2.7,-12.,-6.8,10.}`):**
   - The centre hardly changed, so the reload curves work as they are.
   - The piece measures 12.6 cm in length because it includes the retention lever. In the legacy reference frame, `MaxLength` has to become at least 13.
   - In the grip reference frame, the equivalent box is about `{13.5, 19.3, -6, -0.8, 13}`.
4. **Bolt (`ShadyportReloadView.cpp`):**
   - The bolt was placed on the left side to reuse the approved left-hand gesture.
   - The handle is 9.1 cm further back and 3.9 cm further out than the old proxy. The reused animation only works if the `Centre` of the `Insert` proxy changes from `(-5.4, -2.6, 3.4)` to `(-14.5, -6.5, 0.5)` in the legacy Unreal reference frame, keeping the same `Sweep`.
   - The bolt travel is 9 cm (it was 6.7 in the proxy) and the lever rises 65° before moving back.
   - The `SidePalm` follows the new contact. Confirm the clearances with `Anatomy.md`.
5. **Draw:** it stays the same, as requested. The pivot of the grip does not change meaning.
6. **`ViewHandling` (`{.3,-1.8,5.7,5,15,2.8,5.1}`) and the `Grip`/`Rest` of `ModelGrip`:** they stay the same, because the grip and the trigger hardly moved.

## Contact marks (24 fps, 2 000 samples per frame)

| Gesture | Marks | In the preview |
| --- | --- | --- |
| Reload (Direto 06 `05-AWX.wav`, 78 240 samples, 1.63 s) | frames 8 · 25 · 29 · 33 | 0.333 · 1.042 · 1.208 · 1.375 s (animation of 1.49 s) |
| Bolt (cut from frame 26.5 on) | 29 · 33 | 0.104 s (opens and moves back) · 0.271 s (closes) |
| Shot | 0 | peak of take A at 27 ms |
| Dry fire | 0 | trimmed latch tap (provisional) |

## Sounds

**Player approval (18/12/2026): Direto proposal approved in all gestures.** The approved WAV files (16-bit PCM, mono, 48 kHz) are in `Audio/Approved/`:

| File | Source | Duration | SHA-256 of the PCM (first 12 digits) |
| --- | --- | --- | --- |
| `AWX_Shot.wav` | ElevenLabs take A, normalised to −1 dBFS, with a 2 ms fade | 0.62 s | 9d1e13d82c1b |
| `AWX_Empty.wav` | Latch tap from Direto 06 (mark 33), trimmed and tuned | 0.22 s | f8a98a08ed0e |
| `AWX_Bolt.wav` | Direto 06 `05-AWX.wav` from frame 26.5 on (marks 29 and 33) | 0.526 s | 9f78aabdfb62 |
| `AWX_Reload.wav` | **Identical sample by sample** to the `05-AWX.wav` of Direto 06 (78 240 samples) | 1.63 s | 7dfe0e61cf61 |

When integrating, confirm the sample-by-sample match with these files. The detail of the sources is below.

- **Shot:** generated in ElevenLabs SFX v3 (18/12/2026, 2 takes at 8.33 credits each, prompt in `Audio/AWX_Shot_EL.txt`).
  - **Take A** is the source of Direto and of the alternatives, normalised to −1 dBFS. It has 0.6 s, attack at 27 ms and tail at −82 dB.
  - **Take B** stays archived, because the peak only arrives at 82 ms.
- **Bolt and reload:** they keep Direto 06 (`05-AWX.wav`), because the contacts are the same.
- **Dry fire:** provisional, made from the latch tap of Direto 06. The ElevenLabs take has not been generated yet.
- **Proposals in the preview:**
  - **Direto:** the source, without processing.
  - **Cinema:** low end and early reflections.
  - **Rochedo:** deeper, with a 62 Hz impulse.
  - **Maresia:** darker, with a soft attack.
  - **Aço:** with more presence and a short tail.
  - **Anterior** (outside the five): the current shot of the game, Estalo `shot3_0`.
  - The preview also includes volume matching, silence and the waveforms.
- **Contacts:**
  - Air, Character, Wall, Metal, Wood and Glass use the approved Estalo. Head and Body use the approved Polpa.
  - Protection, Stone, Unknown, Sheet metal, Window, Tyre and Headlight are **unapproved derivatives**.

## Anatomy (browser bench, without Unreal)

The detail is in `Anatomy.md`. The reproducible bench is in `Anatomy/`; see the `README.txt` to put the GLB files back. It was made with `anatomy.js`, the ranges of `AGENTS.md` and the tolerance of 1.2 cm.
**Result: no pose passes without corrections.** What blocks the integration:

| # | Problem | Measurement | Proposal |
| --- | --- | --- | --- |
| 1 | Left wrist in the reload | pronation-supination down to −114° (limit ±95) and deviation up to 58° (limit ±25) | Reposition the left-hand grip on the magazine. Variant B (roll 30°, grip at Z −2.5) solves the pronation-supination, but the deviation stays between 24 and 65°. A new grip is needed |
| 2 | Index finger on the trigger | it is 1.24 cm away, with the thumb entering −1.77 cm | Move the right-hand contact forward 2 cm, to (1.4, 0, −1.5). The index finger is 0.1 cm away and the thumb at −1.17 cm |
| 3 | Face on the stock | eye on the axis (error of 0.02 cm), but the face is +3.46 cm above the comb | Add to the mesh a *cheek riser* of +3.0 to 3.5 cm |
| 4 | Stock in the torso | enters −1.3 cm when aiming, −1.95 in ready, −2.07 in the reload and −3.45 at the hip | Move the butt 0.5 to 2.5 cm away from the chest, depending on the pose |
| 5 | Left hand on the handguard | when aiming the fingers enter −1.65 to −2.85 cm; in ready 10 to 17 cm are missing | The maximum reach is X30 when aiming and X18 in ready, so the grip has to come back. Besides, `SupportOffset` is not called and `FSupportGrip` only covers design 0 |
| 6 | Thumb and magazine in the reload | −1.9 cm at rest and −1.65 to −2.55 cm on the magazine, with the worst at the insertion, T 0.729 | See point 1 |
| 7 | Hand on the bolt | the ring finger enters −1.35 to −1.97 cm in the eyepiece (T 0.854–0.896) and the fingers go through the receiver (−2.85 cm) at T 0.81–0.83 and 0.92–0.94 | Moving the target and using a 5 cm arc brings it down to −0.67 to −1.0 cm. The transitions still need work |

What passes: the bolt does not collide with the weapon (the ball is 1.13 cm away and the rod 0.39 cm). When aiming, the eye is on the axis 6.6 cm from the eyepiece.
Not checked: Unreal, first person, the clavicle and the Lean and Slim bodies, because the GLB files of the bench have no morphs. The 45 % split of the bolt Sweep between lifting and moving back is an assumption of the bench.

## Differences from the current model (`Assets/Weapons/Shipyard/Models/AWX.glb`)

- The stock goes from wood and steel to olive green polymer and steel, with an ergonomic thumbhole stock, a bipod and a wide-tube scope.
- The weapon is 7 cm longer (118 against 111 cm) and the scope is higher and further back.
- The magazine becomes a separate piece with its own pivot.
- The bolt becomes a modelled piece with lever and ball, instead of a proxy.

## Risks and limitations

- The **bolt on the left side** is not realistic for a right-handed bolt-action sniper. It was a choice to keep the approved gesture. Putting it on the right requires new animation with the right hand.
- The **cut cap of the magazine** is flat and irregular, because the Tripo magazine came fused to the body. It is only noticeable with the magazine out.
- The barrel has a slight drop of about 1 cm along its length, inherited from Tripo.
- The bipod is fixed and fused to the body.
- The retention lever is part of the magazine piece.
- The roughness was remapped by colour mask and should be validated in the real light of the Bay.
- The **preview is provisional**: it is Three.js, without a render in Unreal. Still missing are the import, the collision, the LODs, the validation of the materials in the Bay and the registration in the Admin menu (`K`).
- The approved dry fire is the cut from Direto 06. If needed, a take of its own can still be generated in ElevenLabs.

## Integration in Unreal 5.9 (for whoever integrates)

1. Import `AWX_ShipyardFrame.fbx` into `Content/Shadyport/` in place of the AWX mesh, with Combine Meshes, without additional scale and with the front at X, or use `AWX_Parts.fbx` if the magazine and the bolt have to be meshes of their own.
2. Create the materials from `Textures/`, with Normal in DirectX: the Tripo normal follows the glTF convention (OpenGL), so it should be necessary to turn on *Flip Green Channel*. Confirm visually. Give the lens a material of its own.
3. Simple collision (*box* or *convex*) and automatic LODs.
4. Apply proposals 1 to 4 above and check the aim, the reload and the bolt in first and third person with `Tools/Shadyport.ps1 Live -TestZone`.
5. Import the approved WAV files from `Audio/Approved/` and check them sample by sample.

<a id="integração-no-jogo--malha-original-hd--19-12-2026"></a>
## Integration in the game · original HD mesh · 19-12-2026

The player asked for the M4 route: «Faz o que fizemos com a m4, mantem as texturas, originais». The Tripo mesh was not reduced and the textures are the original ones, at 2K.

**Steps to rebuild**
1. `blender -b --factory-startup -P finish_AWX_hd.py -- Tripo/AWX_Tripo_Original.fbx` (the textures come from `Tripo/AWX_Tripo_Original.glb`) → `HD/AWX.blend` and `Unreal_HD/`. The FBX was exported from Tripo because the GLB uses EXT_meshopt.
2. `import_AWX.py` by commandlet → `Content/Shadyport/Equipment/Weapons/AWX/`, with Nanite on the four meshes and the two sounds in inline PCM.

**Pieces:** body with 956 760 triangles, magazine with 24 386 and bolt with 1 400. The original only had the bolt in relief, so the lever is new, on the right, and uses the steel of the texture itself. The magazine was cut below the stock and both sides have a cap.

**Code**

| File | Value |
| --- | --- |
| `ShadyportShipyard.h` | Slot 3: Centre {0,0,0}, Tag {12,-3.3,5}, mesh, shot at gain 1 and dry fire of the AWX. Finish «Olive green» / «Verde-oliva». |
| `ShadyportShipyard.h`, `BodyGrip` | (4.4; -2.25; 3.85) cm, measured on the street body. |
| `ShadyportSupportGrip.cpp` | When aiming, the left hand closes on the handguard {33,20,10,0,6.6,3.1,3.3,30}. `Bolt` takes the right hand to the ball of the bolt. |
| `ShadyportReloadView.cpp` | `ShadyportBolt`: lifts 50°, pulls 9 cm, closes and lowers, between 79 % and 96 % of the reload. |
| `ShadyportAccessories.cpp` | `Layout[3]` {16,16.1,-1,9,.38,8.1}. |
| `ShadyportReloadBake.cpp` | Magazine island {9,23,-4.5,1.2,13}. |

**Validation**
- `AWX_IMPORT PASS`: Nanite on the four meshes and PCM equal to the approved WAV files (±1 step).
- Development build without errors in an isolated copy with the same `Source/`. `Tests/languages.py` with 0 problems. Live Coding applied without errors in the player's window (Menu).
- `-ShadyportPoseMotionTest` with only the AWX: PASS, with 11 actions on both shoulders and the reload photographed. It also passed on the MK4A, because the sharing of the wrist twist was extracted into a common function. `Walkthrough ViewTest -Render`: complete captures.
- Accessories seen in the game with the set Boia, DobraCais and Concha: they sit on the rail, on the magazine and on the muzzle.
- Skin against the weapon mesh, measured in frame samples with the street body (vertices more than 1.2 cm deep):

| Holding hand (right) | Before the adjustment | After |
| --- | --- | --- |
| Aim | 3.1 cm, 1 028 vertices | 2.1 cm, 352 vertices |
| Carry | 3.1 cm, 1 544 vertices | 2.1 cm, 192 vertices |

**Outside the limit**
- The right hand is still above 1.2 cm (up to 2.5 cm in the reload), the stock enters 3.1 cm into the shoulder and the left hand reaches 1.7 cm when aiming. The fingers follow the shared pose. They need tuning per weapon.
- `Tests/amplitudes.py` fails at the wrists, ankles and hips. It comes mostly from the shared poses. In the new bolt gesture, the deviation of the right wrist reaches 39° (limit of 25°).
- On the left shoulder, the support hand uses the pose of the clip and does not close on the handguard (thumb up to 2.9 cm).
- The new magazine went up along a curve of its own, without being attached to the hand. Fixed on 21-12-2026, see [Reload with the magazine in the hand](#recarga-com-o-carregador-na-mão--21-12-2026).
- The magazine well shows bright streaks while the magazine is out.

**To be checked**
- The sound, heard during a match.
- Network with two clients, FPS, Lean and Slim bodies and the Windows package.
- The preview `.runtime/previews/shadyport-awx-01` still shows the bolt on the left.

## Scope · 19-12-2026

When aiming, the AWX passes to the scope view, described in [Camera](../../../../Docs/Identity/Camera.md#luneta-da-AWX). `ViewTest -Render` confirmed the view, the magnification, the shot and the exit. `ShoulderTest -Render` passed without changes in the other views. To be tested: two clients on the network and FPS.

On the same day the **scope sensitivity** went in (**Settings → Controls**, 0.10 to 3.00, base 1.00), separate from the mouse one. The lens now follows the height of the weapon: crouched, the muzzle is 33 cm below it (7 cm standing) and the tracer no longer comes from above. `ViewTest -Render` checks both things and saves `CragScopeLow.png`.

<a id="recarga-com-o-carregador-na-mão--21-12-2026"></a>
## Reload with the magazine in the hand · 21-12-2026

Player request: «Refaz a AWX». The support hand grabs the magazine, pulls it 9 cm down, drops it, takes another from the belt, inserts it and moves on to the handguard while the right hand works the bolt. The reload still takes 2.8 s and the bolt keeps its timing.

| Phase | Grabs | Drops | Belt | New one in hand | Well | Inserted | Hand leaves |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 0 to 1 | 0.14 | 0.24 | 0.39 | 0.43 | 0.62 | 0.70 | 0.73 to 0.82 |

| File | What it does |
| --- | --- |
| `ShadyportReloadView` | `ShadyportMag` holds the phases, the path in the well and the belt. The magazine uses the position the hand gives it. |
| `ShadyportBodyMesh` | `UpdateMag` and `MagArm` solve the whole arm with the magazine in the hand and join it after the final pose. `CarryPart` is shared with the R-880. A cut undoes the gesture in 0.18 s. |
| `ShadyportSupportGrip` | Grips `Mag` (magazine from below) and `Handle` (ball of the bolt with the free right hand). |

On the left shoulder the free hand is the right one: it inserts the magazine and goes straight to the bolt, from the outside. The elbow goes lower on that side, because the weapon is not held in mirror.

**Repeat:** `python Tools/RunTest.py -n 1 -- Tests/shell_reload.py output/<pasta> --case bolt --joints --view hand`. Other cases: `boltwalk`, `boltlow` and `boltcut`. The test measures the distance between the hand and the piece, the slide, the fingers and the jumps of the wrist.

**Measured in the root, in Unreal, on both shoulders (21-12-2026):** the magazine stays attached to the hand (0.00 cm of distance, zero slide), the fingers enter up to 0.8 cm and the thumb 0.1 cm (tolerance of 1.2). Still, crouched and cut by weapon switch pass. The general pose test passes on the MK4A and the GR-12.

**Outside the limit**
- When walking, on the right shoulder, the wrist jumps 10.4 cm in one frame at 0.13 s (limit of 7.5). It happens while the weapon rises to the shoulder, with the new gesture still at 0.1 % weight.
- Wrists: up to −115° of twist on the handguard and 64° of deviation with the weapon raised (shared poses). In the new gesture, 34° of deviation on the way out and, on the left shoulder, 48° for about 0.1 s when releasing the bolt (limit of 25°). The shoulder rotates up to 85° at the belt.
- The reload sound keeps the old contacts (about 0.45, 0.70, 0.76 and 0.82), so the exit of the magazine and the bolt do not match the image.

**To be tested:** two clients, FPS and Lean and Slim bodies.
