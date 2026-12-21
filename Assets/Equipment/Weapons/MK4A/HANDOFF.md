# MK4A · delivery to the orchestrator (18/12/2026)

Replacement for the model of the **MK4A** (slot 0, internal id `MK4A`, name MK4A). **Not integrated yet.** I did not touch `Source/`, `Config/` or `Content/`, did not open Unreal and made no commits. State: **Under review**. The model and the sounds depend on the player's approval.

## 1. Final files (`Assets/Equipment/Weapons/MK4A/`)

| File | What it is | Triangles |
| --- | --- | ---: |
| `MK4A_Tripo_Original.glb` | Tripo HD v3.5 Image-to-3D, PBR, as it came out (EXT_meshopt) | 295 780 |
| `MK4A_Tripo_LowPoly15k.glb` | Tripo Smart Low Poly P2.0, target of 15k triangles with texture and normal bake (EXT_meshopt) | 17 995 |
| `MK4A.blend` | Editable: `SM_MK4A_Body` + `SM_MK4A_Mag`, pivot on the grip | 18 103 + 162 |
| `SM_MK4A.glb` | Both parts, with the same pivot and embedded textures | 18 265 |
| `SM_MK4A_Body.glb` · `SM_MK4A_Mag.glb` | The parts separately | 18 103 · 162 |
| `SM_MK4A.fbx` | Ready for Unreal: barrel at +X, Z up, embedded textures (same transformation as `Tools/export_shipyard.py`) | 18 265 |
| `finish_MK4A.py` | Blender script that generates everything above from the decoded low poly | — |
| `render_preview.py` | Preview renders (360°, reload and shot) | — |
| `Audio/` | Sound (see section 5) | — |

- Tripo tasks: image_to_model `01a28878-f105-7846-8494-5aaa844ad092` (model `01a28879-a459-…`) and smart low poly `01a28879-c97f-7af1-9d9a-3cd59971e409` (model `01a2887a-6abf-…`). Concept: `output/concepts/icon_m4_MK4A.jpg`.
- Textures (2K): base color, normal and `rm` (1K). In `rm`, G is the roughness (0.36–0.49) and B the metallic (average 0.76). R is at 1, unused. **The roughness is not excessive and was not changed.**
- The Tripo GLBs use `EXT_meshopt_compression`, which Blender 4.5 cannot read. To decode: `npx -y @gltf-transform/cli@4 copy in.glb out.glb`.
- **Do not run this model through `Tools/export_shipyard.py`.** That script redoes the UVs as a box projection and uses flat palette colours, which erases the PBR textures. Import `SM_MK4A.fbx` (or the GLB) directly as `/Game/Shadyport/Shipyard/SM_MK4A`, to preserve the id. The material uses the three textures: the G of `rm` in Roughness and the B in Metallic.

## 2. Scale, front and pivot

- **Real scale of an M4 with the stock extended: 84.0 cm** from the flash hider to the butt (factor 0.8404 over Tripo, which normalises to 1 m). Box in Unreal: X −25.3…58.7, Y ±3.63, Z −5.93…20.7 cm. The MK4A is 95.3 × 7.1 × 32.4 cm.
- **Front:** barrel at +X in Unreal (in Blender/GLB at −X, the same convention as `MK4A.glb`). The side of the selector and the bolt catch is at −Y.
- **Pivot = point of the palm on the grip** (the equivalent of the MK4A `HandGrip_R`): 31 % below where the grip starts and 45 % from the rear to the front, as on the MK4A. The tilt of the grip is ~18.6°, against ~17.9° on the MK4A, so the `ModelGrip()` rotations stay the same.
- **Magazine:** its own part (`SM_MK4A_Mag`), cut at the base of the well (Z = +2.2 cm), with a cap on both faces. In the combined model it is a loose island, so the reload partitioner finds it. The bolt and the charging handle were not separated: Tripo merges the mesh into a single surface, and the MK4A reload has no bolt gesture (marks 6 and 20).
- The finish closed 38 boundary holes in the body (the well and remesh openings). No artefact is visible in the renders, but it is worth checking the shading in Unreal.

### Comparison with the MK4A (cm in Unreal, from the palm of the right hand, X forward, Z up)

