---
name: shadyport-hair
description: Create, rebuild, repair or import Shadyport hairstyles and beards for any character, male or female, with the approved method of separate layered locks (the Wolf cut method). Use for a new cut, for hair that looks wrong (holes, stripes, floating or upright strands, big forehead, helmet shape, patches at a distance), for beards, shaved and painted hair, highlights, and hair levels of detail.
---

# Shadyport hair

Hair is a few dozen to about 170 **separate locks**: curved strips in layers, each with its own path, all sharing one painted sheet. The user chose this look for Raven ("Wolf cut and Swept back are very cool"). Beards are the same idea with short cards. Hair made of strands was rejected and is gone. One static mesh, 4 000 to 6 700 triangles near, one texture for every cut.

Apply the [project rules](../../../AGENTS.md) and [shadyport-character](../shadyport-character/SKILL.md) for the body: it makes the dressed scene from which this skill takes the head, [shadyport-customization](../shadyport-customization/SKILL.md) for choices and dyes. Speak to the user in European Portuguese.

## Read before you start

| Need | File |
| --- | --- |
| Draw a cut, or fix one that looks wrong | [Drawing](references/drawing.md) |
| Put it in Unreal, or find why it differs there | [Unreal](references/unreal.md) |
| Which cuts are done, painted hair, two tones, highlights and the code | [Cuts and heads](references/cuts.md) |
| Beards | [Beards](references/beards.md) |
| Rebuild an approved cut, or see how it is built | [Recipes](recipes/check.py) |

## Rules from the user

- **Pictures first, then the game.** Show each cut and wait for a yes before replacing what is installed. An approval covers that cut only.
- No hair standing up, no lone strand hanging off the head, no crossed locks, no ragged ends.
- Every strand is born inside the hair. A lock that starts below the hairline looks glued to the skin.
- A forehead that looks big is a hair problem: lower the fringe or raise the crown. Never touch the face or the skull.
- Plenty of locks. Hold the fringe off the face so it throws a shadow on it.
- The character stays dressed in every picture. Do not change body, face, scars or make-up.
- Draw every shape, mesh and texture ourselves.
- Characters and studies are private: work in `output/`, which git ignores, and send nothing to outside services.
- Do not open the game. Stop only processes you started. Commit only when asked.

## The method

1. **Take the head.** `head.py` reads the skin from the dressed scene into numbers. Do it for each character: a cut made for one head does not fit another.
2. **Measure before drawing.** Write down the hairline by angle, and how that haircut is really built: where it parts, where it is short, where it is long, which way it falls. The bob was drawn by eye twice and rejected twice. It passed once it followed measured construction.
3. **Draw in layers, from the skin out.** A closed layer over the scalp, a body above it, finer locks on top, then a few loose ones. Copy `example_cut.py` to `output/` and change it there.
4. **Look from eight sides** with `look.py`. Enlarge the hairline, the ears, the part and the nape.
5. **Try it in Unreal under a trial name.** Study pictures hide faults. The bun was approved in a picture and disliked in the game, and Swept back showed a hole over the ears only in Unreal.
6. **Judge level 1**, the second mesh. That is what players see most of the time.
7. **Show it**, saying which pictures are studies and which come from Unreal. Install after the yes and check the saved files.

```bash
S=.agents/skills/shadyport-hair/scripts; O=output/<work>; export MSYS_NO_PATHCONV=1
blender -b "<dressed scene>.blend" --python-exit-code 1 -P $S/head.py -- "<skin object>" $O/head.npz 145
PYTHONPATH=$S python $O/cut.py $O/head.npz $O/<Name>
blender -b "<dressed scene>.blend" --python-exit-code 1 -P $S/look.py -- $O/<Name>0.npz <sheet>.png $O/look 0,45,90,135,180,225,270,315 .04,.021,.0115
blender -b --factory-startup --python-exit-code 1 -P $S/export_locks.py -- $O/<Name> $O/head.npz $O <Name> --light-roots
powershell -NoProfile -File $S/import_locks.ps1 -Name <Name> -Fbx $O -Body /Game/Shadyport/People/Street/SK_Model_M -Colour .04,.021,.0115
```

`145` is the lowest height kept, just under the neck. `--light-roots` is for Hush, leave it out for Raven. `python $S/sheet.py <sheet>.png` paints the sheet again, identical to `T_Hair_Locks` in the game. The import keeps the game's own cut unless you add `-Install`, which needs the user's yes. It waits while the game or a build is open, so run it in the background and tell the user it starts when they close the game.

## Before saying it is done

- Every level seen in Unreal from eight sides, with no hole, slit, dark patch or floating line.
- The import printed `SAVED`, and the file date is new. An import once died half way with no error and left the old cut in place.
- Say what was not tested: movement, collar and shoulders, hats, frame rate, several characters, online. The wardrobe photographs also need taking again.
