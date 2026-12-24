# Beards

The eight beards of Hush are small cards over a painted shade, approved in Unreal photographs and installed on 2026-12-24. They are closed: do not change them unasked. Not confirmed by the user in the game.

```bash
R=.agents/skills/shadyport-hair/recipes; O=output/<work>; export BEARD_CACHE=$O/field.npz
python $R/hush_beard_sheet.py $O/T_Hush_BeardLocks.png
python $R/hush_beard_shade.py $O <Name>          # DOUBLE=2 in front for Stubble
python $R/hush_beards.py $O <Name>               # HushBeard<Name>0 to 3
```

Names: Stubble, Short, Full, Circle, Anchor, VanDyke, Horseshoe, Moustache. Run the first one alone: it takes fifteen seconds to measure the face and keeps the result in `BEARD_CACHE`. The others can then run together.

`hush_beard_shape.py` holds the outline of each beard (`dens`) and grows guide hairs along it, which are never drawn. The cards follow them. Stubble and Full come out exactly as approved. The other six come out with the same outline, but not the same hairs, unless `BEARD_GUIDES` names the private folder with the approved guides.

Then, for the game:

1. **All eight face types.** A beard is rigid, so each face has its own set: `SM_HushBeard<Id>` for the first and `SM_HushBeard<Id>1` to `7` for the others. Make them with `faces_follow.py` of [shadyport-character](../../shadyport-character/SKILL.md), which uses the same moves as the skin.
2. **Export** each with `export_locks.py`. Beards bring their own shade and need no option.
3. **Import** with `import_locks.ps1 -Cards /Game/Shadyport/People/Street/Hair/MI_Hush_Beard -Screens 1,.05,.02,.008`.
4. **The painted shade** goes to `Textures/T_Hush_Beard_<Id>`: greyscale, clamped, not sRGB. `T_Hush_BeardLocks` is BC7, clamped, not sRGB.

## What makes a beard look right

- **Stubble** is only the painted shade, hair by hair, with a token mesh.
- **Sheet.** Leave gaps between the hairs and give each its own tone, or the beard turns into one flat dark piece.
- **Colour.** The sheet is dark, so `HushGroom` uses the hair colour x 5 + .02. Beard and hair have separate colours.
- **Shine.** Keep the light channel of the sheet low and stop the normals under the chin from pointing down, or the chin shines grey.
- **Holes.** Choose the cards by what they cover, and for Full by the gaps seen from five sides. The far levels keep the cards that cover most.
- **Outline.** Every card stays inside the outline and close to the skin. The lip stays clear.
- **Triangles near.** 4 to 2 490. The user accepted up to 2 500 per beard.
