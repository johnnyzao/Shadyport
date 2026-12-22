# Taking in a 3D car

## 1. Accept the file

Keep the untouched file as `Assets/Vehicles/<Car>/Original.glb`. Record who supplied it, how it was made, its SHA-256 and the licence, or that the licence is still to be confirmed. Every paid or uncertain Tripo operation needs its own authorisation from the player.

When generating, ask for shape and not finish: several views of the approved concept, highest density, no parts and no low-poly option. Texture is useful only to see where the colours change. Doors closed, wheels straight, plain background.

A game mesh from someone else's game is never a source.

## 2. Measure

```powershell
python -B Tools/Atelier/CarBody/intake.py Assets/Vehicles/<Car>/Original.glb output/<car>-body --length <cm>
```

Use the real length. Add `--width` and `--height` if the generator distorted the proportions, `--forward` if the nose points elsewhere and `--flip-side` if left and right are swapped. A source of five million triangles takes about a minute.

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

A generated car has no usable cabin or wheels. Take the cabin of a similar car of ours and fit it. Model or adapt the wheels, with a separate tyre slot, and never use wheels fused to the body.

## 5. Register a new car

A rebuilt car needs no code. A new one does, and the arrays must grow together:

- `ShadyportCar.h`: garage range and special variants. IDs 0 to 6 are retired: never reuse them, and add the new car after the last one.
- `ShadyportPlayableFleet.cpp`: name, slug, default paint, class, boot distance and collision shapes.
- `ShadyportFleetMeshes.cpp`: part count, levels of detail and pane tags. The drawn cars load LOD1, LOD2 and the far LOD3 (`Tools/Atelier/CarBody/far.py`), whose small colours are merged into `M_FleetTint`. `-FleetClassic` turns the far level off for comparison.
- Ride height, driving pose, seats, side doors, shop, admin list and the translation table. Search for `IronhornVariant` and `LastGarageCar`.
- Name: a maker and a nickname, no real model names. The user chooses it. The engine sounds are found by it: `Content/Shadyport/Audio/Engines/<Name_With_Underscores>_<Layer>`, imported with `Tools/Audio/import_car_motors.py`, so renaming a car renames them.
- Garage picture: `Content/Shadyport/Fleet/Studio/car<ID+1>.bgra`, made by `Tests/GarageStudio.ps1`.
- `Tests/<car>_uv.py`, copied from the nearest car.

A longer table cannot go through Live Coding. It needs a normal build and a new game session. Read `shadyport-driving-tests` before touching the driving profile.
