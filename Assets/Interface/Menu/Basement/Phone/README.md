# Phone of the menu

Light version of the still approved by the player on 22 December 2026. Made by code, with no outside model or picture.

    python textures.py                      # note, notepad, pencil and every written line
    blender -b -P build.py -- check         # pieces, baked textures, pose.json and three pictures to compare

Then run `Tools/Menu/build_menu_basement.py`, which imports everything and seats it on the middle bench.

| Piece | Triangles | Moves |
|---|---|---|
| `SM_PhoneBody` | 970 | No. Panels, strips and numbers are in the texture |
| `SM_PhoneKey`, `SM_PhoneLamp` | 40 + 40 | Ksum's key goes down; the lamp glows by its material |
| `SM_PhoneHandset` | 2 000 | Lifted by the game |
| `SM_PhoneCord` | 4 032 | The second and third UV hold the way of each point to the lifted shape |
| `SM_PhoneDesk` | 1 102 | No. Note, notepad and pencil |
| `SM_PhonePage` | 2 | No. The game writes on it |

`pose.json` holds the numbers that `ShadyportMenuScene.cpp` copies. `Tests/phone_page.py` compares them, and the prizes written in `T_PhoneInk` with `MissionRules.h`.

The handwriting needs `segoescb.ttf`, a font of Windows. Only the finished picture enters the game, never the font.
