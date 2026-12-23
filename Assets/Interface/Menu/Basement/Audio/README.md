# Sound of the basement

One background for every page of the main menu, approved by the player on 22 December 2026. Nothing here may sound like another place, and nothing like water.

| File | What it is |
|---|---|
| `Cave_Room` | Room tone, 22 s loop |
| `Cave_Steps`, `Cave_Door`, `Cave_Street` | The building above: steps, a steel door, a truck. One of them every 22 to 48 s, never the same twice in a row |
| `Cave_Ring`, `Cave_Key`, `Cave_Lift`, `Cave_Down` | The phone: ring, key, handset up and down |
| `Cave_Pencil`, `Cave_Lamp` | Pencil on the notepad and the lamp over the phone |
| `Cave_Roll`, `Cave_Coin` | The [opening](../../../../../Docs/Identity/Entry.md): the coin rolling on wood, 3.3 s loop, and the knock when it becomes the O. Approved as **Madeira** on 23 December 2026. Import with `Tools/Menu/import_menu_sounds.py` |
| `Cave_GuildKey`, `Bunch`, `Latch`, `Door`, `Brush`, `Card` 1 to 3 | The key cabinet: a key, the spare bunch, the latch, the door, the paint and paper or cardboard. Three takes of each, one after the other |
| `Cave_StoreLatch`, `Open`, `Shut`, `Stamp`, `Coin`, `Pencil`, `Weapon`, `Tape`, `Tag`, `Return`, `Page`, `Pass` 1 to 3 | The hard case of the store, kit **Direto**, chosen by the player on 23 December 2026: latches, lid, stamp and coin of an accepted order, pencil of a refusal, weapon, favourite mark, tag, page and choice. Three takes of each, one after the other |
| `Cave_PanelBreaker`, `Button`, `Lever` 1 to 3, `Cave_PanelPaper`, `Tape`, `Latch`, `Lamp`, `Stop`, `Shut` | The electrical panel of Settings: section breaker, button or click of a knob, switch, sheet of keys, tape, latch of the door, lamp, door against its stop and door closing. From the preview approved on 23 December 2026 |
| `Cave_FileOpen`, `Cave_FileShut`, `Cave_FilePage` | The police file: cover up, cover down and a sheet of paper. The sounds of the approved preview, 15 dB lower to sit at the level of the other pages. The proven charge uses `Cave_Pencil` |
| `Cave_ShelfTake`, `Wood`, `Metal`, `Glass`, `Lighter` | The shelf: an object leaving the board, put back on it by material, and the lighter that burns the file. The sounds of the approved preview, lowered to the level of the other pages |

## Fitted to the music

On 23 December 2026 the player asked for the coin and every sound of moving through the menu to be lower and to fit the [guitar](../../Music/README.md), and chose the level **Baixo** of three. The files here already have that level inside, so the gains in the code are those of before. The first versions are in the Git history.

- The coin rolls 7 dB under the music and its knock 4 dB under it, with less body at 300 Hz, where the guitar plays.
- Every sound the player touches went to 6 dB under the music of its page, and keeps half of its old distance to the others. A stamp is still heavier than a click.
- The few with a clear note were tuned to the music. The coins of the store are other ElevenLabs recordings of ours, `coin2` and `coin4` of the loot sound study.
- `InMenu` has the takes of the bar (`Drum_*`) and of the Settings panel (`Cave_Panel*`) for the basement only. A match and My Base keep the louder ones.
- The room, the steel door and the truck were only tuned to the guitar. They stay as background.

New sounds of the menu start from this level: beside the music, not above it.

Made with ElevenLabs (`eleven_text_to_sound_v3`). The four of the basement hold nothing above 700 Hz, so they are mono at 16 kHz, a third of the usual size. Those of the phone already carry the small echo of the room; they are at 24 kHz, and the pencil at 48 kHz. Import with `Tools/Menu/import_menu_sounds.py`. Levels and rhythm are in `AShadyportGallery::MenuSound`, `UI/ShadyportPhone.cpp`, `UI/ShadyportGuildCabinet.cpp` and, for the store, `UI/ShadyportStorePage.cpp`, and for the panel `UI/ShadyportSettingsPanel.cpp` and `UI/ShadyportSettingsWall.cpp`.
