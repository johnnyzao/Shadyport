# Electrical panel of the Settings

Light version of the preview approved by the player on 23 December 2026. Made by code, with no outside model.

    python pictures.py                  # the pictures T_Panel….png and Source/Shadyport/UI/ShadyportSettingsParts.inl
    blender -b -P build.py              # the pieces and pose.json. With -- check it also renders three pictures

`pictures.py` cuts the renders of the approved preview, which stay in `output/settings-menu-01` and out of Git. Then run `Tools/Menu/build_menu_basement.py`, which imports everything and hangs the panel on the wall.

| Piece | Triangles | Moves |
|---|---|---|
| `SM_PanelBody` | 420 | No |
| `SM_PanelLid` | 302 | Opens to the right. Its origin is the line of the hinge |
| `SM_PanelLatch` | 56 | A quarter of a turn, with the door |
| `SM_PanelPage` | 2 | The face that the game writes |

`SM_PanelBody` and `SM_PanelLid` stay without Nanite: the slats and the bolt lie half a millimetre over the door and must never share its plane, or they flicker in the menu.

The metal wears `M_GuildSkin`, the paint of the key cabinet. The page material, `M_SettingsPage`, undoes the exposure, the tone curve and the colour table of the basement, so the picture keeps its approved colours. If any of those change in `Tools/Menu/build_menu_basement.py`, `UNTONE` has to be fitted again.

| Picture | What it holds |
|---|---|
| `T_PanelPlate` | The empty plate of the menu |
| `T_PanelMatch`, `T_PanelLid` | The panel of the match and both sides of its door |
| `T_PanelParts` | Levers, knob, slider, breakers, window and lamps |
| `T_PanelKeys`, `T_PanelNotes`, `T_PanelSheets` | Papers of the menu and of the match |
| `T_PanelPaper` | Painted paper in the light of every place of the panel, cut for each label |

The Blender check needs `output/wardrobe-01/lib.py`. `Tests/settings_page.py` compares the measures with the code and the level.
