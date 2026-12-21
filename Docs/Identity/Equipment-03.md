# Bay equipment · revision 03

**Final approval.** The five backpacks of this revision were approved for the Bay. The [trade guide](../Economy.md) replaces the earlier hypotheses about acquisition and dropping. The description below records the original study.

[Compare the backpacks](../../Assets/Equipment/Revision-03/index.html#ripple) · [Inventory and decisions](../../Assets/Equipment/Revision-03/inventory.csv) · [Studio kit](../../Assets/Equipment/Revision-03/kit.zip) · [Previous revision](Equipment-02.md)

On 12 December 2026, the player approved revision 02 with a request for finishing work on the five backpacks. The Dobra bandage keeps the approved version (it left the game on 20 December 2026). The five pieces keep their colours and general construction. **Before** and **Now** compare the two generations at the selected angle. The images are Unreal 5.9 captures. The framing adapts to the new volumes, so there may be small differences in apparent scale.

| Model | Where to see the difference |
| --- | --- |
| [Mareta](../../Assets/Equipment/Revision-03/index.html#ripple) | The blanket gained two selvedges. On the flap and the pocket, the topstitching follows the fold of the fabric. The straps have holes and loops. |
| [Bica](../../Assets/Equipment/Revision-03/index.html#bica) | Two leather pulls run on the oblique zip. The stitching follows the flap and, at the back, the pass can be seen sticking out of the pocket. |
| [Vazante](../../Assets/Equipment/Revision-03/index.html#ebb) | The welded seam follows the curve of the bag. Two loops hold the rolled mouth. The graduation runs down to the rubber base. |
| [Giro](../../Assets/Equipment/Revision-03/index.html#spin) | The delivery note fits into a piped pouch. The fastenings have cross stitching and the front pocket has blue topstitching. |
| [Calafate](../../Assets/Equipment/Revision-03/index.html#workshop) | Copper corner pieces protect the wood. The rivets hold the crosspieces and small notches mark the compass rose. |

## Selection and movement

The list keeps the 20 visually approved pieces. 18 remained selected. The Facho and the Volta are in reserve, outside the load, the suggested sets and the planned implementation. The remaining design conditions of revision 02 are still valid.

To put on the vest or apply a heal, the rarity of the piece being used determines whether the player needs to stop. Below epic, the application requires standing still. An epic or legendary allows walking, without running. The rule ends with the application. It does not apply to normal locomotion with the vest on. An epic vest does not make a common bandage usable while walking.

| During the application | Current items |
| --- | --- |
| Standing still | Lota, Barra, Turno, Dobra, Posto 9 and Conserva |
| Standing still or walking | Vigia and Ribeira |

The Conserva requires stopping to eat. The gradual recovery continues in movement after eating. No epic heal was created. The rarity of the Dobra and the Posto 9 stays the same. The Turno reduces the time of the first two applications of the Dobra, but does not allow walking during the heal.

## Scope and reproduction

The gallery lets you try the movement rules in the comparison of heals and check the condition when choosing the vest. The simulation is local. Code, playable inventory, collisions, profiles, health regeneration and network were not changed. The five GLBs are study models, not yet simplified for the game or fitted to the characters.

The [Blender generator](../../Assets/Equipment/build_models.py) and the [inventory](../../Assets/Equipment/inventory.json) are the sources of revision 03. Use Blender 4.5 in the background on a copy of the folder or follow the kit instructions. The PECAS variable can limit the process to `ripple,bica,ebb,spin,workshop`. The kit contains the FBX files, the palette, the M_Clay material and the scene configured by script. The file LEIA-ME.md describes the steps. The full version offers 24 views per turn plus profile and top. The side one has 12 views per turn plus profile and top.

