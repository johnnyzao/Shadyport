# Rennard Blitz · 911

White two-door coupe with the engine behind, luggage in the nose, black roof and a wing on the engine cover, without logos. Car 16 of the game, two seats. The integration and its tests are in `output/porsche-911/Notes.md`.

`Original.glb` was generated in Tripo from the approved pictures (task 881a0c9f-1783-4237-8e7a-96b23a83b61a). SHA-256 0179F69E42B46DC9167191004936830DC3964F86172AE8AB13C6D6293D0C0AFD. It is only a ruler: no triangle of it is in the car. The licence for external distribution remains to be confirmed, and so does the likeness to the real car.

`Rennard.blend` and `Rennard.glb` are for looking at. The game reads the FVC files in `Content/Shadyport/Fleet`.

## Rebuilding

The lines are in `Tools/Atelier/CarBody/cars/rennard/`. The first command builds, checks, keeps the undressed files in `Plain/` and lets [the shared surfaces](../Surface/README.md) write the textured ones in `Content/Shadyport/Fleet`. The second refreshes the editable copy:

~~~powershell
python -B Tools/Atelier/CarBody/build.py rennard --install
blender -b --factory-startup -P Tools/Atelier/CarBody/export.py -- rennard output/rennard-body/carfleet Assets/Vehicles/Rennard
~~~

## Body

| | LOD0 | LOD1 | LOD2 |
| --- | ---: | ---: | ---: |
| Triangles | 57 324 | 38 558 | 25 654 |

4.54 m long, 2.02 m wide with mirrors, 1.30 m high, 2.45 m between axles. Nine moving parts: body, four wheels of two sizes, front lid, two doors and an engine cover that carries the wing. Five more in the engine bay.

## Validation, 22 December 2026

- `python -B Tests/rennard_uv.py`: passes.
- `python -B .agents/skills/shadyport-vehicles/scripts/look_for_holes.py rennard --fleet output/rennard-body/carfleet --known Tools/Atelier/CarBody/cars/rennard/known.txt`: nothing beyond the accepted places.
- Seen in Blender from every side, from below, with everything open and in the three levels.
- `Tests/Rennard.ps1` in Unreal Development: see the results in `output/porsche-911/Notes.md`.

## Shared surfaces, 22 December 2026

The car wears the [shared surfaces](../Surface/README.md) in its four levels, main and bay. `Plain/` holds the undressed car, identical to the accepted files. The finish of each slot is in `../Surface/cars/rennard.json`:

- Carbon on the wing, sills, splitter and rear diffuser. Gloss on the black roof, lamps and louvres. Plastic on the window frames, grilles, lining and floor.
- Leather on the seats, dashboard and steering wheel, suede on the seat inserts, carpet on the luggage floor, metal on the wheels, exhausts and mirror glass.
- `Bay7C828A` is two things: brake discs, centre nuts and engine fins, and also the drawn joints of the bumpers. As metal the joints glinted in broken dashes on the dark colours and red, so they are plastic. The `places` block of the same finish file gives the engine and the wheels their own finish for a shared colour, without touching the geometry: discs, nuts, engine fins, block and struts are metal and the dark cover plastic. Seen in Blender only, not yet in the game.

Sections go from 83 to 17 in the body file and from 15 to 5 in the bay, panes apart. Triangles and normals are the same.

Checked without the game, on the installed files: `python -B Tests/rennard_uv.py` (reads `Plain/` and also runs `dress.py rennard --check`) and `look_for_holes.py rennard`, 0 holes and 0 specks before and after dressing.

Seen in Unreal Development before `Bay7C828A` changed from metal to plastic: the five colours, worn glass and tyres, and the modes Details, Panels, Tyres, Far, Steer and Bay of `Tests/Rennard.ps1`. Steer and Bay started within seconds of that change, so they may already show it. Paint covers only the body, and the far view has the same colours. The wheels look darker than undressed.

Not seen or measured in the game, because the player asked to keep it closed:

- The plastic joints, and the engine finishes by place.
- Draw calls and GPU time against the undressed car: `python Tools/RunTest.py -n 4 -- Tests/CarSurface.ps1 -Car rennard -Compare`.
- The modes Drive and Sides, so doors in use alone and with two players, and Cargo.
- Whether the pale strip on top of the sill, seen from behind and clearest on black and midnight blue, was there before the surfaces.
