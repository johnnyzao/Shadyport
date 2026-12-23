# Interiors of the TestZone town

`rooms.py` makes the set dressing of the eleven rooms of the town: walls, floors, kitchens, rugs, pictures, stock and lamps, one mesh per room in three levels, with its collision boxes. The furniture that opens is not here: it comes from the plan of the town. Books and goods of the shelves that open are separate rows (`ROWS`, `SM_Room_Books0` to `Goods3`), one for each board, because the game takes them away with the loot.

Approved by the player on 22 December 2026 in a web preview. `Tools/import_town_interiors.py` made the rooms and the disc in Unreal the same day (`/Game/Shadyport/Art/Town/SM_Room_*`). Still captures in the editor show the approved look. Not seen in the game yet.

- The gun shop has a table with the nine weapons of the game (`GUNS`) and ammunition instead of the empty counter. They are the meshes of the game, placed by `TOWN_GUN`.
- Its three boards, behind the table, above the locker and above the shelves, show the same meshes at real size: nine, four and six, placed by `TOWN_HUNG`. `HUNG` repeats the places and makes the pegs: change both.
- The car showroom has a turntable (`SPIN`) with a rope around it and a kiosk to choose car and colour. `AShadyportTurntable` draws the disc (`disc`) and the car. Its place repeats `SPIN`: change both.
- Fridge, safes, cash machine, filing cabinet, desk, jewellery counter, pharmacy cabinet, nursing cart and evidence box still have no final model.

Run `python -B Assets/Environments/TownInteriors/rooms.py <file.json>` to rebuild the data of the preview. Heaviest rooms at the first level: gun shop and market, about 13 000 triangles each, without weapons or furniture. Cost in the game is not measured.
