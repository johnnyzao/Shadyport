# Entry · Coin

Chosen by the player on 22 December 2026 (proposal 1, **Moeda**) and approved in motion with the sound **Madeira** on 23 December 2026, in [entry study 03](../../.runtime/previews/shadyport-entrada-03/index.html). It replaces the Drum of 16 December. In the game since 23 December 2026 and accepted by the player the same day.

A coin rolls along a bench of the basement under one lamp, behind it the name in steel letters without its O. Where the coin is, is what has loaded. When everything is there it reaches the end, comes back and drops into the gap as the O. The lamp opens on the whole name, which goes to the lower left corner of the [menu](Menu.md) while the basement appears behind it, and stays there as the title.

- The scene is 3D and runs in the game: `Source/Shadyport/UI/ShadyportIntro.cpp`. The movement is the one of the study (`percurso.js`), in fixed steps of 1/240 s.
- **Loading.** 45 % are the weapons and charms, 30 % the player's character and 25 % the basement. The character is read in the background and is only dressed when the bench is on screen, so the opening starts before it. A slow frame holds the action. A level or a character that is missing counts as loaded, so the entry never waits forever. What the engine does before the first map cannot show this scene.
- **Smooth.** On 23 December 2026 the player asked for no drop in frames while it loads. Strand hair pulls in its simulation in one go, which stopped the picture for about a second, so that is read first, a little per frame, and the character after it. The character, the weapons and the basement are only used once their meshes are ready. Compiled, not yet measured in the game.
- **Percentage.** Stencil paint on the wood, chosen by the player on 23 December 2026 in [entry study 04](../../.runtime/previews/shadyport-entrada-04/index.html). In the game and accepted by the player the same day. The number is the lesser of what has loaded and the way the coin has made, and never goes back. 100 comes when the coin turns to its place, or with the skip. A mark for every ten turns gold as the coin passes. After three seconds without news the paint breathes slowly. It adds no wait and no sound. `M_EntryPaint` is unlit and works out the three lamps of the bench itself, so a change to a lamp in `ShadyportIntro.cpp` has to reach the material too.
- **Skipping.** Any key or click goes straight to the menu, as soon as everything has loaded.
- **Light.** The bench and the name have their own lighting channels. The camera uses the exposure and the film curve of the basement, and its grade comes in as the name leaves. The project has no global reflections: the metal reads `T_EntryRoom`, a small picture of a dark room with one lamp.
- The three-dimensional name arrives at the place and size of `T_EntryName`, which the panel then draws. If `NameLeft`, `NameMiddle` or `NameWide` change in `ShadyportMenu.h`, both follow.
- The pieces of the Drum stay in the project: Settings, the shops and the map use them.

## Changing the pieces

The originals are in `Assets/Interface/Menu/Entry`. In the Shadyport root:

    blender -b --factory-startup -P Tools/Menu/build_entry_pieces.py
    python Tools/Menu/build_entry_room.py
    python Tools/Menu/build_entry_paint.py
    UnrealEditor-Cmd.exe <Shadyport.uproject> -run=pythonscript -script=<Tools/Menu/import_entry.py> -AllowCommandletRendering -unattended -nosplash -NoSound
    python Tests/entry_name.py
    python Tests/entry_percent.py

With `-script="<Tools/Menu/import_entry.py> paint"` only the percentage is imported.

To review without opening the game by hand, start `/Game/Shadyport/Maps/Menu -game -UseFixedTimeStep -FPS=60 -ShadyportIntroProbe=<pasta>`. It saves ten frames per second and closes at the end. With `-ShadyportIntroSkip` it rehearses the skip.

## Sound

The opening of the [menu music](../../Assets/Interface/Menu/Music/README.md) loops while the game loads. The coin seats on the nearest sixteenth of the guitar: its way back lasts 0.42 to 0.62 s and the hold after it takes up the difference, so the opening keeps its length. The theme starts on the next bar line.