| Point | MK4A | MK4A | Difference |
| --- | --- | --- | --- |
| Muzzle (X) | 65.6 | 58.7 | −6.9 |
| Butt (X) | −29.6 | −25.3 | +4.3 |
| Barrel axis (Z) | 10.3 (TipZ 11) | 10.8 | +0.5 |
| Centre of the optic (X, Z) | 3.2 · 17.9 | 10.8 · 18.3 | +7.6 · **+0.4** |
| Top of the optic (Z) | 20.2 | 20.7 | +0.5 |
| Magazine X / Z | 10.6…23.3 / −12.1…2.5 | 10.2…20.3 / −10.2…2.2 | 2.3 cm lower, 2.7 cm shorter |
| Grip thickness (Y) | ±2.55 | ±1.7 | 1.7 cm thinner in total |
| Front of the vertical foregrip (X) | 35.6 | 29.9 | −5.7 |
| Handguard at the support (Z / ½ width / ½ height) | 10.5 / 3.3 / 3.48 | 10.9 / 3.6 / 3.55 | almost equal |

In first person, the sight line depends only on `Centre` and the hand socket: I confirmed that the camera does not read the bounds of the mesh. With the proposed pivot, the lens is 0.4 cm above the MK4A one. To align the sight exactly, lower the pivot by 0.4 cm in `finish_MK4A.py` (`GRIP_UE.z = 10.6`).

## 3. New grip values and offsets (for the orchestrator to write — I did not edit these files)

All in cm, in the local space of the new mesh (pivot in the palm). **Changing the pivot means changing all the local offsets of slot 0.** The comment in `ShadyportAccessories.cpp` («Display meshes have centred pivots») no longer holds for this slot.

| File · field (slot 0) | Current (MK4A) | Proposed (MK4A) |
| --- | --- | --- |
| `Gameplay/Equipment/ShadyportShipyard.h` · `Designs[0].Centre` | `{18,0,4}` | `{0,0,0}` |
| same · `Designs[0].Tag` | `{-5,-3.3,6}` | `{13,-2.9,10}` |
| same · `ModelGrip()` rotations | `Grip(-16.28,11.49,-12.48)`, `Rest(0,-4,1)` | unchanged |
| same · `BodyGrip()` offset of Model 0 | `(0,-2.5,0)` | `(0,-1.65,0)` (the grip is 0.85 cm thinner per side) |
| `Visuals/Characters/ShadyportAccessories.cpp` · `Layout[0]` | `{-14,-1,-12,7,.40,4.7}` | `{10.8,15.2,-7.1,10.8,.40,4.7}` |
| same · `DetailScale` (Model 0) | `.55,.53,.53` | unchanged (review in the engine) |
| `Visuals/Characters/ShadyportReloadBake.cpp` · `Moving[0]` | `{-6.5,2.5,-18.,-1.7,14.}` | `{9.,21.5,-11.,1.,12.}` |
| `Visuals/Characters/ShadyportReloadView.cpp` · `Pins[0]` | `{-10,2.4,6}` | `{8,2.6,10}` |
| same · `SupportOffset` `Grip` (MK4A) | `(-.8,-3.2,-4.5)` | `(-.6,-3.0,-4.0)` |
| `Visuals/Characters/ShadyportViewArms.cpp` · `Grips[0]` (X Yaw Roll Y Z A B Swing) | `{21,20,10,0,6.52,3.3,3.48,30}` | `{33.3,20,10,0,10.9,3.6,3.55,30}` |
| `Visuals/Characters/ShadyportViewHandling.h` · `Profiles[0]` | `{0,0,4,8,11,2,4}` | unchanged (weapon feel, not geometry) |
| `Designs[0]` Motion, Recovery, Zoom | `1, .17, 22` | unchanged |

- `Muzzle()` reads `Box.Max.X` by itself (58.7) and `TipZ` becomes 10.8.
- The support at X = 33.3 keeps the same relation as on the MK4A with the vertical foregrip: the palm is 3.4 cm in front of the front of the foregrip.
- To tune in the engine without compiling, `-SupportGrip="33.3 20 10 0 10.9 3.6 3.55 30"` already exists (outside Shipping).
- `Moving[0]` only applies if the FBX is imported as **one** combined mesh. You can also use `SM_MK4A_Mag` directly as the reload part.

## 4. Anatomy and collisions (geometric estimate — the check in the engine is missing)

`anatomia.js` and `Tests/amplitudes.py` need the poses exported by Unreal (`-ShadyportPoseMotionTest -PoseSkin=…`). I did not run them, because the task does not allow Unreal to be opened. What I measured on the geometry:

