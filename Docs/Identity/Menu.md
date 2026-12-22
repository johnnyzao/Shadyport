# Main menu · Basement

Approved by the player on 22 December 2026. The main menu shows the player's own character in a closed basement, in real time. It replaces the photograph of the bay and the cylinder with bullets.

- **Character.** The menu reads the saved look, with its clothes. Leaving the Wardrobe shows the new look at once.
- **Five scenes.** Pistol, grenade, rifle, cash and rifle on the shoulder. All five pass before any repeats and the same one never comes twice in a row.
- **Light.** One hard side light with half of the face in shadow. Do not soften it.
- **Title.** The name from the entry, with the Lookout coin as its O. The player asked to keep it on 22 December 2026.
- **Interface.** PLAY is large and the other rows sit below it on the same edge. The focus is gold `#FFC01A` with no plate or icon. One line explains the chosen row. The player's name, credits and SC balance sit on the right.
- **TestZone, temporary.** Since 22 December 2026 it is the fourth destination of the world map (PLAY, key `4`) and has no row in the menu, at the player's request.
- **Map.** PLAY takes the camera across the basement to a paper map on the wall bench. See [World map](#world-map--table).
- **Data.** Only what exists. Jobs, traders, rank and perks enter the menu when the game has them.

## How it is made

| Part | Source |
|---|---|
| Set, lights and camera | `Tools/Menu/build_menu_basement.py` writes `/Game/Shadyport/Maps/MenuBasement` |
| Motion of each body | `Tools/Menu/pack_menu_motion.py` writes `Content/Shadyport/Motion/Menu<Body>.bin`, with the original in `Assets/Interface/Menu/Basement` |
| Scene in the game | `Source/Shadyport/UI/ShadyportMenuScene.h/.cpp` |
| Rows and texts | `Source/Shadyport/UI/ShadyportMenu.h` and `PaintMenu` |

The motion is solved separately for Raven, Hush and the older men, because the hands must close around each object. A new body needs its own file. The object always follows the hand on screen. The level is hidden and its lights are off while the Wardrobe or My Base is open.

Review with `-ShadyportBasementProbe=<folder>` on `/Game/Shadyport/Maps/Menu -game`: it saves the five scenes and each page, writes the frame times to the log and closes. `-StreetSex=0` and `-StreetSex=1` pick the body.

# World map · Table

Approved by the player on 22 December 2026, chosen from five proposals. It replaces the map that opened through the barrel.

- **Move.** One shot of 1.8 seconds, from the character to the bench under the rifles. The menu rows leave to the left. The lamp over the bench strikes on the way. The second lamp lights the destination. **Esc** goes back the same way, a little faster, also half way. **Enter** during the shot skips it.
- **Bench.** A paper map with a standing round on each destination. The lamp follows the choice.
- **Choosing.** Only on the map, at the player's request on 22 December 2026: no title, list or description. The mouse lights the nearest destination and a click enters. The arrows go to the destination that lies that way, the keys `1` to `4` are Porto/Gaia, Marina, My Base and TestZone, and **Enter** confirms. Each name sits under its round, in dark ink where the paper is lit. Only **Esc · Back** stays in the corner.
- **Entering.** The other lights go out, the camera falls towards the destination and the picture goes black.
- **Weight.** The character rests while the map is on screen. The two lamps are off in the menu.

The bench, the paper, the rounds and the lamps come from `world_map()` in `Tools/Menu/build_menu_basement.py`, with the originals in `Assets/Interface/Menu/Basement`. The camera and the light are in `ShadyportMenuScene.cpp` and the choice is in `ShadyportWorldMap.h/.cpp`. The position of each destination is only written in the Python file: the game reads it from the actors tagged `Map…`.

# Wardrobe · Photos

Chosen on 22 December 2026 and written the same day. **Not yet seen in the game.**

A corner of the same basement, with the same light as the menu. Every choice of Hush and Raven is a photograph taped to the wall beside the character, and every colour is paint on a painter's palette on the same wall. The player asked for this one format in every section on 22 December 2026 and approved it in the preview the same day.

- **Navigation.** Character tabs, a column of section icons and the name of the open section with its counter. The sheets keep the same places and size on screen in every section, and each new section slaps its own on the wall.
- **Photographs.** Four in a row, up to twelve. The chosen one is framed in gold and brighter. In Tattoos and Clothing the gold frame means worn, and a click puts on or takes off.
- **Full look.** One photograph for each section, with what is worn now. A click opens the section.
- **Palettes.** Hair colour for Hush in Hair and Beard, skin for Raven in Face, eyeshadow and lipstick in Makeup. The name is on the tape, the chosen well is ringed in gold and the tip of the brush takes its colour. The two palettes of Makeup only hang with a style that can be coloured, not with Original or None.
- **Keys.** There is no key bar. Each key sits beside what it controls: Tab under the icons, Q and E at the ends of the arrow around the feet, Z above the save button, Enter inside it and Esc in the corner.
- **Mouse.** A photograph or a well chooses, dragging turns the character and the wheel goes through the photographs. In Full look, Tattoos and Clothing the wheel zooms.
- **Hush.** Eight beards, ten new marks of his own plus the throat scar, eight skin tones and fourteen hair colours, approved on 22 December 2026. The marks sit where no beard covers them and none repeats one of Raven's. The hair colour also changes the beard and the brows, which stay dark with platinum and with red, blue and green. Each section only appears when all its assets are on the PC.
- **Raven.** Her photographs come from the current model. They are taken again, with the same file names, when the new one arrives.

The wall, lamps, photographs and palettes are built by `UI/ShadyportWardrobeSet.h/.cpp` when the page opens and leave with it. The pictures are read from the disk the first time their section opens. The colour of the picture and the light units come from the basement of the menu. The page is in `Gameplay/Modes/Gallery/ShadyportGalleryStreet.cpp`: `PageOf` lists the photographs and palettes of each section.

The pictures are in `Content/Shadyport/People/Street/Photos`, kept out of Git like the characters: `<Hush or Raven><Hair, Beard, Skin, Mark, Face, Makeup, Tattoo or Clothing><place in the list>.jpg` and `Palette….png`. A choice without its file keeps the paper and the name. The places of the photographs are in `Pins` and those of the paint in `Wells`.

# Settings · Drum

Requested by the player on 16 December 2026: carry the language of the [entry](Entry.md) over to the Settings. **To be approved in game.** The image shows the previous main menu and the previous map.

![Menu, shot into the Settings, tabs, map barrel, destination and Settings in a match](Entry/Menu.jpg)

- **Pages.** The title is accompanied by a small drum. In Settings, the bullet slides to the tab. Switches and bars use the base of the bullet. The panel is the same in the menu and in a match.
- **Colours.** The gold `#FFC01A` is the focus in the menu, in the Settings, on the map, in the shops, in the admin inventory and in the [match HUD](HUD.md). Signal Cyan is kept for the vest plates. Lime marks changed keys and orange marks warnings.
- **Typeface.** It follows [Contentor](Typography.md). The useful keys appear at the bottom, each in its own box.

## Sound

`ShadyportSfx::Menu` chooses between navigating, changing section, adjusting, toggling, going back, choosing a destination and firing. The list is in the [README of the sounds](../../Assets/Interface/Menu/Drum/Audio/README.md). The shops and the Admin menu use the same ones. They belong to the **Interface** volume.

## Changing and reviewing

The shared drawing is in `Source/Shadyport/UI/ShadyportDrumMenu.h/.cpp`. The images of the drum, the coin and the bullet come from the entry pieces:

    blender -b -P Tools/render_drum_ui.py
    UnrealEditor-Cmd.exe <Shadyport.uproject> -run=pythonscript -script=<Tools/import_drum_ui.py> -unattended

To review the movement, start `/Game/Shadyport/Maps/Menu -game -UseFixedTimeStep -FPS=60 -ShadyportMenuProbe=<pasta>`. It goes through the menu, the Settings and the map, saves twenty frames per second and closes at the end.
