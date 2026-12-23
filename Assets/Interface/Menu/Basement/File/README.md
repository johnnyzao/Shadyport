# Police file of the menu

Light version of the still approved by the player on 22 December 2026. Made by code, with no outside model or picture.

    blender -b -P build.py -- check         # pieces, texture, pose.json and four pictures to compare

Then run `Tools/Menu/build_menu_basement.py`, with `MENU_ONLY=police_file` to touch nothing else. It imports everything and seats it on a bench by the right wall.

| Piece | Triangles | Moves |
|---|---|---|
| `SM_FileBack` | 158 | No |
| `SM_FileCover`, `SM_FileLeft`, `SM_FilePhoto`, `SM_FileClips`, `SM_FileStamp` | 92 + 336 + 80 + 160 + 2 | Together, around the fold |
| `SM_FileRight` | 864 | Pulled towards the reader. The second and third UV hold the way of each point to the curled shape. Used twice: the second one is the sheet below |
| `SM_FileLighter` | 608 | No |

The game writes on the left and right sheets, the stamp and the photograph. `pose.json` holds the numbers that `ShadyportMenuSceneFile.cpp` copies and `Tests/file_page.py` compares them.
