---
name: shadyport-character
description: Create, reshape, lighten, dress, repair or import a Shadyport character body, male or female, with the approved method of Raven 08 and Hush - our own base sculpted by a table of numbers, a light skin of about 9 000 triangles with baked detail, clothes that replace the skin they hide, one game mesh of up to 12 388 triangles. Use for a new character, new body proportions, a new head or face type, a mesh that is too heavy, skin through clothes, broken armpits, or a body that looks different in the game than in Blender. For hair and beards use shadyport-hair, for choices on an existing character shadyport-customization.
---

# Shadyport characters

Two characters exist, Raven (`SK_Model_F`) and Hush (`SK_Model_M`). Both came out of this method and the user approved both. Every character made here ends as **one skinned mesh of up to 12 388 triangles, dressed**, on the skeleton all characters share. Earlier methods are gone. Do not look for them in the Git history.

Apply the [project rules](../../../AGENTS.md). Hair and beards belong to [shadyport-hair](../shadyport-hair/SKILL.md), the other half of this system: it reads the head from the dressed scene made here. Skins, scars, tattoos and saved choices belong to [shadyport-customization](../shadyport-customization/SKILL.md). Speak to the user in European Portuguese.

## Read before you start

| Need | File |
| --- | --- |
| Shape a body or face, and judge it | [Shape](references/shape.md) |
| Clothes, textures, weights and the joined mesh | [Dress](references/dress.md) |
| Bring it into Unreal, or find why it differs there | [Unreal](references/unreal.md) |

## Rules from the user

- **Our own mesh, always.** Start from our licensed base and move its points. Other characters are only measured, in widths and depths. Never read, trace, fit to or copy their points.
- **Light.** 12 388 triangles for the whole dressed character without hair, near level. Quality comes from clean topology and good textures, not from more triangles.
- **Pictures first, one step at a time.** Show the body beside the previous one and stop. Continue after the yes. An approval covers that step only, and an approved version is never overwritten: save the next one under a new name.
- **Every character stands and moves like Raven.** Same skeleton, joints and animations. Arms never stand open.
- "Um pouco" means under 10%.
- Hush has no make-up. Raven is always Raven: face types are named by type, never by nickname.
- Jacket, mask and other finished clothes stay as they are unless asked.
- Work in `output/`, which git ignores. Send nothing to outside services. Commit only when asked. Stop only the processes you started.

## The method

1. **Measure.** `measure.py` prints widths and depths in centimetres. Compare with an approved character and decide each change as a number before moving anything.
2. **Sculpt.** Write a table like `data/hush-sculpt.json` and run `sculpt.py`. Four seconds a try. The skeleton follows the shoulders. **Show it and stop.**
3. **Light skin.** `light.py` removes the hidden inside of mouth, nose and eyes and spends 9 000 triangles by region, a third of them on the head.
4. **Layout and detail.** `skin_map.py` keeps the texture layout of the head, lays out the body again and bakes the sculpt into a normal map. **Show it beside the sculpt.**
5. **Dress.** Model the clothes on the light skin, then `cover.py` deletes the skin they hide. Whole feet go when there are shoes.
6. **Join.** `game_mesh.py` makes the one mesh with three slots and refuses anything the game cannot use.
7. **Armpits**, only for sleeveless clothes: `armpits.py`.
8. **Pose.** `pose.py` shows standing, walking and running as recorded in a match, and arms, elbows and squat. **Show it dressed.**
9. **Face types**, if wanted: `faces.py`, and `faces_follow.py` for the beards.
10. **Unreal.** `import_body.ps1`, then again with `-Levels`.

```bash
S=.agents/skills/shadyport-character; O=output/<work>; B="blender -b --factory-startup"
$B "<our base>.blend"     --python-exit-code 1 -P $S/scripts/sculpt.py   -- $O/<recipe>.json $O/sculpt.blend
$B $O/sculpt.blend        --python-exit-code 1 -P $S/scripts/measure.py  -- "Skin"
$B $O/sculpt.blend        --python-exit-code 1 -P $S/scripts/light.py    -- "Skin" "Eyes" $O/light.blend
$B $O/light.blend         --python-exit-code 1 -P $S/scripts/skin_map.py -- "Skin" $O/map.blend
$B $O/dressed.blend       --python-exit-code 1 -P $S/scripts/cover.py    -- "Light skin" "<cloth>,<cloth>" $O/covered.blend
$B $O/covered.blend       --python-exit-code 1 -P $S/scripts/game_mesh.py -- $O/<parts>.json $O/game
$B $O/game/<Name>.blend   --python-exit-code 1 -P $S/scripts/pose.py     -- $O/poses
$B $O/game/<Name>.blend   --python-exit-code 1 -P $S/scripts/faces.py    -- $S/data/hush-faces.json <eye x,y,z> $O/faces
```

Each script explains its arguments in its first lines. All of them read one skeleton per file and work in metres, Z up, face towards −Y, the character's left on +X. The tables were measured on one body; `Marks` in `body.py` finds the joints, eyes and crown of yours and moves the numbers there, so do not rewrite the tables for a taller or shorter character.

Our bases, sculpts and dressed scenes are private and stay outside the repository. If they are not where your notes say, ask the user.

## Before saying it is done

- Triangles, bones and influences printed by `game_mesh.py`, with no refusal.
- Looked at from the front, both sides, the back and three quarters, close up on eyes, nose, mouth and ears, and at five metres.
- Looked at in the match poses beside Raven or Hush, not only at rest.
- Say what was not tested: animation in a real match, distance levels, other clothes, frame rate, online.
