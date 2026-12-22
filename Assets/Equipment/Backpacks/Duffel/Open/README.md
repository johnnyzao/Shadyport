# Opening Duffel

Bag on the back with a lid, used when picking up money. `build_open.py` cuts the lid of `../Duffel.blend` along the drawn zip, without changing the original. Closed, it is identical to `SM_Duffel`.

- `SM_Duffel_Open`: body with the mouth, the lining and the zip teeth.
- `SM_Duffel_Lid`: lid and handles, with the pivot at the fold on the pocket side. It opens 125° outwards, away from the back.

Rebuild, from the root: `blender -b --factory-startup --python-exit-code 1 -P Assets/Equipment/Backpacks/Duffel/Open/build_open.py`. The script shows the fold and the mouth in cm. If they change, update `UShadyportDuffelPart::Unzip` and `Mouth` in `ShadyportWearPack.cpp` (in Unreal, Y changes sign).

Import: `import_open.py` through the editor, with `-RenderOffscreen -ExecutePythonScript=`. It uses the materials in `/Game/Shadyport/Equipment/Duffel`.

The movement is recorded by `node Tools/Atelier/BakeCash.cjs`. If the timings change, update `ShadyportLootGesture.h`.
