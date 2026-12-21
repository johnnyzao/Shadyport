# Drawing the body

`car.py` describes one half. Curves are `spline` through few points or `soft` for rounded corners. A point per centimetre copies the noise of the scan.

## What a car defines

| Name | Meaning |
| --- | --- |
| `SEAM`, `ENDS` | The curves where the side, top, front and rear sheets meet, and which ends coincide |
| `LINES`, `LOOPS` | Open and closed drawn lines of each sheet, with the spacing of their points |
| `CUT`, `shut` | Panel gaps. Their points must be the same in every level |
| `CRE` | Creases, the only places where the surface may break inside a region |
| `classify` | Region, slot and part of every face |
| `LAM` | Stiffness of each region. Higher is smoother and further from the scan |
| `wall`, `valid`, `settle` | Steps between depths, places where the scan must be ignored, corrections |
| `GRID`, `NARROW`, `EXACT_SEAM` | Options: cell size, data for narrow strips, exact seams. Use the last two in new cars |

## Rules learned the hard way

**Lines**
- Every change of colour or region runs on a drawn line. The builder reports the ones that do not, and they are the teeth.
- Two lines never run almost parallel within 2 cm. Make them one or move them apart.
- Closed areas run past the centre line, so that their edge never lies on it.
- Where the scan has little data, draw the profile: splitter, sill, arch leg. Do not let the solver extrapolate.

**Creases**
- A crease ends on a border or fades out inside another region. Ending it in the middle of a smooth panel leaves a glint.
- Keep it away from the seams and do not let it cross a gap at a shallow angle. Both make ripples.
- A crease that the real car does not have is noise. Leave it out.
- A crease bends the skin and never cuts it. Where one part overhangs another, such as a shoulder over a door or the shelf of a bumper, the part behind is hidden from its sheet and the surface jumps. Draw a short ramp under the overhang in `settle`.

**Seams between sheets**
- Both sheets use the same 3D points. Never weld two approximate curves afterwards.
- The normal on the seam is the equal average of both sheets, not weighted by area. With area weights the light trembled along the pillar and the haunch.
- Keep mirrors out of the seam samples, or the pillar bulges.

**Faces**
- Decide the side of a face by the axis of its sheet. A noisy normal turned some around and left black triangles.
- Take normals from the smooth surface. Never average them across a crease or a region border, and never copy them from the scan.
- The game culls back faces. Give the fixed skin and the glass a reversed inner side at the same position. A lining 2 cm inside pierced the tight folds.

**Panels and openings**
- Gap of about 0.24 cm, folded edge, first 0.9 cm of the fold in body colour.
- Line every opening: jambs, bays and wheel wells. In the bays go inwards first and down after, because the wheel well is right beside them.
- Cut the end of every added solid straight and continue it into the body. See [closing](closing.md).
- Keep arch lips outside the tyre radius plus steering clearance. Join lip and well with a dark collar.

## Reading the output

`mesh.py` reports faces, slivers, cracks, borders that are not drawn and edges with more than two faces. Good values for one half are those of the Lambo: 6 590 faces, 85 slivers and no edge with more than two faces. Undrawn borders come with their place: look at each once. `cracks` also counts points on straight edges, which leave no gap. Real tears are drawn together or patched, each with a line in the output, and the build stops if one stays open.

`fair.py` prints `CREASE JUMP` with the number of cells, the height and the place in the sheet. Zoom on each one. One to three cells beside a dark part are usually harmless. A row of them is a line of teeth: 43 cells of 10 cm at the Lambo's side intake were visible, although every test passed.

Change one thing, rebuild only the affected sheets and compare the same view. A new glint after a fix usually comes from the end of the line that was just moved.
