# Main menu · Basement

Approved by the player on 22 December 2026. The main menu shows the player's own character in a closed basement, in real time. It replaces the photograph of the bay and the cylinder with bullets.

- **Character.** The menu reads the saved look, with its clothes. Leaving the Wardrobe shows the new look at once.
- **Five scenes.** Pistol, grenade, rifle, cash and rifle on the shoulder. All five pass before any repeats and the same one never comes twice in a row.
- **Light.** One hard side light with half of the face in shadow. Do not soften it.
- **Title.** The name from the [entry](Entry.md), with the whole coin as its O, in the lower left corner. The player asked to keep it on 22 December 2026. Since 23 December 2026 it is the coin that rolls in the opening.
- **Interface.** One centred line at the top, approved in the preview on 22 December 2026 and **not yet seen in the game**: PLAY a little larger, then PHONE, POLICE FILE, WARDROBE, GUILD, STORE, SETTINGS and QUIT. Left and right move, the mouse too. The focus is gold `#FFC01A` with no plate or icon. Nothing else covers the room and the room does not react to the mouse. The SC balance only shows inside the Store. The money joins it there with the new Store page.
- **TestZone, temporary.** Since 22 December 2026 it is the fourth destination of the world map (PLAY, key `4`) and has no row in the menu, at the player's request.
- **Map.** PLAY takes the camera across the basement to a paper map on the wall bench. See [World map](#world-map--table).
- **Music.** One theme for the opening and every page, [Guitarra](../../Assets/Interface/Menu/Music/README.md), with its own **Music** volume. Never in a match, the city or My Base. The sounds of the menu sit beside it, not above it.
- **Sound.** Every page is the same basement: one background, `Cave_Room`, that only steps back a little inside a page. Every 22 to 48 seconds the building is heard above. No other places, no hiss and no camera whoosh. Sources in [the sound folder](../../Assets/Interface/Menu/Basement/Audio/README.md).
- **Data.** Only what exists. The phone and the police file entered the bar with their data. Newspaper and Shelf enter when the game has theirs. See [The four pages](#the-four-pages--light-recipe).
- **Weight.** The player's rule on 22 December 2026: the menu must be light. See the same section.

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

- **Move.** One shot of 1.8 seconds, from the character to the bench under the electrical panel. The bar leaves by the top. The lamp over the bench strikes on the way. The second lamp lights the destination. **Esc** goes back the same way, a little faster, also half way. **Enter** during the shot skips it.
- **Bench.** A paper map with a standing round on each destination. The lamp follows the choice.
- **Choosing.** Only on the map, at the player's request on 22 December 2026: no title, list or description. The mouse lights the nearest destination and a click enters. The arrows go to the destination that lies that way, the keys `1` to `4` are Porto/Gaia, Marina, My Base and TestZone, and **Enter** confirms. Each name sits under its round, in dark ink where the paper is lit. Only **Esc · Back** stays in the corner.
- **Entering.** The other lights go out, the camera falls towards the destination and the picture goes black.
- **Weight.** The character rests while the map is on screen. The two lamps are off in the menu.

The bench, the paper, the rounds and the lamps come from `world_map()` in `Tools/Menu/build_menu_basement.py`, with the originals in `Assets/Interface/Menu/Basement`. The camera and the light are in `ShadyportMenuScene.cpp` and the choice is in `ShadyportWorldMap.h/.cpp`. The position of each destination is only written in the Python file: the game reads it from the actors tagged `Map…`.

# The four pages · Light recipe

Phone, Newspaper, Police File and Shelf were approved as playable previews on 22 December 2026 (`.runtime/previews/shadyport-cave-01`). The previews play pre-rendered pictures, about 85 MB over the four pages. **None of that goes into the game.** The game already draws the basement, so each page is a real object in it and a camera shot, like the map.

**Already done, 22 December 2026.** While the Store is open the room behind it is neither drawn nor moved. The bay photograph loads only in My Base. The basement sounds are mono at 16 kHz. After 12 seconds without input the packaged menu stays at 60 frames per second, as before.

**Rules for each page**

- **One room.** Objects join `MenuBasement` through `Tools/Menu/build_menu_basement.py`. No second level, no scene capture and no video.
- **One lamp.** Each page reuses the two lamps of the map, moved to its object. No page adds a light that casts shadows.
- **The character rests.** Over an object the character is behind the camera: hidden and without animation, as on the map.
- **Objects.** At most 5 000 triangles for each hero object and 15 000 for the whole page. One material and one 1024 texture for each object, 2048 only for the paper that fills the screen.
- **Moving parts** are separate pieces moved by code: handset, folder cover, newspaper sheet, lighter lid. No skeletons, no physics and no cloth.
- **Text and marks** are written once into one render target when the page opens or the data changes, never every frame. It is released on leaving.
- **Loading.** What the menu picture shows stays loaded. The rest of a page loads when its word is chosen, during the camera shot, and leaves with the page.
- **Sound.** Actions load with their page. Only the music and the basement background play all the time.

**Measure before accepting:** frame time and memory of the menu and of each page with the basement probe, at 1080p with the highest settings. No page may cost more than the menu with the character.

**What each one waits for**

| Page | Data the game does not have yet |
|---|---|
| Phone | In the game, see [Phone](#phone--ksum). It still waits for the other contacts and for the first reward |
| Newspaper | The week's results of the server, and its front page |
| Police File | In the game, see [Police File](#police-file) |
| Shelf | In the game, see [Shelf](#shelf). |

# Phone · Ksum

Written on 22 December 2026 from the approved preview. **Not yet seen, heard or measured in the game.**

- **Trust, never levels.** Trust is pencil marks on Ksum's page. A finished job gives two, a failed one takes two and never below zero. Refusing or cancelling is free. The most is 30.
- **Calls.** Ksum calls with the result of a job or with the next one. In the menu the phone rings low every 15 seconds and a gold light blinks beside its word. His three jobs are First Night, Quiet Hands and Shopping List, which the city already had. A refused, cancelled or failed job goes to the end of the list. A finished job does not come back.
- **In the city.** A job taken on the phone starts by itself when the player is a thief and free to work. If there is no target it tries again every 20 seconds. Only the server says how a job ended. Disconnecting, going home or losing the target to somebody else changes nothing. His jobs count too when they start from the local map.
- **Saved** in `Saved/SaveGames/Trust-v1.txt`, apart from the vault, whose format did not change. The file is on the player's computer: **nothing in the city may depend on trust until the server checks it.** Automatic runs keep it in memory.
- **Left out.** The preview promised an MX7 at five marks. No shop in the city sells weapons yet, so the page promises nothing. Ksum has no voice yet, only subtitles.
- **Weight.** 8 186 triangles in seven pieces, two 1024 textures and one of 512. The small lamp is only a glowing material. The page is one 512 × 708 picture, written only while the pencil moves and released on leaving. The coiled cord is one mesh that carries both of its shapes.
- **Handwriting.** The words of the page are a picture (`T_PhoneInk`), made by `textures.py` with a font of this PC that does not go into the game. A new or changed line means running it again.

The rules are in `Core/ShadyportTrustRules.h` and `Core/ShadyportTrust.h/.cpp`, the page in `UI/ShadyportPhone.h/.cpp`, the camera, lamps and moving parts in `ShadyportMenuScene.cpp` and the link with the city in `HeistMissions.cpp`. The objects are in [their folder](../../Assets/Interface/Menu/Basement/Phone/README.md). Tests without the game: `python Tests/trust_rules.py` and `python Tests/phone_page.py`.

# Police File

Written on 23 December 2026 from the preview approved on 22 December 2026. **Not yet seen, heard or measured in the game.**

- **Page.** A folder on its own bench by the right wall. The cover opens by itself when the camera arrives. The left side has the photograph and the totals, the right side has 24 charges on three sheets. **Q** and **E**, the arrows, the wheel or a click turn the sheet. **Esc** shuts the folder and goes back.
- **Charges, never levels.** Part of each charge is blacked out until it is proven. The page opens on the sheet with something new, and there the bar goes away, the cross is typed and the date is written. That happens once for each charge.
- **Photograph.** The one of the Wardrobe with the hair the character has now, twice, the second mirrored. Without its file the frame stays white.
- **Changed from the preview.** Four charges depended on things the game does not have and were replaced: 12 deposit boxes in one night, ten jobs, the bank and the jewelry store in one night, and leaving with no armour. The two of the bridge can only be earned in Porto/Gaia.
- **Burning.** With the 24 charges proven and something on the shelf to keep, **F** opens the [Shelf](#shelf) to choose what stays. The scraps of the burned files were left out.
- **Proof.** Only the server decides that something happened. It is saved on the player's computer, like trust: **nothing in the city may depend on it until the server checks it.**
- **Weight.** 3 164 triangles in eight pieces and one texture. The papers are pictures written when the page opens or a sheet turns, and every frame only while a new charge is typed. They are released on leaving.
- **Typewriter.** Courier Prime Bold, under the SIL Open Font License, with its licence beside it in `Content/Slate/Fonts`. Only this page uses it. The Courier of Windows must not go into the game.

The rules are in `Core/ShadyportRecordRules.h` and `Core/ShadyportRecord.h/.cpp`, what the server watches in `Gameplay/Heists/ShadyportCaseWatch.h/.cpp`, the page in `UI/ShadyportPoliceFile.h/.cpp` and the camera and moving parts in `UI/ShadyportMenuSceneFile.cpp`. The objects are in [their folder](../../Assets/Interface/Menu/Basement/File/README.md). Tests without the game: `python Tests/record_rules.py` and `python Tests/file_page.py`.

# Shelf

Written on 23 December 2026 from the preview approved on 22 December 2026. **Not yet seen, heard or measured in the game.**

- **Page.** Two boards on the right wall with room for 12 rare objects. The mouse, the arrows or WASD choose one. **E** or **Enter** picks it up: it comes to the hand, turns with **A** and **D** or the mouse, and shows its name, where and when it was taken and its story. **E** or **Esc** puts it back.
- **What is missing** leaves a clean shape in the dust and a hint of where it is. There is no count and no progress bar.
- **How one is won.** The server sees the player take the object and leave: 200 m away from the place without falling. Falling or being arrested first loses it. Only the first one of each kind stays, with its place and date. A new one is already in the hand when the page opens, and its label is written when it reaches the board.
- **The two lots.** The crown is the lot of Auction Night and counts only when it is taken from the Pawn Shop. The bronze horse is the lot of the Shipment and counts only when it is taken from the Dock Warehouse: the statuettes of the yacht are common loot.
- **Burning the police file.** Holding **F** for about a second on one object burns the file. The lamp goes out, and when it comes back only the kept objects are there. The player loses the money, trust, weapons and equipment of the vault and all the charges. Fame, the kept object and the ones that survived earlier files stay, with a scorched label. If the vault is busy nothing burns. **Changed from the preview:** there the objects left one by one, here they leave while it is dark.
- **Proof.** Saved with the police file on the player's computer: **nothing in the city may depend on it until the server checks it.** Automatic runs never touch the vault.
- **Weight.** 14 984 triangles in 15 pieces, with the limit at 15 000: a new object has to take them from another one. It has two shared sets of textures and one 1024 x 768 picture with the labels, written when the page opens or an object arrives and released on leaving. Outside the page the objects are hidden.

The rules are in `Core/ShadyportRecordRules.h`, what the server watches in `Gameplay/Heists/ShadyportCaseWatch.h/.cpp`, the page in `UI/ShadyportShelf.h/.cpp` and the camera, lamps and hand in `UI/ShadyportMenuSceneShelf.cpp`. The objects are in [their folder](../../Assets/Interface/Menu/Basement/Shelf/README.md). Tests without the game: `python Tests/record_rules.py` and `python Tests/shelf_page.py`.

# Wardrobe · Photos

Chosen on 22 December 2026 and written the same day. **Not yet seen in the game.**

A corner of the same basement, with the same light as the menu. Every choice of Hush and Raven is a photograph taped to the wall beside the character, and every colour is paint on a painter's palette on the same wall. The player asked for this one format in every section on 22 December 2026 and approved it in the preview the same day.

- **Both characters (24 December 2026).** The page opens with Raven on the left and Hush beside her, on the right of the picture, each with the look it was left with and the name at the feet, and an empty wall. The one under the cursor, or chosen with the arrows, gets the lamps and a gold line around the feet. A click or Enter opens its photographs, hides the other and makes it the player's character. Looking saves nothing. Esc in any section returns to both, and Esc again leaves. There are no names at the top of the page. With only one character on the PC its page opens at once. The automation test `Shadyport.WardrobeShot` photographs the page without opening the game.
- **Navigation.** A column of section icons and the name of the open section with its counter. The sheets keep the same places and size on screen in every section, and each new section slaps its own on the wall.
- **Photographs.** Four in a row, up to twelve. The chosen one is framed in gold and brighter. In Tattoos and Clothing the gold frame means worn, and a click puts on or takes off.
- **Full look.** One photograph for each section, with what is worn now. A click opens the section.
- **Palettes.** Hair colour for Hush in Hair and Beard, skin for Raven in Face, eyeshadow and lipstick in Makeup. The name is on the tape, the chosen well is ringed in gold and the tip of the brush takes its colour. The two palettes of Makeup only hang with a style that can be coloured, not with Original or None.
- **Keys.** There is no key bar. Each key sits beside what it controls: Tab under the icons, Q and E at the ends of the arrow around the feet, Z above the save button, Enter inside it and Esc in the corner.
- **Mouse.** A photograph or a well chooses, dragging turns the character and the wheel goes through the photographs. In Full look, Tattoos and Clothing the wheel zooms.
- **Hush.** Eight beards, ten new marks of his own plus the throat scar, eight skin tones and fourteen hair colours, approved on 22 December 2026. The marks sit where no beard covers them and none repeats one of Raven's. The hair colour also changes the beard and the brows, which stay dark with platinum and with red, blue and green. Each section only appears when all its assets are on the PC.
- **Hush, tattoos and colours (24 December 2026).** 35 body designs of his own in eight zones (arms, legs, neck, head, hands), each covering its whole zone, and nine small face tattoos, three at most. The shirt covers chest and back, so they have none. Hair has 24 colours, highlights take the same colours in fine threads on every cut but the Buzz cut, eyes have seven colours and brows seven plus "as the hair". The knife slash and the boxer mark leave a gap in the brow. No make-up. Without a tattoo or highlights he keeps the plain, cheaper materials. The older fourteen hair colours are converted once, by `HushLookVersion` in the saved profile.
- **Hush, faces and beard colour (24 December 2026).** The same page order as Raven. Eight face types with her names, in the masculine: shapes `HushFace01` to `HushFace07` in `SK_Model_M`, present in all three levels of detail. A type comes with the skin of its photograph, and skin, eyes and brows are palettes on the same page. The beard has its own colour on its own page, and the first well keeps the one of the hair. Painting the beard never changes the hair.
- **Raven.** Her photographs come from the current model. They are taken again, with the same file names, when the new one arrives.

The wall, lamps, photographs and palettes are built by `UI/ShadyportWardrobeSet.h/.cpp` when the page opens and leave with it. The pictures are read from the disk the first time their section opens. The colour of the picture and the light units come from the basement of the menu. The page is in `Gameplay/Modes/Gallery/ShadyportGalleryStreet.cpp`: `PageOf` lists the photographs and palettes of each section.

The pictures are in `Content/Shadyport/People/Street/Photos`, kept out of Git like the characters: `<Hush or Raven><Hair, Beard, Skin, Mark, Face, Makeup, Tattoo or Clothing><place in the list>.jpg` and `Palette….png`. A choice without its file keeps the paper and the name. The places of the photographs are in `Pins` and those of the paint in `Wells`.

# Settings · Electrical panel

Approved as a still on 22 December 2026 and as a playable preview on 23 December 2026 (`.runtime/previews/shadyport-settings-01`), and written into the game the same day. It replaces the Drum look of the Settings. Accepted by the player on 23 December 2026. **Performance not measured yet.**

- **The object.** A green electrical panel on the wall over the map. The three rifles that hung there were taken down for it. A breaker opens each section, metal buttons change the group, and each option has a lamp, a name on painted paper, a control and a small window with its value. On and off are levers, choices are knobs and ranges are sliders.
- **The shot.** One movement of 1.5 seconds. The camera swings to the right after passing the character, the latch turns, the door opens past the lens and the lamps come on line by line. **Esc** goes back in 1.15 seconds, also half way, and **Enter** on the way back turns the camera round.
- **In a match** the same panel opens over the game with the menu key, on the right side of the screen, in under half a second. The game keeps running behind it. Closing gives the keys back at once and the door shuts by itself. The last breaker, **Quit to menu**, goes off before the match ends.
- **Keys.** The list of actions is a sheet of paper, two columns in the menu and one in a match. Gold is the focus. A changed key is on tape. **Tab** changes the section and **PgUp** and **PgDn** the group.
- **Crosshair.** Shape and measures are rows of the panel. The sample, colours, ready ones and code are on a sheet. In a match they are two groups.
- **Weight.** 780 triangles in four pieces that share the paint of the key cabinet. One 2048 × 1188 picture, written only when something on the panel changes and released on leaving. It has its own light, so the lamp of the room only touches the metal. In a match there is no 3D: flat pictures and one door of 128 triangles.

What is chosen is in `UI/ShadyportSettingsPanel.h/.cpp` and `UI/ShadyportCrosshairPage.h/.cpp`, the places on the panel in `UI/ShadyportSettingsPlane.h`, the drawing in `UI/ShadyportSettingsBoard.h/.cpp`, the two ways to open it in `UI/ShadyportSettingsWall.h/.cpp` and the camera, door and lamp in `UI/ShadyportMenuSceneSettings.cpp`. The objects and pictures are in [their folder](../../Assets/Interface/Menu/Basement/Settings/README.md). Test without the game: `python Tests/settings_page.py`.

# Drum

Requested by the player on 16 December 2026: carry the language of the [entry](Entry.md) over to the menu. The Settings and the map left it on 22 and 23 December. The image shows the previous main menu, Settings and map.

![Menu, shot into the Settings, tabs, map barrel, destination and Settings in a match](Entry/Menu.jpg)

- **Colours.** The gold `#FFC01A` is the focus in the menu, in the Settings, on the map, in the shops, in the admin inventory and in the [match HUD](HUD.md). Signal Cyan is kept for the vest plates.
- **Typeface.** It follows [Contentor](Typography.md).

## Sound

`ShadyportSfx::Menu` chooses between navigating, changing section, adjusting, toggling, going back, choosing a destination and firing. The list is in the [README of the sounds](../../Assets/Interface/Menu/Drum/Audio/README.md). The shops and the Admin menu use the same ones, and the basement has quieter takes of them. They belong to the **Interface** volume.

## Changing and reviewing

The shared drawing is in `Source/Shadyport/UI/ShadyportDrumMenu.h/.cpp`. The images of the drum, the coin and the bullet come from the entry pieces:

    blender -b -P Tools/render_drum_ui.py
    UnrealEditor-Cmd.exe <Shadyport.uproject> -run=pythonscript -script=<Tools/import_drum_ui.py> -unattended

To review the movement, start `/Game/Shadyport/Maps/Menu -game -UseFixedTimeStep -FPS=60 -ShadyportMenuProbe=<pasta>`. It goes through the menu, the Settings and the map, saves twenty frames per second and closes at the end.

# Guild · Key cabinet

Approved as a playable preview on 23 December 2026 (`.runtime/previews/shadyport-guild-01`) and written into the game the same day. Accepted by the player on 23 December 2026. **Performance not measured yet.**

- **The object.** A steel key cabinet on the wall, left of the bench. One key for each member: brass, a taped one for officers and the leader's own. Someone offline has a name on a tape and an empty hook. On the door are the sprayed emblem, requests, spare keys, sent invites, the recovery envelope and the names that are blocked, and under them the rail with the three keys of the squad.
- **The shot.** The camera goes from the character to the wall. The door opens on the way when the service answers. If it does not answer, the door stays shut with the service address on it, and opens by itself when it does.
- **Without a guild** the door carries a cardboard stencil and each fob in the cabinet is a guild that can be joined.
- **Creating and editing** happens on the cardboard: the holes change with each choice. When the service accepts, four coats of paint go on and the cardboard falls. Dissolving is there too.
- **In the hand.** Enter on a key takes it with its tag, where the options for that person are. The player's own key has the activity and leaving the guild. Invites, blocked players and recovery work the same way. Esc puts it back.
- **Keys.** Arrows follow the places on the cabinet, Tab goes in order, the wheel and Page Up/Down turn the panel of 20 keys, Enter acts and Del refuses or leaves the squad. The mouse points at the objects; the right button does what Del does. Leaving, removing, transferring and dissolving ask twice.
- **Never invented.** The service has no last visit, join date, shared money, level or history, so the page shows none of them. If the service stops answering with the door open, the state of each person becomes Unknown.
- **Weight.** About 12 000 triangles with a full panel, one 1024 texture, one of grain and the two lamps of the map. Everything written is one 2048 × 1536 picture, written only when something on it changes and released on leaving. The copies of the keys exist only while the page is open.

The choices and the requests are in `UI/ShadyportGuildPage.h/.cpp`, the writing and the keys that hang in `UI/ShadyportGuildCabinet.h/.cpp`, the camera, door and lamps in `ShadyportMenuScene.cpp`. The objects are in [their folder](../../Assets/Interface/Menu/Basement/Guild/README.md). Test without the game: `python Tests/guild_page.py`.

# Store · Hard case

Stills approved on 22 December 2026, sounds (**Direto**) chosen on 23 December and ordered into the game the same day from the preview `.runtime/previews/shadyport-loja-01`. Accepted by the player on 23 December 2026. **Performance not measured yet.**

- **The object.** A hard case on its own bench by the right wall. The lid holds the choices, the foam holds the chosen thing and one paper tag carries every order. The case opens during the camera shot.
- **Five pages** on the tabs of the lid: Finishes, Offers, Credits, Collection with the sets of each profession, and Receipts.
- **An order.** The camera goes to the tag. Enter is held for one second to buy, give or refund, and the same to add credits. An accepted order gets a stamp. What is missing or refused is written in red pencil. Without enough credits the page goes to Credits, marks the smallest pack that covers it and comes back to the item.
- **In the hand.** The weapon comes out of the foam to be turned with A and D or the mouse, brought closer and compared with the original. T still opens the TestZone and comes back to the same finish.
- **Payments are simulated.** Every order goes to `Commerce/ShadyportLocalCommerce`, with the same rules as before. The page says so beside the balance.
- **The flat Store** (`UI/ShadyportPremiumStore`) stays for My Base, the wardrobe and the administrator.
- **Weight.** At most 1 636 triangles for the case and its papers, one 1024 texture, one 2048 × 1536 picture for the writing and the two lamps of the map. The weapon is the model of the game, from 4 733 to 15 137 triangles: with the KA-47 the page passes the 15 000 of the recipe by about 1 500. There is no lighter model of it. The written picture is 2048 × 1460, made again only when something on it changes and released on leaving, with the weapon and its paint.

The page and its orders are in `UI/ShadyportStoreCase.h/.cpp`, the writing in `UI/ShadyportStorePrint.cpp`, the objects in `UI/ShadyportMenuSceneStore.cpp` and the sounds in `UI/ShadyportStorePage.cpp`. The models are in [their folder](../../Assets/Interface/Menu/Basement/Store/README.md). Test without the game: `python Tests/store_page.py`. The basement probe takes its pictures and its frame time.
