# Bay equipment · study 01

[Inspection and collection](../../Assets/Equipment/Revision-01/index.html#ripple) · [CSV inventory](../../Assets/Equipment/Revision-01/inventory.csv) · [Kit for Unreal 5.9](../../Assets/Equipment/Revision-01/kit.zip)

**Art approved by the player · 20 of 20 · 12 December 2026.** [Revision 02](Equipment-02.md) replaces the initial uses and opens a separate decision on each rule. This page preserves the original study. The list gathers 20 equipment proposals without weapons. All the models are original static studies. The collection starts from the five types of carrier and the radio that exist in the Fitting Room. The new meshes are independent of those versions. The entries and uses below do not change the match.

## C2 · Matte clay direction

At each distance something different should be recognisable. From afar, the Mareta's blanket or the outline of the Barra's shoulders. Halfway down the street, the loops and the pockets. Up close, the ceramic of the Norteiro or the sardines of the Conserva. Repeat the tile diamond sparingly. Avoid large areas of mint and coral that confuse the teams. Reserve bright yellow for the game bag.

Rarity measures the visual singularity of the proposal. A common is an everyday object, with a function that is easy to guess. An uncommon stands out by its construction or its material. A rare adds compartments or instruments specific to a trade. An epic changes the outline in a striking way. A legendary receives workshop craftsmanship or an exclusive local motif. The rarity colour appears on the sheet. Capacity, attributes, frequency of appearance and economy remain open.

## Application to the open Bay

The [game direction](../OpenBay.md) lets the same piece be tried in different profiles. In the first test, the Civilian takes the Giro with the package between the bank and the wharf. The Police officer combines the Turno with the Escuta radio. The Thief uses the Bica for personal effects, leaving the yellow bag visible until boarding the ferry. These are combinations for visual reading. No backpack replaces the extraction bag, the keycard or the package. Locking equipment by profile is not proposed.

## List for review

| Piece | Type | Rarity | Use under study |
| --- | --- | --- | --- |
| [Mareta](../../Assets/Equipment/Revision-01/index.html#ripple) | Canvas backpack | Epic | Carry supplies to cross the Bay. |
| [Bica](../../Assets/Equipment/Revision-01/index.html#bica) | Shoulder bag | Common | Carry the essentials close to the body. |
| [Vazante](../../Assets/Equipment/Revision-01/index.html#ebb) | Dry bag | Uncommon | Keep the cargo dry by the wharf. |
| [Giro](../../Assets/Equipment/Revision-01/index.html#spin) | Courier backpack | Rare | Separate packages from personal items. |
| [Calafate](../../Assets/Equipment/Revision-01/index.html#workshop) | Tool case | Legendary | Carry the team's repair material. |
| [Lota](../../Assets/Equipment/Revision-01/index.html#fishmarket) | Work vest | Common | Keep small objects at the waist. |
| [Barra](../../Assets/Equipment/Revision-01/index.html#harbor) | Flotation vest | Uncommon | Support crossings in the water. |
| [Turno](../../Assets/Equipment/Revision-01/index.html#shift) | Load vest | Rare | Organise consumables by pocket. |
| [Vigia](../../Assets/Equipment/Revision-01/index.html#capstan) | Protective vest | Epic | Protect the torso in collisions in the Bay. |
| [Ribeira](../../Assets/Equipment/Revision-01/index.html#tile) | Regatta vest | Legendary | Identify the crew in the harbour regattas. |
| [Facho](../../Assets/Equipment/Revision-01/index.html#torch) | Hand torch | Common | Light dark passages. |
| [Volta](../../Assets/Equipment/Revision-01/index.html#turn) | Wharf rope | Uncommon | Help a teammate climb onto the pontoon. |
| [Escuta](../../Assets/Equipment/Revision-01/index.html#phone) | Wharf radio | Rare | Communicate a meeting point to the team. |
| [Estiva](../../Assets/Equipment/Revision-01/index.html#jack) | Repair case | Epic | Put a car back on the road. |
| [Norteiro](../../Assets/Equipment/Revision-01/index.html#navigator) | Pocket compass | Legendary | Guide the team to the ferry. |
| [Fonte](../../Assets/Equipment/Revision-01/index.html#jug) | Canteen | Common | Catch your breath during a break. |
| [Dobra](../../Assets/Equipment/Revision-01/index.html#bandage) | Bandage | Common | Treat minor wounds. |
| [Conserva](../../Assets/Equipment/Revision-01/index.html#can) | Fish market ration | Uncommon | Restore energy between runs. |
| [Posto 9](../../Assets/Equipment/Revision-01/index.html#aid) | First-aid pouch | Rare | Help a wounded teammate. |
| [Meia-noite](../../Assets/Equipment/Revision-01/index.html#teapot) | Coffee thermos | Epic | Share coffee during a team break. |

## How to decide

In **Inspection**, rotate the piece and choose **Approve** or **Reject**. Use **Undo** to withdraw the decision. A note can stay pending. In **Collection**, filter by category, rarity or decision and export the JSON to carry the choices over. The CSV in the header is the starting inventory. In the Collection, "CSV with decisions" joins each piece to its verdict and notes. The browser stores the decisions locally, by origin. The JSON is the copy that can be reimported on another device.

Before integration, validate the chosen pieces on Manny and Quinn in the three city profiles and with the training uniforms. Check the shoulders and the straps while running, the visibility of the bag, the intersections with the Tidal GT seat and the legibility in motion. Define rules and a geometry budget for each approved piece. There are no sockets, game collisions or network tests in this study.


## Proof of reproduction

Kit SHA-256 `FF596530E2DEE334607C7C21D1192079D28EA70B5C6B5D2FD0FDDAB0BCEE397E`. The repeat test used the extracted ZIP, the PECAS variable with the value ripple and the additional `-Multiprocess` argument in UnrealEditor-Cmd so as not to wait for the SDK validation queue of other builds. All 26 views came out again in Unreal 5.9. The largest mean absolute error in the RGBA channels of the WebP files was 0.164 out of 255. The files are not binary identical. The 20 GLBs reopened in Blender 4.5.15. The study meshes have between 7 004 and 66 536 triangles, before optimisation for the game.