- **Closer support:** the distance from the right palm to the left palm goes from 40.4 to 35.0 cm (−5.4 cm). The left elbow bends more, about +8° to +12° (estimate). It stays within the 145° if the current clip is below ~130°. Confirm with `-ArmsProbe` and `Tests/amplitudes.py`.
- **Left palm (width ~8.5 cm) between X 29.05 and 37.55:** it overlaps the front of the vertical foregrip by 0.85 cm, as on the MK4A (0.88 cm), within the 1.2 cm tolerance. It is 2.4 cm from the gas block. The bottom of the handguard is at Z 7.36 (MK4A 3.04 + 4 = 7.0).
- **Right hand:** with the same `ModelGrip`, the thinner grip leaves 0.85 cm of clearance per side between the palm and the surface in first person. The fingers may not touch the grip. More finger flexion may be needed (Animation). In third person, the proposed `BodyGrip` (−1.65) makes up for that clearance.
- **Reload:** the magazine is 2.3 cm lower and 2.7 cm shorter. The hand target on the magazine is already scaled (`SupportOffset`). The trajectory of the part is that of the MK4A clip (marks 6 and 20). **The draw stays the same, unchanged.**

## 5. Sound (`Audio/`, see `Audio/CREDITS.md`)

| Gesture | Proposal | State |
| --- | --- | --- |
| Reload | **Direto 06 `01-MK4A.wav`, unchanged** (SHA-256 matches `Direct-06.sha256`). The mechanism and the contacts stay the same. | Reused (approved) |
| Shot | **Approved on 18/12: `MK4A_Shot_EL04.wav`** (ElevenLabs · Cheio, PCM 16 bit, mono, 48 kHz, 470 ms). It replaces Estalo on the MK4A. The other takes (EL01–EL03) and Cinema stay as reference. | **Approved** |
| Empty shot | `MK4A_Empty_EL01.wav` (ElevenLabs SFX v3, 1 take, 50 credits), PCM 16 bit, mono, 48 kHz, 0.301 s | **Approved on 18/12** |
| Mode change | — | Not generated |

- The shot was generated on 18/12, after the subscription upgrade. The mode change is still to be generated; the prompt is in `CREDITS.md`.
- `prepare_audio.py` rebuilds the WAVs and the preview bank from the approved archives.

## 6. Contact marks (24 fps, 2 000 samples per frame at 48 kHz)

| Action | Marks | Sample |
| --- | --- | --- |
| Reload (Direto 06) | 6 (magazine out) · 20 (magazine in) · duration 1.29 s | 12 000 · 40 000 |
| Shot | 0 (shot and flash). In the preview, the impact comes in at +45 ms | 0 |
| Empty shot | 0 (trigger) | 0 |

In the preview, the part goes down between images 4 and 6 (release), leaves between 6 and 12, the new magazine rises between 14 and 20 and seats at 20.

## 7. Preview

`.runtime/previews/shadyport-mk4a-01/index.html` (Shipyard 07 base, desktop Chrome only). It includes:

- Inspection and Collection, 360° by dragging, profile, top, automatic rotation, zoom and expansion, and thumbnails of the MK4A and the previous MK4A.
- Action panel with Shot, Empty, Reload and Sequence, play and pause, repeat, speed, timeline and waveform with the marks.
- Five sound proposals plus Anterior, the 15 contacts (≈ marks the derived ones, with no approved sound), Combined/Weapon only/Impact only, takes A and B, volume, mute, volume matching and downloads with credits.

I validated in Chrome at 1600×900: the layout, the navigation, the 360°, the profile and the top, the zoom, the Collection and the reload sync (r20 at t = 0.852 s, that is 20/24 = 0.833 s, plus the start-up). The sequence schedules 8 sources and the proposal swap and the matching work. There were no console errors. **It is provisional:** the images are from Blender EEVEE, not from Unreal, and the reload shown is a simple reconstruction of the magazine movement, not the real MK4A clip.

## 8. Risks and pending items

1. **New pivot:** all the local offsets of slot 0 change (table 3). If any code assumes a centred pivot, check the gallery, the shop and the Admin menu (`K`).
2. **Shorter weapon (84 against 95 cm):** the muzzle is 6.9 cm closer, which changes the framing in first person and the tracer point. Check `ShadyportAimPoseTest`.
3. **Anatomy not checked in the engine** (section 4): `anatomia.js`/`amplitudes.py` is needed on every frame and the 1.2 cm collision on the hands, on both bodies (Lean/Slim).
4. **Right hand in first person:** possible clearance at the fingers with the thinner grip.
5. **Shot:** the player approved EL04 (Cheio) on 18/12, and the Direto 06 reload stays. The WAV has no volume matching (peak of the original −5.4 dBFS): set the level in the game against the Estalo of the other weapons. **Mode change** without a take; it only makes sense if the game has a mode selector.
6. **Tripo mesh:** the bolt and the charging handle are not separate and the 38 holes were capped. The LODs and the simple collision are left for the import into Unreal.
7. **Licence:** model generated in the player's Tripo Pro account (Tripo terms) and ElevenLabs takes in the player's account.
8. The derived contacts (Stone, Unknown, Sheet metal, Window, Tyre, Headlight, Protection) are provisional processing in the browser. There is no approved sound for them.

