# Menu, Settings and map · Drum

Requested by the player on 16 December 2026: carry the language of the [entry](Entry.md) over to the menu, the Settings and the map. The photograph of the bay stays. **To be approved in game.**

![Menu, shot into the Settings, tabs, map barrel, destination and Settings in a match](Entry/Menu.jpg)

- **Drum.** It is the centre of the menu. Each row has a chamber and the drum turns to it. The selection is a golden bullet. Confirming fires it: flash, trail, banknotes and the new page.
- **Pages.** The title is accompanied by a small drum. In Settings, the bullet slides to the tab. Switches and bars use the base of the bullet. The panel is the same in the menu and in a match.
- **Map.** It opens through the barrel of the weapon and closes over the destination on entering. The destinations are coins and the chosen one sits in the centre of a drum.
- **Colours.** The gold `#FFC01A` is the focus in the menu, in the Settings, on the map, in the shops, in the admin inventory and in the [match HUD](HUD.md). Signal Cyan is kept for the vest plates. Lime marks changed keys and orange marks warnings.
- **Typeface.** It follows [Contentor](Typography.md). The useful keys appear at the bottom, each in its own box.

## Sound

`ShadyportSfx::Menu` chooses between navigating, changing section, adjusting, toggling, going back, choosing a destination and firing. The list is in the [README of the sounds](../../Assets/Interface/Menu/Drum/Audio/README.md). The shops and the Admin menu use the same ones. They belong to the **Interface** volume.

## Changing and reviewing

The shared drawing is in `Source/Shadyport/UI/ShadyportDrumMenu.h/.cpp` and the row positions in `ShadyportMenu.h`. The images of the drum, the coin and the bullet come from the entry pieces:

    blender -b -P Tools/render_drum_ui.py
    UnrealEditor-Cmd.exe <Shadyport.uproject> -run=pythonscript -script=<Tools/import_drum_ui.py> -unattended

To review the movement, start `/Game/Shadyport/Maps/Menu -game -UseFixedTimeStep -FPS=60 -ShadyportMenuProbe=<pasta>`. It goes through the menu, the Settings and the map, saves twenty frames per second and closes at the end.
