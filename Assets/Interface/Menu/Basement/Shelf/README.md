# Shelf of the menu

Light version of the still approved by the player on 22 December 2026.

    blender -b -P build.py -- check         # pieces, textures, pose.json and pictures to compare

Then run `Tools/Menu/build_menu_basement.py`, with `MENU_ONLY=shelf` to touch nothing else. It imports everything and seats it on the right wall.

| Piece | Moves |
|---|---|
| `SM_ShelfLighthouse`, `Camera`, `Sails`, `Necklace`, `Bottle`, `Gold`, `Coins`, `Watch`, `Violin`, `Evidence`, `Crown`, `Statuette` | To the hand and back, one at a time. Hidden until the player has it. The origin is the middle of the object |
| `SM_ShelfBoards` | No. Boards, brackets, the nail and the dust |
| `SM_ShelfLabels` | No. Twelve tapes in one mesh, each with its own cell of the picture the game writes. The cells follow `ShadyportRecord::ETrophy` |
| `SM_ShelfMark` | No. The clean patch of the picture on the wall |

The whole page has 14 984 triangles. `pose.json` holds the places and sizes that `ShadyportMenuSceneShelf.cpp` copies and `Tests/shelf_page.py` compares them.

The crown was approved by the player on 23 December 2026, picture and model. Nano Banana 3 made the picture (`source/crown-concept.jpg`) from the inventory icon and it was modelled in Blender without credits. `crown.py` draws the full detail and its light version: one eighth is unfolded once and goes around, so the engraving stays sharp in the hand.

The bronze horse was approved by the player on 23 December 2026, picture and model. Nano Banana 3 made the picture (`source/statuette-concept.jpg`), the player generated the model once in Tripo Studio (H3.1, 45 credits) and `source/statuette.glb` keeps the horse and its oval base at 130 000 triangles. `statuette.py` makes the marble and the light version.
