# Sound of the basement

One background for every page of the main menu, approved by the player on 22 December 2026. Nothing here may sound like another place, and nothing like water.

| File | What it is |
|---|---|
| `Cave_Room` | Room tone, 22 s loop |
| `Cave_Steps`, `Cave_Door`, `Cave_Street` | The building above: steps, a steel door, a truck. One of them every 22 to 48 s, never the same twice in a row |
| `Cave_Ring`, `Cave_Key`, `Cave_Lift`, `Cave_Down` | The phone: ring, key, handset up and down |
| `Cave_Pencil`, `Cave_Lamp` | Pencil on the notepad and the lamp over the phone |
| `Cave_Roll`, `Cave_Coin` | The [opening](../../../../../Docs/Identity/Entry.md): the coin rolling on wood, 3.3 s loop, and the knock when it becomes the O. Approved as **Madeira** on 23 December 2026. Import with `Tools/Menu/import_entry.py` |
| `Cave_GuildKey`, `Bunch`, `Latch`, `Door`, `Brush`, `Card` 1 to 3 | The key cabinet: a key, the spare bunch, the latch, the door, the paint and paper or cardboard. Three takes of each, one after the other |
| `Cave_StoreLatch`, `Open`, `Shut`, `Stamp`, `Coin`, `Pencil`, `Weapon`, `Tape`, `Tag`, `Return`, `Page`, `Pass` 1 to 3 | The hard case of the store, kit **Direto**, chosen by the player on 23 December 2026: latches, lid, stamp and coin of an accepted order, pencil of a refusal, weapon, favourite mark, tag, page and choice. Three takes of each, one after the other |
| `Cave_PanelBreaker`, `Button`, `Lever` 1 to 3, `Cave_PanelPaper`, `Tape`, `Latch`, `Lamp`, `Stop`, `Shut` | The electrical panel of Settings: section breaker, button or click of a knob, switch, sheet of keys, tape, latch of the door, lamp, door against its stop and door closing. From the preview approved on 23 December 2026 |

Made with ElevenLabs (`eleven_text_to_sound_v3`). The four of the basement hold nothing above 700 Hz, so they are mono at 16 kHz, a third of the usual size. Those of the phone already carry the small echo of the room; they are at 24 kHz, and the pencil at 48 kHz. Import with `Tools/Menu/import_menu_sounds.py`. Levels and rhythm are in `AShadyportGallery::MenuSound`, `UI/ShadyportPhone.cpp`, `UI/ShadyportGuildCabinet.cpp` and, for the store, `UI/ShadyportStorePage.cpp`, and for the panel `UI/ShadyportSettingsPanel.cpp` and `UI/ShadyportSettingsWall.cpp`.
