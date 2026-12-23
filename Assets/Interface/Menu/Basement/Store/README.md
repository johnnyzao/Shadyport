# Hard case of the store

Light version of the stills approved by the player on 22 December 2026. Made by code, with no outside model.

    python textures.py                       # T_StoreSkin, T_StoreArt, cutouts.json, ink.json
    blender -b -P build.py -- code           # pieces, pose.json and ShadyportStoreSpots.inl
    blender -b -P build.py -- check sheet.png   # only a picture, with sheet.png as the written sheet

Then run `Tools/Menu/build_menu_basement.py`, which imports everything and puts it on its own bench by the right wall.

| Piece | Triangles | Moves |
|---|---|---|
| `SM_StoreCase` | 400 | No |
| `SM_StoreLid`, `SM_StoreStruts` | 262, 40 | Open to 105 degrees |
| `SM_StoreFoam0` to `5` | 334 to 530 | One at a time, cut for the weapon of each finish |
| `SM_StoreOffer0` to `2`, `Rolls`, `Spikes`, `Blank` | 2 to 828 | What lies in the case on the other pages |
| `SM_StorePrint…` | 418 together | Papers with what the game writes. Those of the lid open with it |

`T_StoreSkin` holds every colour of the case, with metal in the alpha. `T_StoreArt` is only read when the sheets are written: finish plates, kraft paper, coin, marks and the red pencil. The pencil words are finished pictures from `textures.py`, in both languages, so no handwriting font ships with the game. A new pencil note needs its word there.

`ShadyportStoreSpots.inl` gives the place of each paper on the case and on the written picture. `Tests/store_page.py` compares it with the code and the level.
