# Raven Â· scar studies 04â€“10

The designs are original variable-width anatomical paths and tissue fields. These are isolated studies for player review. They do not define saved indices or alter the game, meshes, eye materials or the original 01â€“03 studies. The shared Dock07 surface library and the existing Fit12 left-eye scar lack the requested shapes. The recipe reuses the fitted skin and its normal map. No Tripo operation, external asset or upload is involved.

| Study | Placement and construction |
| --- | --- |
| 04 | Across the nasal bridge, with a small fork towards the anatomical left. |
| 05 | Vertical track crossing both lips, just left of centre on the character. Cosmetic colour remains underneath the tissue. |
| 06 | Left cheek, six pairs of healed punctures and short transverse folds along a diagonal seam. |
| 07 | Left lateral cheek, irregular healed burn with contracted islands and fine ridges. |
| 08 | Right forehead towards the temple, tapering from a diagonal fork. |
| 09 | Eight small shrapnel marks on the lower right cheek, clear of the heart. |
| 10 | Left jaw running under the chin and down the neck, with two fine offshoots. |

## Local generation

From the repository root, run `python -B Assets/Characters/Scars/series.py` with NumPy, OpenCV and SciPy. Pass trailing study numbers to regenerate a subset. A local folder of the retired body supplies mesh.npz and T_RavenControl.png, so the maps in the game are the reference now. Keep all derived maps under `output/raven-scars-study/series/art/`, outside Git and packages. No private source file is modified.

Each path uses millimetres in a projection of the fitted skin. A barycentric pass reconstructs anatomical positions at texel centres on the 8192 Ã— 4096 atlas. The same projection and seeded tissue variation apply across charts. The first face window ends at atlas row 3199 and starts at row 1152. The forehead and neck extend beyond those limits. Detached interior mouth islands above row index 3700 are excluded, as is the padded heart region. The skin is never displaced geometrically.

Read the independent Scar04.png through Scar10.png as linear, unassociated RGBA data. R controls light tissue, G warm edges, B signed height in millimetres encoded as 128 + 127 Ã— height, A roughness reduction. Neutral is (0, 0, 128, 0). Never discard RGB where A is zero.

Call `apply(index, original)` with three RGB uint8 full-atlas arrays for colour, OpenGL normal and ORM. Start each time with the requested cosmetics and skin but without the original eye scar. The function returns a fresh list and a float32 signed height field in millimetres. It preserves the input arrays, tangent normal, occlusion and metallic channels. Use the normal as the input of a Blender Bump node with a linear height texture encoded as 0.5 + height / 2. At metre scene scale a distance of 0.0015 at strength 1 applies 75% of the authored relief. Keep both eye materials normal. Only the original 03 option uses a white eye.

## Scope of verification

The local art run contains verify.py and final.json with map checksums, bounds, support sizes and connected regions after a three-texel dilation. Expect two lip regions for 05 and eight separate marks for 09. The other fields are continuous. These tests do not establish animated fit, Unreal texture compression, gameplay visibility or profile compatibility. The runtime checks use the RavenScars probe in Unreal.

The burn uses cubic interpolation over a wrapped 2D lattice in SciPy. A local OpenCV run lost vertical noise variation on large coordinates, visible as parallel bands on this broad mark. The corrected burn retained two-dimensional variation in the cheek sample at atlas rows 1940â€“2259 and columns 2820â€“2959. The narrower marks retain their original render settings and masks.

## Approved surface finish

The ten packed maps use a deterministic finish, kept in the Git history before 24 December 2026. It was applied once to the original packed masks. For White eye (03) and Shrapnel (09), multiply signed height by 1.10 after rounding the revised channels. Keep pigments and roughness unchanged from the revision. The skin material reduces the underlying normal detail by up to 33% within scar tissue. The installed maps are T_Raven_Scar_01 to 10. The default remains clear skin and only 03 selects the white eye.
