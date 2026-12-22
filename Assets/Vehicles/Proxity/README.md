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

## Shared surfaces, 22 December 2026

The game files are dressed with the [shared car surfaces](../Surface/README.md). `Plain` holds the eight undressed files, identical to the accepted car, and is the source of the tools. The finishes are in `../Surface/cars/proxity.json`. There is no `rim` or `amber` slot.

| Finish | Where |
| --- | --- |
| paint | body, doors, roof ribs |
| plastic | bumpers, mouldings, mirrors, handles, wheel wells, cabin lining, bulkhead, cargo panels |
| leather | dash, seat bolsters, steering wheel, red trim |
| suede | seat centres, door inserts |
| rubber | tyres, seals, floor mats, cargo floor |
| metal | steel wheels, struts |
| gloss | lamps, displays, number plates, mirror glass, bright trim |

The `places` block of the same finish file gives the engine and the wheels their own finish for a shared colour, without touching the geometry: the engine cover and ribs are plastic, the rails and struts metal, the red cap gloss. Seen in Blender only, not yet in the game. In the cabin the centre screen and the vents still share the suede of the seat centres (`Bay414D59`). The cargo floor is brown and has no wood finish to use.

Checked without opening the game:

- `Tests/proxity_uv.py` reads `Plain`, passes in LOD0 to LOD2, and also runs `dress.py proxity --check`: 126 212 dressed triangles in eight files, the same solid as before.
- `look_for_holes.py`: 0 holes and 0 specks in LOD0. LOD1 and LOD2 give exactly the same findings before and after.
- Surfaces, panes apart: 88 to 23 in the main file and 15 to 5 in the bay. This counts slots in the files. It is not a draw call measurement, because the loader already merged the flat colours.

Not done, the user asked for the game not to be opened: the five colours, broken glass and tyres, the doors (`Panels`, `Drive`, `Sides`), the far view, the other modes, the parked van of the missions, and draw calls and GPU time before and after. The parked van loads the same files through the same loader, but nobody has looked at it dressed.
