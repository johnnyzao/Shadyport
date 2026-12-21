# Cash stack

The player supplied the Tripo GLB `cash stack 3d model.glb`, preserved as `Cash.glb`. Licence not stated. SHA-256 `AD9BA52E467AE06C91C892A92B8AF5ECFB16EC2A716A9218E83FCC7E31B67CFA`. The original measures 1 × 0.273083 × 0.431363 m in glTF, Y vertical. It does not use meshopt.

| Part | Attachment and movement | Pivot and contact | Material and exposed face |
|---|---|---|---|
| Notes | Rigid root, the complete stack moves | Centre of the base, X ends for the hands | Printed paper, back visible when lifted |
| Band | Fixed to the notes, no swapping or opening | Same pivot, contact with table and pile | Orange paper in the atlas, outline visible on both sides |

The mesh keeps the Tripo UVs and the detail of the sheets. The band has no independent movement or finish. A stack measures 15 × 7 × 1.8 cm in XYZ, Z vertical. Each group of five is 9 cm high. Use instances of the same mesh with the origin at the centre of the base.

## Reproduction

At the project root, run `blender -b --factory-startup --python-exit-code 1 -P Assets/Equipment/Cash/finish_cash.py` with Blender 4.5. The script saves the editable file, the FBX and the three 2K PNG maps from the 4K originals. Roughness becomes 0.64 + 0.32 G and B is zero for the paper. The normal is OpenGL in Blender and the importer inverts the green in Unreal.

Then pass the absolute path of `import_cash.py` to `-run=pythonscript -script=<ficheiro>` in UnrealEditor-Cmd with the project's batch parameters and the queue `python Tools/RunTest.py -n 1 --`. Destination `/Game/Shadyport/Equipment/Cash/SM_CashStack`, material `M_CashStack`, Nanite and generated simple collision.

## Verification

Blender 4.5.15. The original has 22 970 triangles. Welding at 1 µm removes five degenerate or coincident faces. Reopening the FBX confirms 22 965 triangles and 15 × 7 × 1.8 cm. The reopened editable file contains the three maps at 2048 × 2048. The inspection of the six faces and two diagonals is in `output/cash-hd/`. The original surface includes overlapping sheets, three extra islands near the top, 1 244 boundary edges and 108 with more than two faces. These contours were not closed automatically. Do not use it as a watertight collision volume.

The look in the engine remains to be confirmed, including contact with the table, repetition, handling and distance transitions.

The commandlet import in Unreal 5.9 finished with code 0 and `CASH_IMPORT PASS` in `output/cash-hd/import.log`. Material confirmed, Nanite enabled and bounds from (−7.5, −3.5, 0) to (7.5, 3.5, 1.8) cm. The engine reported 2 595 triangles for the fallback mesh at LOD 0. The source FBX keeps the 22 965 triangles.
