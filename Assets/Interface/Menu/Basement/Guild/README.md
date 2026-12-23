# Key cabinet of the menu

Light version of the still approved by the player on 23 December 2026. Made by code, with no outside model or picture.

    blender -b -P build.py -- code                 # pieces, both textures, pose.json and ShadyportGuildSpots.inl
    blender -b -P build.py -- skip check hub.png   # only a picture, with hub.png as the written sheet. Also none, edit, shut and hand

Then run `Tools/Menu/build_menu_basement.py`, which imports everything and hangs it on the wall.

| Piece | Triangles | Moves |
|---|---|---|
| `SM_GuildBody` | 1 742 | No |
| `SM_GuildDoor`, `SM_GuildDoorHub`, `SM_GuildDoorNone` | 180, 538, 242 | With the door. The pegs of a guild and those of a player without one take turns |
| `SM_GuildCardTape` | 40 | Falls with the cardboard |
| `SM_GuildKey0` to `3`, `Officer`, `Leader`, `Blank`, `Fob` | 188 to 732 | The game hangs copies of them |
| `SM_GuildString` | 412 | In the hand |
| `SM_GuildPrint…` | 490 together | Flat pieces with what the game writes |

`T_GuildSkin` holds every colour of the objects, with metal in the alpha. In `T_GuildGrain`, red is the grain of the paper and green the wear of the paint, from `wear.png`. The origin of the door and of what is on it is the line of the hinge.

`ShadyportGuildSpots.inl` gives the place of each printed piece in the room and on the written picture, and where each key hangs. `Tests/guild_page.py` compares it with the code and the level.
