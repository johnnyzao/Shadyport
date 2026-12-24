# Drawing a cut

The library is [locks.py](../scripts/locks.py), checked by rebuilding the approved Wolf cut with zero difference. The smallest complete cut is [example_cut.py](../scripts/example_cut.py), a technical example and not an approved hairstyle.

Centimetres, Z up, face towards −Y. Azimuth 0 is the front, 90 the character's left, 180 the back. `head.crown` is the top of the skull, `head.E` a centre inside it. Write heights from the crown, never as fixed numbers: Raven's crown is at 173.2 cm and Hush's at 182.8.

## Two ways to make a lock

- `cut.throw(root, direction, length, off, width, …)` grows from the root and falls over the head by its own weight. Good for loose, layered hair. `flick` turns the tip out, `up` lifts the root, `grav` pulls down.
- `cut.draw(points, off, width, …)` passes through the points you choose, held at the heights in `off` over the skin. Good for fringes, combed hair, bobs and buns. `free=0.` lets the drawn place win where the hair leaves the head.

| Setting | Meaning | Usual value |
| --- | --- | --- |
| `off` | height over the skin | closed layer .3 to .5, body .8 to 1.4, top 1.6 to 2.5 |
| `width` | width in cm | `WIDE` 2.5 to 4, `MID` 1.2 to 2.4, `THIN` .7 to 1.4 |
| `rw` | share of the width at the root | .2 to .35 at a part, .6 to .75 inside a layer |
| `seg` | divisions along | 6 for a short nape, 11 to 13 over the crown |
| `m` | points across | 3, or 2 where flat and hidden |
| `ar` | arch across, as a share of the width | .16 for loose hair, .045 to .07 close to the scalp |
| `tw` | width of the tip | below 1 for tapered ends |
| `vf` | share of the painted sheet used along | below .5 keeps the frayed tip out of a tucked end |
| `centre` | centre of a ball of hair, such as a bun | the middle of the ball |
| `always` | kept in level 1 | locks that close a gap |

## Order that works

1. **Hairline.** An even function of the angle, the same on both sides, without jumps. Start roots slightly inside the painted scalp or its shade.
2. **Closed layer**, wide and flat, overlapping by about half a lock. No skin may show through it alone.
3. **Body**, higher, with neighbours at alternating heights.
4. **Top**, narrower locks between the wide ones. They give the look of many strands.
5. **Short roots** across the ends of a part or whorl, where bare scalp shows first.
6. **Few loose locks** to break the outline. If one reads as a mistake, remove it.

The Wolf cut: nape, lower back, middle, crown around the whorl, the part, a drawn curtain fringe, locks before the ears, 14 loose ones. The bun: hairline to tie in three layers, then a closed ball with a coil over it.

Every approved cut is in [recipes](../recipes/) with the head it was drawn on, and [cuts.md](cuts.md) says which file makes which. Read the closest one for the way it is built and copy it to `output/`. Its numbers belong to that head. `python recipes/check.py <new folder>` rebuilds all fifteen in about a minute.

## Faults and their causes

| What you see | Cause | Fix |
| --- | --- | --- |
| Dashed or dark patches between locks | two locks at the same height | alternate `off` by .1 or more, and give the two sides of the head different heights |
| Slits of skin near the scalp | arched edges sink under the skin | `ar` .045 to .07 in the low layers |
| Hole over or behind the ear | the last long lock curves away and nothing lies inside the curve | shorter locks nested in that curve, following it |
| Tufts standing up at the temple | a repair crossing the direction of its neighbours | follow the neighbours, root at height .1, `rw` .4 |
| Dark furrows at the back | long locks fan out and leave a valley | two to four locks laid along it, just under the top layer, with `always=1` |
| Saw edge along the hairline | roots start outside the painted scalp | move the line about .4 cm inwards and lower the root |
| Lock floating beside the face | it starts on the skin | root it about 2 cm inside the hair and gather it before it falls |
| Helmet | one length all round, locks parallel | vary length by angle, taper the tips, turn the ends inwards |
| Step at the back of a long cut | the inward pull under the ears | `Cut(…, pinch=.02)` |
| Forehead looks tall | low crown or high fringe | fringe lower and further from the face, crown a little higher |
| Flat colour, no depth | layers too close together | more height between layers. The export bakes the open air around each point |

`cut.check()` lists roots off the scalp and the share of surface under the skin. The approved Wolf measures 16% there, because edges are tucked in on purpose, so compare with that number and trust the pictures.

## Lighter levels

- Level 1 keeps **every** lock and only loses divisions. Dropping a fifth of them opened holes over the ears at once.
- Lowering the top locks to hide a floating outline puts them level with the layer below and makes dark patches. Add divisions over the crown instead.
- Levels 2 and 3 keep about half and a quarter of the locks, wider, flatter and a little higher, because a flat strip cuts the corner of the skull.
