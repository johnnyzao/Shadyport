# Lockpicks

Pick, tension wrench and broken pick of the unlock gesture (`ShadyportUnlock.cpp`). Made with the Nano Banana → Blender PBR process from the approved inventory icon, kept here as `Concept.png`. No Tripo and no paid operation. Look not yet accepted by the user in the game.

| Mesh | Size | Triangles |
|---|---|---:|
| `SM_Lockpick` | 0.82 × 1.5 × 14.2 cm | 1 720 |
| `SM_Lockpick_Wrench` | 0.82 × 1.85 × 14.2 cm | 1 480 |
| `SM_Lockpick_Stub` | 0.82 × 1.5 × 9.2 cm | 936 |

One material and one atlas for the three: base colour, normal and ORM, 1024 at the source and 512 in the game. No shadow, no collision, visible only during the gesture.

Tool space: Z runs from the lock to the hand, the blade is flat in YZ, the tip of the pick points to +Y and the hook of the wrench to −Y. The fingers were solved on Z 6 to 9 and the tips on Z −3. **Do not move them** without solving the grips again.

## Rebuild

```powershell
python Assets/Equipment/Lockpicks/texture.py
blender -b --factory-startup -P Assets/Equipment/Lockpicks/build.py -- output/lockpick-pbr
powershell -File Assets/Equipment/Lockpicks/import.ps1 models
```

`layout.py` holds the measurements and the atlas. The material needs a renderer to compile, so the import of the models runs without `-NullRHI`. The normal map is OpenGL at the source and is turned to DirectX only in the import.

## Control sheet

| Detail in the concept | How it was made | Result |
|---|---|---|
| Rounded blue handle with a light edge | Two-step bevel, paint worn thin along the edge | Kept |
| Sunken panel with crossed grooves | Panel modelled, diamonds in the normal map | Kept |
| Two domed rivets | Modelled, turned finish in the texture | Kept |
| Tapered brushed blades | Modelled with a narrow bevel, grain along the tool | Kept |
| Wavy pick with a raised tip | Curve through the points of the icon | Kept |
| Hook | Reaches 1.1 cm to −Y, the size the solved grip needs | Shorter than in the icon |
| Small strokes and chips | Placed by hand in `MARKS` and `CHIPS`, front and back different | Kept, drawn softer |
| Black outline and gloss of the icon | Icon style, not material | Left out |
| Broken end | Inferred: not in the icon | Slanted edge |

The first pass was rejected: the wear covered the open face with specks and the blades had corners. Checked in the hands of Hush and Raven in the browser study, standing. The back of the tools is inferred.
