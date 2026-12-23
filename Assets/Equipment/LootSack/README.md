# Loot sack

Tied canvas sack that stands for any loot without its own 3D model in the backpack gesture (`ShadyportLootGesture.cpp`). Modelled in code from the image supplied by the player on 2026-12-22, `Concept.png`. No Tripo.

16.1 × 15.6 × 20.1 cm, 40 944 triangles with Nanite, one material, three 2048 × 1024 maps. Origin under the centre of the base, front −Y. The back, the inside and the underside are inferred.

```powershell
python Assets/Equipment/LootSack/textures.py
blender -b --factory-startup --python-exit-code 1 -P Assets/Equipment/LootSack/build.py
```

`import_sack.py` creates `/Game/Shadyport/Equipment/LootSack`. Imported on 2026-12-22, after the player asked for this sack in place of the small black duffel. The material needs a renderer, so run the script without `-NullRHI` and with `-AllowCommandletRendering -RenderOffscreen`.

## Open sack

`SM_LootSack_Open` is the sack that the hand carries while it empties a shelf (`ShadyportShelfSweep.cpp`). It has 384 triangles, no Nanite and the material of the tied sack. 22.4 × 22.4 × 29.9 cm, origin in the middle of the mouth, cloth below. The game fills it by scale.

```powershell
blender -b --factory-startup --python-exit-code 1 -P Assets/Equipment/LootSack/build_open.py
```

`import_open.py` imports it and needs no renderer. Imported on 2026-12-23.

## Simplifications

Simplified against the image: the knot has fewer turns, and the loose threads of the mouth are left out.