Three sounds, under the music and over the background of the basement: the lamp (`Cave_Lamp`), the coin on the wood (`Cave_Roll`) and the knock when it seats (`Cave_Coin`). The roll follows the real speed of the coin in volume and pitch, and is silent when it stops. No compression and nothing else on top: the player rejected the earlier, noisier version. They belong to the **Interface** volume and the originals are in the [sounds of the basement](../../Assets/Interface/Menu/Basement/Audio/README.md).

## Booking · first entry

On the first entry of a profile, before the coin, the **Booking at the police station** cinematic runs, approved by the player on 18 December 2026 in the [preview](../../.runtime/previews/shadyport-ficha-01/index.html) with music 2. The exit shot passes directly to the coin, which is the loading screen. The final stamp of the study was removed.

- The film is rendered in Blender (Cycles), with the body animated in Clay Graph, and plays from `Content/Movies/Booking.mp4` with the Electra plugin. The code is in `Source/Shadyport/UI/ShadyportBooking.cpp`.
- The name is engraved on the board. `Booking.mp4` has the film at the top and, at the bottom, the coordinate pass of the name box, rendered in Blender with the same camera, blur, *motion blur* and lens distortion. The `M_BookingFilm` material reads the name in `RT_BookingName` at those coordinates, pixel by pixel, and paints it with the light of the board. This way the name moves with the board and stays behind the fingers.
- The scripts are in `Tools/Booking/`. To redo the film, run `stmap.py` on the scene's `ficha.blend`, which stays local only because it uses the Humanoit character, and then `assemble_film.py`: the frames are generated in Python and the encoding is done in Blender. Recreate the assets with `booking_material.py` (`UnrealEditor-Cmd … -run=pythonscript -AllowCommandletRendering`). The video is 1280×1200: the film at the top and six 426×240 panels at the bottom (coarse u, v, coverage, two triangle waves in quadrature and a reference grey for sRGB).
- The game draws the subtitles, the room's booking sheet and the flash on top.
- The film stops at the board until the name meets the nametag rule (3 to 10 letters, numbers, `_` or `-`). The name is stored in `Saved/Booking.ini` and becomes the suggested name on the Guild page. With `Done=1`, the cinematic does not appear again. Esc skips to the name and, after signing, to the end.
- The sounds are in `Assets/Interface/Booking/Audio`, with ElevenLabs credits. They are imported with `UnrealEditor-Cmd.exe <Shadyport.uproject> -run=pythonscript -script=<Tools/Booking/import_booking.py> -unattended` and sit in the **Interface** volume.
- To review without changing the profile, start `/Game/Shadyport/Maps/Menu -game -ShadyportBookingProbe=<pasta>`. It saves two captures per second, signs «Barqueiro», shows the transition to the coin and closes the game. `-ShadyportBooking` forces the cinematic and `-NoShadyportBooking` skips it.

<a id="entrada-prevista"></a>
## Planned entry

**Specification of 19 December 2026, pending integration.** The Booking described above remains the reference in the root until the route changes.

Without a valid name, the route opens the Wardrobe. Create a civilian, choose the mask and use **Choose name**. Type 3 to 10 characters (letters, digits, `_` or `-`). You can go back to the look before confirming with **Create character**. The first option serves as the default, including in old looks. You can change the choice in the editor. The mask is part of the look, takes up no space and cannot be bought, lost or looted. The server decides whether it is worn on each visit to Bahia.

The [planned arrival](../Future/Prompt-Arrival-Cinematic.md) uses the character created in a scene of 20 to 30 seconds in real time in Unreal. You can skip it. It ends in the [Southgate lobby](../OpenBay.md#percurso-previsto), without going through the menu. Ksum Nole hands over the Bica in the first conversation. In later sessions, the main game starts at the house, if you have already bought it, or in the lobby.

**State of the integration.** In the version being integrated, a valid name skips the creation and the Booking is reserved for explicit review. The final cinematic has a separate delivery. The provisional lobby transition can be skipped with Esc or Space and respects the arrival-already-seen flag. The alternative arrival study stays outside the game. The mask field in the look is independent of that swap. The street characters and masks covered by the Humanoit licence stay out of the Windows package while the restriction is in force.