## 7. Integration in the game · 18/12/2026

**State: integrated, to be committed.** The orchestrator puts the commits together.

- **Assets** in `Content/Shadyport/Equipment/Weapons/MK4A/`, imported with `import_MK4A.py` from the files that `exportar_unreal.py` takes from `MK4A.blend` (folder `Unreal/`):
  - Meshes: `SM_MK4A` (18 265 triangles), `SM_MK4A_Fixed` and `SM_MK4A_Piece` (reload, already separate, without going through the bake).
  - Material and textures: `M_MK4A`, with `T_MK4A_BaseColor`, `T_MK4A_Normal` (inverted green, glTF → DirectX) and `T_MK4A_RM`. The roughness is remapped to 0.55–0.85 and the metallic to 0–0.45, with the parameters `RoughnessMin/Max` and `MetallicMin/Max`, because the Tripo values gave a varnished plastic look.
  - Sounds: `Shipyard_MK4A_Shot` (EL04) and `Shipyard_MK4A_Empty` (EL01), in inline PCM. The PCM matches the WAVs (±1 step).
- **Code:**
  - `ShadyportShipyard.h`: `FDesign` gains `Mesh`, `Shot`, `ShotGain` and `Dry`, and the function `ReloadPath()`. Slot 0 line with the values of section 3.
  - `ShadyportAccessories.cpp`, `ShadyportViewArms.cpp`, `ShadyportReloadView.cpp` and `ShadyportReloadBake.cpp`: values of section 3.
  - `ShadyportRig.cpp`: any weapon with `Shot` uses that take in both variations, playing at `ShotGain` (MK4A: 1.41, +3 dB, at the player's request).
  - `ShadyportCharacter.cpp`: local empty shot, one click per trigger press, with the magazine empty, for the weapons with `Dry`. Before the automatic reload.
- **Validation:**
  - `Tools/Shadyport.ps1 Build` with no errors.
  - `Walkthrough ViewTest -Render`: PASS, aim centred and weapon in the hand in third person.
  - `PerspectiveTest`: PASS.
  - `HandlingTest`: the MK4A (model=1) passed in every state, with an aim deviation of 0. The test failed afterwards, on the R880 (model=3, stage 1, weapon selection), outside the MK4A.
- **To be checked:**
  - Anatomy of the left elbow with `-ShadyportPoseMotionTest` and `Tests/amplitudes.py` on the Lean and Slim bodies. The pose test has uncommitted changes from another session.
  - Reload and empty shot, only heard and seen in the game by the player.
  - The draw, in a dedicated trial. The draw code did not change.

## 8. Optic with more detail · 4K bake and lenses · 18/12/2026

**State:** imported into Unreal, to be committed. The player's approval in first person is missing.

- The player found the optic poor in detail in first person. The light mesh had 18k triangles and a 2K texture, and the Tripo UVs were 54 % overlapped (symmetric islands stacked).
- `bake_4k.py` solves this:
  - it keeps the Tripo UVs in `UVTripo`;
  - it reprojects the first UV layer into an atlas without overlap (0.6 %);
  - it transfers the original Tripo model (296k triangles) to 4K textures: `Unreal/T_MK4A_4K_BaseColor.png` (sRGB), `_Normal.png` (OpenGL) and `_RM.png` (G = roughness, B = metallic).
  - It needs `MK4A_Tripo_Original.glb` decoded with `npx -y @gltf-transform/cli@4 copy`.
- Lenses: `exportar_unreal.py` adds two discs to the mesh, on the eyepiece (X 5.95 cm) and on the objective (X 15.4 cm), with the centre at Z 17.9 cm and a radius of 1.52 cm, and the material `M_MK4A_Lens`. It is an opaque, dark, greenish glass, with specular 1 and roughness 0.04.
- `import_MK4A.py` imports the 4K textures and creates `M_MK4A_Lens`. `M_MK4A` keeps the matte remapping of section 7.
- Result:
  - `SM_MK4A`: 18 325 triangles.
  - `SM_MK4A_Fixed`: 18 163.
  - `SM_MK4A_Piece`: 162.
  - `MK4A_IMPORT PASS`.
  - In HandlingTest, the MK4A passed in every state. The test still fails on the R880 (model=3, stage 1).
- To be checked: the close-up in first person, in the game, by the player.

## 9. Original HD M4 in the game, with Nanite · 18/12/2026

**State:** in the game, to be committed. It is what is active, it replaces sections 7 and 8 in the art, and it awaits the player's comparison.

- The player refused the retopology: «não vamos fazer smart poly nisto, coloca dentro do jogo a original hd».
- Source: `MK4A_Tripo_Original.glb` (task `01a28878-f105…`, model `01a28879-a459-7eda-a930-ad33c2f58996`).
  - It has 295 780 triangles and 2K textures (the normal in PNG).
  - Through the MCP, Tripo only exports this: a new export with `texture_size` 4096 again gave 2K and 296k triangles, with the normal in JPEG, and was deleted.
  - The Tripo viewer shows 1.97 million faces, which can only be obtained through the web export, if it exists.
- Steps:
  1. `finish_MK4A.py` on the decoded GLB → `HD/MK4A.blend`. Scale of 84 cm, pivot in the palm and separate magazine. The mesh is not reduced.
  2. `export_unreal_hd.py` → `Unreal_HD/`: the three FBX files and the textures `T_MK4A_HD_*`, as they come from Tripo.
  3. `import_MK4A.py` → Nanite on in the three meshes and material with neutral remapping (roughness 0–1, metallic 0–1, Tripo values).
- Meshes: body with 274 648 triangles, magazine with 22 464. The Nanite fallback mesh has about 10k.
- Validation: `MK4A_IMPORT PASS` and Walkthrough ViewTest -Render PASS. The weapon is in the hand and in the right position. The sockets and the reload still work, because the pivot and the magazine are the same.
- `M_MK4A_Lens` and the files in `Unreal/` (light version with 4K bake) stay as history and are no longer used.

## 10. Complete M4 from the Tripo web export · 18/12/2026

**State:** final version, approved by the player on 18/12/2026. It replaces section 9 in the art.

- The player exported from the Tripo page the M4 they want to go with. It is another generation, without an optic.
  - It is kept in `MK4A_Tripo_Full.glb`: 1 976 340 triangles, 4K textures, no meshopt.
- The web export comes with another orientation: it is rotated 90° in Z to the convention of the finish, aligning by distance to the previous HD one (average deviation of about 1 cm in 84 cm).
- The magazine cut of this generation is passed to `finish_MK4A.py`:
  `-- full_aligned.glb HD 13.35 -4.0 7.2` (Z of the cut and X of the magazine, in Unreal cm before the pivot).
- Meshes: body with 1 823 118 triangles and magazine with 157 246, with Nanite. The textures `T_MK4A_HD_*` are 4K.
- Validation: `MK4A_IMPORT PASS` and ViewTest -Render PASS, with the weapon in the hand in third person.
- The alignment was done once by a temporary script. The source that counts is `HD/MK4A.blend`: to redo the Unreal files, `export_unreal_hd.py` and `import_MK4A.py` are enough.
- First person was removed from the game on 18/12/2026, so there is no longer a dedicated mesh for the camera view.
- Removed because they were replaced: `Unreal/` and `bake_4k.py`, from the 4K bake, and `exportar_unreal.py`. `M_MK4A_Lens` stays in Content but is no longer used, because this generation has no optic.

## 11. Support hand and measurements of the final M4 · 18/12/2026

- Support hand in third person: `Source/Shadyport/Visuals/Characters/ShadyportSupportGrip.h/.cpp`, which went in with commit `4c86ff1`. It is called by `ShadyportBodyMesh`.
  - With the weapon raised, the left hand closes around the handguard: palm underneath, fingers around the far side and thumb along the near side.
  - Only the MK4A uses the support hand. The session «Arma posicionamento em movimento» also connects it to the low carry.
- Handguard of the final M4 (quad rail from X 26 to 40, Y ±3.7, Z 9.8 to 17.3): `{33.3,20,10,.09,13.52,3.7,3.76,30}`.
- Measurements adjusted to the new geometry:
  - charm `Tag` {13,-2.9,12.7};
  - attachments Layout[0] {10.8,18,-7.1,13.4,.40,3.2} (top mount, magazine and tip of the barrel);
  - reload: magazine island {12,24,-11,1,12} and pin {8,2.6,12.7}.
