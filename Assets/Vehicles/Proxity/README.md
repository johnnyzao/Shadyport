# Proxity Hauler · Van

Panel van, slug `proxity`, made to take the place of the Wharf. White, without logos. In the game as car 17 since 22 December 2026, in the place of the Wharf, which left the game. The cargo missions and the parked van event use it.

`Original.glb` was generated in Tripo from the approved picture on 21 December 2026 (45 credits, authorised by the user). SHA-256 1782C13CC27B0057C3BA3F4AFE93F32F1CDD9AA56BF8602ED7F028AB1553EBFC. It is only a ruler: no triangle of it is in the mesh. The licence for external distribution remains to be confirmed, and so does the likeness to the real van.

`Proxity.blend` and `Proxity.glb` are copies for looking at. The game reads only the FVC files in `Content/Shadyport/Fleet`.

| | LOD0 | LOD1 | LOD2 |
| --- | ---: | ---: | ---: |
| Triangles | 55 017 | 37 094 | 24 495 |

Twelve moving parts: body, four wheels, bonnet, two front doors, two sliding doors and two rear leaves. Five more in the engine bay. Two seats, bulkhead and empty lined cargo room.

The lines are in `Tools/Atelier/CarBody/cars/proxity/`. How to bring it into the game is in `output/proace-city/Notes.md`, a local file.

## Validation, 22 December 2026

- `Tests/proxity_uv.py`: parts, pivots, tyres and door movement pass in the three levels.
- `look_for_holes.py`: no holes or specks in LOD0 beyond the accepted ones in `known.txt`. LOD1 and LOD2 each still have 9 marks of 2 to 11 cm2, nearly all lining seen through the shut lines of the leaves and sliding door. In LOD2 two of them (1.7 and 2.7 cm2, headlamp corner and front bumper) show the background. Left as they are because these levels are only drawn from afar.
- Renders from outside, below and with everything open were reviewed in Blender.
- In Unreal Development, `Tests/Proxity.ps1`: every mode that applies passes, alone and with two players. The four cargo doors stayed in step on both machines in every frame of the `Cargo` mode.
- At 13 to 45 m, where the lower levels are drawn, no background shows through.
- `STEERING` still prints FAIL for the fingers on the rim (about -1.9 cm), the same as the other cars with this steering wheel.
- Not tested: packet loss, a packaged build and the opinion of a player.
