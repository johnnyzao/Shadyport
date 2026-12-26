# Music of the menu · Guitarra

Chosen by the player on 23 December 2026 from five directions. It plays in the opening and in the basement, never in a match, the city or My Base. Do not remake it or change its character.

| File | What it is |
|---|---|
| `Music_MenuOpening` | Nylon-string guitar alone, 4 bars, 12.632 s, loops while the game loads |
| `Music_MenuTheme` | The theme with the Portuguese guitarra, 20 bars, 63.148 s, loops |

A minor, 76 beats a minute. The theme is at -20 LUFS and the opening at -21. Both are cut from one take, so tempo, key and instruments match. The code is `Audio/ShadyportMenuMusic.cpp` and the player's level is **Settings, Audio, Music**.

- The theme comes in on the first bar line after the coin seats. The opening rings out under it for 0.9 s. When the player skips in the middle of the opening, the theme rises from that bar line over a whole bar (3.16 s) while the opening fades.
- Gain .126, 4 dB less inside a page, gone in 1.2 s on the way to a match.
- It steps back 3 dB for the ring of the phone, the lid and stamp of the store, the doors of the guild and of the panel, and the shot of the bar.

## Origin

ElevenLabs Music v2.5 (`eleven_music_v2_5`), instrumental, 125 s, 23 December 2026, Creator plan, take `tIHtUIuZt3DbgGoZqSFO`. Prompt:

> Dark acoustic crime theme led by a Portuguese twelve-string guitarra, A minor, exactly 76 BPM, steady tempo, instrumental. The first 25 seconds are only one low nylon-string guitar repeating a tense four-bar fingerpicked pattern with long rests. Then the guitarra answers with a short, bright, restrained melodic motif over the same pattern, with a soft palm hit on the guitar body on the backbeat and a low acoustic bass, and the groove stays even until the very end, with no build-up, no flourishes, no fade-out. Intimate, dry, close-miked, melancholic but dangerous, real players.

Licence, read on 23 December 2026: [ElevenLabs Music Terms](https://elevenlabs.io/music-terms), page dated 9 October 2026. Creator is for an individual, needs no credit line and covers a game while it counts as an Indie Game: under 500 000 USD of lifetime revenue for the game and under 1 000 000 USD of game revenue for its maker in the last year. Above that a plan with Studio Games is needed within 60 days. Film, TV and radio are not covered. The page for each model was not read. The plan has to be checked again before a public release.

Import with `Tools/Menu/import_menu_music.py`.
