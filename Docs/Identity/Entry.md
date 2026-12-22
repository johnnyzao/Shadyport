# Entry · Drum

Chosen by the player on 16 December 2026, in [entry study 02](../../.runtime/previews/shadyport-entrada-02/index.html#tambor). It replaces the FU|GA plate and the water ball.

![Bullets going in, shots, banknotes and menu](Entry/Drum.jpg)

Eight bullets enter the drum, one for each part of the arsenal that has just loaded: the seven weapons and the charms. Each shot drives in a letter and releases banknotes. The Lookout coin comes out of the centre and turns to become the O. The name slides to the top left corner of the [menu](Menu.md) and stays there as its title, while the basement appears behind it.

- The scene is 3D and runs in the game: `Source/Shadyport/UI/ShadyportIntro.cpp`. The menu panel only draws once the name is complete.
- Any key or click skips to the name, as soon as the arsenal is loaded.
- The Olhar logo is provisional. The name SHADYPORT appears only here and in the menu title. The project, the executable and the crosshair codes remain Shadyport.

## Changing the pieces

The originals are in `Assets/Interface/Menu/Drum`. In the Shadyport root:

    blender -b -P Tools/export_drum.py
    UnrealEditor-Cmd.exe <Shadyport.uproject> -run=pythonscript -script=<Tools/import_drum.py> -AllowCommandletRendering -unattended

To review without opening the game by hand, start `/Game/Shadyport/Maps/Menu -game -UseFixedTimeStep -FPS=60 -ShadyportIntroProbe=<pasta>`. It saves ten frames per second and closes at the end. With `-ShadyportIntroSkip` it rehearses the skip.

## Sound

The [entry sounds](../../Assets/Interface/Menu/Drum/Audio/README.md) follow the animation clock: if a weapon takes longer to load, the bullet sound waits with it. They belong to the **Interface** volume. When the entry is skipped, the sounds in progress fade out and only the closing sound plays. The mix was approved by the player. The [menu](Menu.md) continues the same language.

## Booking · first entry

On the first entry of a profile, before the Drum, the **Booking at the police station** cinematic runs, approved by the player on 18 December 2026 in the [preview](../../.runtime/previews/shadyport-ficha-01/index.html) with music 2. The exit shot passes directly to the Drum, which is the loading screen. The final stamp of the study was removed.

- The film is rendered in Blender (Cycles), with the body animated in Clay Graph, and plays from `Content/Movies/Booking.mp4` with the Electra plugin. The code is in `Source/Shadyport/UI/ShadyportBooking.cpp`.
- The name is engraved on the board. `Booking.mp4` has the film at the top and, at the bottom, the coordinate pass of the name box, rendered in Blender with the same camera, blur, *motion blur* and lens distortion. The `M_BookingFilm` material reads the name in `RT_BookingName` at those coordinates, pixel by pixel, and paints it with the light of the board. This way the name moves with the board and stays behind the fingers.
- The scripts are in `Tools/Booking/`. To redo the film, run `stmap.py` on the scene's `ficha.blend`, which stays local only because it uses the Humanoit character, and then `assemble_film.py`: the frames are generated in Python and the encoding is done in Blender. Recreate the assets with `booking_material.py` (`UnrealEditor-Cmd … -run=pythonscript -AllowCommandletRendering`). The video is 1280×1200: the film at the top and six 426×240 panels at the bottom (coarse u, v, coverage, two triangle waves in quadrature and a reference grey for sRGB).
- The game draws the subtitles, the room's booking sheet and the flash on top.
- The film stops at the board until the name meets the nametag rule (3 to 10 letters, numbers, `_` or `-`). The name is stored in `Saved/Booking.ini` and becomes the suggested name on the Guild page. With `Done=1`, the cinematic does not appear again. Esc skips to the name and, after signing, to the end.
- The sounds are in `Assets/Interface/Booking/Audio`, with ElevenLabs credits. They are imported with `UnrealEditor-Cmd.exe <Shadyport.uproject> -run=pythonscript -script=<Tools/Booking/import_booking.py> -unattended` and sit in the **Interface** volume.
- To review without changing the profile, start `/Game/Shadyport/Maps/Menu -game -ShadyportBookingProbe=<pasta>`. It saves two captures per second, signs «Barqueiro», shows the transition to the Drum and closes the game. `-ShadyportBooking` forces the cinematic and `-NoShadyportBooking` skips it.

<a id="entrada-prevista"></a>
## Planned entry

**Specification of 19 December 2026, pending integration.** The Booking described above remains the reference in the root until the route changes.

Without a valid name, the route opens the Wardrobe. Create a civilian, choose the mask and use **Choose name**. Type 3 to 10 characters (letters, digits, `_` or `-`). You can go back to the look before confirming with **Create character**. The first option serves as the default, including in old looks. You can change the choice in the editor. The mask is part of the look, takes up no space and cannot be bought, lost or looted. The server decides whether it is worn on each visit to Bahia.

The [planned arrival](../Future/Prompt-Arrival-Cinematic.md) uses the character created in a scene of 20 to 30 seconds in real time in Unreal. You can skip it. It ends in the [Southgate lobby](../OpenBay.md#percurso-previsto), without going through the menu. Ksum Nole hands over the Bica in the first conversation. In later sessions, the main game starts at the house, if you have already bought it, or in the lobby.

**State of the integration.** In the version being integrated, a valid name skips the creation and the Booking is reserved for explicit review. The final cinematic has a separate delivery. The provisional lobby transition can be skipped with Esc or Space and respects the arrival-already-seen flag. The alternative arrival study stays outside the game. The mask field in the look is independent of that swap. The street characters and masks covered by the Humanoit licence stay out of the Windows package while the restriction is in force.
