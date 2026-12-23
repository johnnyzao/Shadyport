# Shared car surfaces

The player approved the look on the Lambo on 22 December 2026 and it is the normal car of the game. The other nine cars follow, one at a time. A car is dressed when it has a file in `cars/`.

One texture array (`TA_CarSurface`, 512 px, ten finishes) and one material (`M_CarSurface`, one texture sample) dress the whole car. The vertex colour carries the colour in RGB and the finish in alpha, so every part except paint and glass is a single section.

| Slice | Finish | Slice | Finish |
| --- | --- | --- | --- |
| 0 | plastic | 5 | brushed metal |
| 1 | carbon | 6 | gloss lacquer |
| 2 | suede | 7 | carpet |
| 3 | leather | 8 | tyre tread |
| 4 | rubber | 9 | body paint |

Each slice holds the normal in RG (DirectX), roughness in B and shade in A, where 0.5 leaves the colour alone. Everything is procedural, with no outside sources. VibeTextureDesigner was not used: the finishes are tileable and no wear is painted.

The loader knows a dressed face by its U, 100 or more. Undressed files still load as before, so each car can change on its own.

All ten cars left these surfaces on 23 December 2026: each has a texture of its own, made by `Tools/Atelier/CarBody/game_car.py` and brought in by `atlas_material.py`. `dress.py <car> --out` is still used to know the finish of each face, so the files in `cars/` stay.

## Rebuild

1. `python -B Assets/Vehicles/Surface/surface.py` makes the maps.
2. `python -B Assets/Vehicles/Surface/dress.py lambo` reads the undressed car in `Assets/Vehicles/Lambo/Plain` and writes the game files in `Content/Shadyport/Fleet`. Geometry and normals stay identical and it stops if they do not. The finish of each slot is in `cars/<car>.json` and the scale in centimetres is the table at the top of `dress.py`.
3. Run `material.py` with the Unreal Python commandlet and `-AllowCommandletRendering`.

## Colours

White, black, grey, midnight blue and red, for every dressed car. White is the vertex colour of the paint. The others are the instances `MI_Coat_*`, which change the colour and keep the paint surface. The list is `AShadyportCar::Coats` in `ShadyportPlayableFleet.cpp` and the same values are in `material.py`: change both.

The player picks the colour in the garage of the base with left and right, or by clicking. It travels as `?Coat=` and the car replicates it as `Coat`. Each car ordered in the TestZone comes in the next colour. The colour is not kept after the game closes, like the chosen car.

## Dress another car

1. Copy every level from `Content/Shadyport/Fleet` (`<car>`, `LOD1` to `LOD3` and the same for `Bay`) to `Assets/Vehicles/<Car>/Plain`. From then on that folder is the source of the car's tools.
2. Write `cars/<car>.json` with the finish of every slot. When a colour means something else in the engine and luggage file (`bay`), on its struts (`strut`) or on the wheels (`wheel`), add it under `places`. Then run `dress.py <car>` and `dress.py <car> --check`.
3. Point the default `--fleet` of `Tests/<car>_uv.py` and the paths in `Tools/Atelier/CarBody/cars/<car>/fit.py` to the undressed folder.
4. Look at it with `python Tools/RunTest.py -n 1 -- Tests/CarSurface.ps1 -Car <car> -Coat 0..4` and `-Worn`. Its doors are covered by `Tests/Auroch.ps1 -Car <car>` in the modes Panels, Drive and Sides (`-Doors` only opens the Lambo). Measure it with `-n 4` and `-Compare`.

## Measured on 22 December 2026

Eight parked Lambos in the TestZone, 1280 x 720, Development, two alternated runs each, nothing else from the test queue open.

| | Current | Textured |
| --- | ---: | ---: |
| Draw calls in the frame | 1981 | 565 |
| GPU median, ms | 4.35 and 4.20 | 3.72 and 3.74 |

Marina, same view with `-FIXEDSEED`, two alternated runs each: 2962 draw calls down to 1873, GPU 10.70 and 10.83 ms before, 11.53 and 10.42 ms after, a tie. Porto and Gaia: not measured. The only attempt had another Unreal drawing at the same time and does not count.

`LAMBO_CHECK` and the door test pass with the textures and the colours on.

The player approved the ten cars on 22 December 2026. No automated run covers yet: colour between two players (`Tests/fleet_network.py` checks it), a packaged build, Porto and Gaia, and draw calls and GPU time of the other nine cars.

## Known limits

- The rims lose the Tripo atlas (three 2048 maps, of which they use 4%) and become two plain colours, metal and red caliper. The hub cap and the brake disc lose some detail.
- `look_for_holes.py lambo` accepts three places in `known.txt` where the red brake caliper shows between the spokes. `Tests/lambo_uv.py` checks the undressed car and then that the game files are the same solid with a finish in every face.
- The Lambo still has no lower levels of detail.
- A new paint set on the `paint` slot is a flat palette material. It covers the paint surface instead of tinting it.
- `-LamboInspect=<run> -LamboRow=8` parks eight cars and logs draw calls and GPU time as `LAMBO_ROW`. `-LamboWorn` breaks every window and the tyres of one side, `-LamboPaint=sea` changes the paint. All of them also run in the two cities.
