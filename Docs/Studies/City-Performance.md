# City performance · 20 December 2026

Study interrupted at the user's request, to be resumed later. No fix was applied.

## Requirement

The game has to be very light, with simple graphics even with everything at maximum. Proposed target, still to be confirmed: 60 fps at 1080p on a GTX 1050 Ti.

## Measurements

Development build through the editor, 1080p, maximum quality, no fps limit, one player, RTX 3060 Ti and Ryzen 7 7800X3D. Fixed 60 Hz step, with the cost of each frame in real time. No shooting, police or other players.

| Car route | Median | p95 | Below 60 fps |
|---|---|---|---|
| Porto/Gaia, bridge | 9.7 ms | 12.2 ms | 0.3% |
| Porto/Gaia, island | 8.0 ms | 10.3 ms | 0.1% |
| Marina, avenue | 12.7 ms | 16.8 ms | 5.6% |
| Marina, island loop | 8.7 ms | 13.2 ms | 1.0% |

The limit is the graphics card. The game's processor work takes about 3 ms. The worst view is the west entrance of Marina, near (-398, 1025).

## Suspects, not yet proven

- TSR: about 3.5 ms. At maximum quality the history runs at 200%, meaning it reconstructs 1080p at 4K.
- Sun shadows: up to 4.5 ms in the worst view. The distance is set to 1600 m.
- Herbário trees: 45 684 triangles each, 664 in Porto/Gaia and 986 in Marina, more than 97% of the triangles in the maps. `r.ForceLOD` did not change the times, but the scenery uses HISM, so it still has to be repeated with `foliage.ForceLOD` or by hiding them.

## Resuming

Compare in a single launch, standing still at the worst view, TAA, FXAA, TSR at 100%, shadows at 800, 400 and 240 m and light or hidden trees. Measure with no other Unreal open. Apply first whatever comes out the same in the images.
