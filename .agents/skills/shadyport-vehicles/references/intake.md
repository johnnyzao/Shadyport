# Taking in a 3D car

## 1. Accept the file

Keep the untouched file as `Assets/Vehicles/<Car>/Original.glb`. Record who supplied it, how it was made, its SHA-256 and the licence, or that the licence is still to be confirmed. Every paid or uncertain Tripo operation needs its own authorisation from the player.

Before generating, look up length, width, height, wheelbase, tracks and tyre size on several pages. Check that they belong to the exact version, and whether the width includes mirrors. Tyre diameter is rim inches x 25.4 + 2 x width x aspect ratio. Look for a real photo of the rear: four cars were built without one, and their likeness there was never checked.

**New cars are white, from the picture to the game**, whatever the colour of the photo. No logos and blank plates.

Measure the approved picture in pixels before spending. The first Golf came 4.5% too narrow, although the prompt had the exact ratios. When generating, ask for shape and not finish: several views of the approved concept, highest density, no parts and no low-poly option. Texture is useful only to see where the colours change. Doors closed, wheels straight, plain background.

A game mesh from someone else's game is never a source.

## 2. Measure

```powershell
python -B Tools/Atelier/CarBody/intake.py Assets/Vehicles/<Car>/Original.glb output/<car>-body --length <cm>
```

Use the real length. Generated cars usually come distorted: the Golf was 5.3% narrow and 3.5% tall, the Supra had its axles 4 cm short. Measure the body without mirrors, handles and aerial, then add `--width` and `--height`. Scaling the axes apart makes the wheels oval, so model them as true circles with the real tyre. Add `--forward` if the nose points elsewhere and `--flip-side` if left and right are swapped. A source of five million triangles takes about a minute.

Read `report.json` before drawing:

- **Size and axles** against the real car. Wrong proportions here are wrong for ever.
- **Left and right difference.** Below 0.3 cm the halves are averaged safely. Much more means that one side is bad: decide which before continuing.
- **State of the source mesh.** Open edges do not matter. Nothing of it is kept.

Look at the relief sheets. If a panel is so noisy that its lines cannot be read, the shape is not good enough: ask for a better source instead of inventing.

## 3. Separate

Create `cars/<car>/separate.py` with `NAMES` and `solid(name, x, y, z)`, true for the points of each solid. Repeat only the sheets with:

```powershell
python -B Tools/Atelier/CarBody/intake.py again output/<car>-body --separate Tools/Atelier/CarBody/cars/<car>/separate.py
```

Repeat until the sheets show only skin. Tyres seen under the bumpers, mirrors at the pillar and the blades of the grille are the ones usually missed. The solids stay in `separate.npz`. Each one is either simplified with `detail.solid`, when it is a rounded shape that stands alone, or modelled again from its measurements, when it is a flat blade, plate or strip. Before using one, pass gate 1 of [closing](closing.md): which way it faces, where it is open, and what crumbs came with it. In the Lambo all five solids arrived inside out.

Put the final command in `cars/<car>/measure.py`, so that the whole car can be rebuilt from the original.

## 4. Draw and build

Write `car.py` following [drawing](drawing.md), then `extras.py` for the solids and `fit.py` for what the game needs: parts with pivots, wheel wells, linings, cabin, wheels and bays. Copy the structure of the nearest existing car and replace the numbers.

Read the notes of the nearest car in [game](game.md) before the first line: number of doors, end of the engine and kind of lid decide the parts.

A generated car has no usable cabin or wheels. Take the cabin of a similar car of ours and fit it. Model or adapt the wheels, with a separate tyre slot, and never use wheels fused to the body.

## 5. Put it in the game

Follow [game](game.md): tables, parts, glass, seats, tests, engine sound and name.
