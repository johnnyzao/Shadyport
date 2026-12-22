# Raven hairstyle studies

Isolated Blender 4.5.15 hair sources for internal review. The head, body, clothes, private materials and reference captures are excluded from the standalone scenes. These studies do not grant rights to the private base. No game installation, profile change, replacement of Rigid12 or approval is implied.

## Construction and cost

Each scene contains one editable Curves object and the Raven Hair Controls empty. The generator uses seed 217, world origin, Z up, face towards -Y and centimetres internally. Stored positions and radii are in metres. The active metadata is style, seed, samples and strands. Other control properties inherited from the V26 scene are historical. Edit the recipes in Styles.py. No simulation guides or root UVs are authored. Use the existing rigid Tactical head transform at export. Omit the V26-specific forehead adjustment. The silver ramp comes from V26 with factors 0.21 for Buzz and 0.58 for Crest in Blender. Engine pigment requires independent verification.

| Study | Fibres | Samples | Editable points | File bytes | Design |
| --- | ---: | ---: | ---: | ---: | --- |
| Buzz | 64,000 | 8 | 512,000 | 7,675,890 | Short tilted stubble, inferred neckline from Hair01 |
| Sweep | 43,200 | 28 | 1,209,600 | 17,617,753 | Combed back, single loose temple lock and staggered nape, Hair02–05 |
| Curtain | 47,480 | 28 | 1,329,440 | 19,299,135 | Open fringe, raised layers and a second diagonal veil, Hair06–09 |
| Knot | 40,800 | 40 | 1,632,000 | 23,718,620 | Converging strands wound over a raised tie, Hair10–13 |
| Crest | 56,000 | 28 | 1,568,000 | 22,980,886 | Original asymmetric crest with clipped sides |

The reference images guide shape only. The V26 generator supplies the curve builder, silver material and initial curtain guides. No external hairstyle is loaded. Scalp roots use evaluated BVH rays. A radial envelope protects the first visible segment and ends. The short hairs have wider radii to cover the scalp without a separate textured cap. Some skin remains visible under direct light. The crest has a deliberate part and the sweep has a fine, low-contrast lock.

## Reproduction on the development workstation

From the repository root, use a copy of the clean fitted scene in the original rest frame. The scripts only change the in-memory fitted scene. The final mode rewrites these five standalone files. Use another run label for a diagnostic pass without saving the scenes.

```powershell
$blender = "$env:LOCALAPPDATA/Programs/Blender/4.5.15/blender.exe"
$body = "output/raven-hair26/Raven-Refined.blend"
$src = "Assets/Characters/Hair/RavenStyles"
& $blender -b $body --python-exit-code 1 -P "$src/Styles.py" -- final Knot Buzz Sweep Crest Curtain
& $blender -b $body --python-exit-code 1 -P "$src/Review.py" -- Buzz Sweep Knot Crest Curtain
```

## Validation

See output/raven-hair-styles. Initial checks in pass1 exposed temple gaps and buried ends. The second pass added radial clearance. The final pass tightened the knot, adjusted short-fibre coverage and the nape, lifted the sweep past the ear and added diagonal curtain coverage. Each final recipe regenerated twice with identical complete coordinates and radii. The JSON reports in final record bounds, digest and signed nearest distances in mm for every thirteenth strand. All sampled anchors lay below the skin, all sampled first points and tips outside. This is a rest fit sample, not a continuous collision test. Review.py reads the saved libraries and checks object count, tags, curves, point count, finite positions, positive radius and material presence. The review folder contains five orthographic Cycles views per study at the same lighting and scale. The raw final captures preserve sampling noise.

The files measure source cost only. Check import, simplification, temporal stability, tint, distance, hats, extreme morphs, movement, aim, multiplayer and frame cost separately in Unreal before acceptance.
