# Hair in Unreal

[import_locks.ps1](../scripts/import_locks.ps1) waits until the game and builds are closed and the hair files are free, imports the four levels into one static mesh, photographs levels 1 and 2 from eight sides into `<Fbx>/photos`, and checks what was saved. The photographs are `<Name>-1-*` for the near mesh and `<Name>-2-*` for the first lighter one. With `-Install` it copies the previous cut to `<Fbx>/before` first.

From Git Bash set `MSYS_NO_PATHCONV=1`, or `/Game/…` arrives as a Windows path. Delete the trial meshes in `Content/Shadyport/People/Street/LocksTrial` when the cut is settled.

## What the mesh is made of

- `SM_<Name>` with four levels at screen sizes 1, .10, .04 and .015. No collision.
- Slot `Hair_Cards` uses `M_Raven_Locks` on Hush, in spite of its name, and `M_Raven_LocksCalm` on Raven. Slot `Hair_Scalp` exists only when the painted scalp is a separate mesh, as on Raven: pass it to `export_locks.py` and give its material with `-Scalp`.
- `T_Hair_Locks`: R tone of the strand, G shade between strands, B sideways slope, A cover. Linear, not sRGB.
- First UV set for the sheet. The second, `Tone`, holds in X the open air around each point, baked at export.
- The material is masked with temporal dither, two-sided foliage, and moves each point .15 cm towards the camera so the forehead never covers the roots. The parameter `Color` dyes it. Its default is silver.

## Differences that surprise

- Nearly white hair at first import: colour or shade was missing in the material. Set `Color` and wait for the shaders.
- Hair drifting 2 mm back on Raven: her head bone stands at almost 90 degrees, and a rotator loses a little there. The code puts the crown back.
- Levels are forced with 1 for the near mesh and 2 for the next, not from 0.
- The same cut can look finished in `look.py` and torn in Unreal, because masked edges and distance change it. Unreal decides.
- `LocksTrial` and the hair folder are ignored by git, so `git status` says nothing about them. Check dates and sizes.
- A mesh loaded from disk in the photograph session may not be drawn at all: the head comes out bald and no error is reported. Photograph a copy made in that session, and always look at the picture.
- Dark colours: with `M_Raven_Locks`, black and brown get white patches under a back light. Raven's lock cuts use `M_Raven_LocksCalm` instead (Mullet and Boxer `M_Raven_LocksTwo`), which lowers the shine by the luminance of `Color` and leaves silver as it was. Hush stays on `M_Raven_Locks`, unchanged, until the user decides. The import tool assigns `M_Raven_Locks`, so give a new Raven cut the calm one afterwards. Compare silver before and after any change to a hair material.
