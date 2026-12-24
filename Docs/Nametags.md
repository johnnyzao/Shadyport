# Nametags and guild emblem

**Status: implemented in code and compiled file by file on 17 December 2026. Validation in Unreal is still missing.** The approved study is [preview 02](../.runtime/previews/shadyport-nametags-02/index.html), with the street Stencil style and the **Stamp** reveal.

## Rules in play

- **Without aiming at them:** each visible player shows only a dot, green for friends and red for any enemy, also in the Bay. Bots count as enemies.
- **Range:** the dot appears up to 50 m.
  - A player counts as visible when the camera has a clear line to the head, chest or hips of the posed body (`ShadyportShot::SightPoints`), not to the movement capsule. A lone arm or foot shows no dot, but aiming at it still reveals the name (24 December 2026).
  - Friends and enemies only appear when they are visible. A wall, the smoke of the Mist or being blinded by a flash hides the dot and the name at once, with no fade (decided on 17 December 2026).
- **Aiming at them:** the dot gives way to the guild emblem, the tag and the name.
  - The target is whatever the shot would hit (`ShadyportShot::Resolve`), as long as it is visible: a shot through smoke or a thin wall does not reveal the name.
  - One name appears at a time. Aiming at another player cuts the previous one at once.
- **Stamp:**
  - Enters in 0.16 s, dropping from 1.4× with a small bounce.
  - Stays another 0.3 s after the aim leaves.
  - Exits in 0.2 s, only fading.
- **Scale with distance:** `clamp(1,15 − d·0,012, 0,6, 1,1)`, with `d` in metres.
- **Colour vision:** swaps the colours for a preset. The enemy becomes a triangle and the friend a ring.

## Settings → General

The General page has three groups (PgUp / PgDn), like Graphics:

- **Nametags:**
  - **Names on aim:** on by default.
  - **Colour vision:** Off, Protanopia, Deuteranopia or Tritanopia. Changing preset resets both colours.
  - **Friend colour:** Lime, Cyan, Blue or White.
  - **Enemy colour:** Red, Orange, Gold, Amber, Rose or Pink.
  - A sample of the dot and the stamp appears next to the rows.
- **Guild emblem:**
  - **Guild:** Off, one of the six presets or Custom. **Enter** pastes a `CLA1.` code copied to the clipboard.
  - **Shape**, **Symbol**, **Accent** and **Accent colour** edit the emblem. Any change switches to Custom.
  - The emblem appears beside the sample names.

The preferences are kept in `GameUserSettings.ini`, in the `[Shadyport.Nametags]` section, with the keys `Vision`, `Friend`, `Enemy`, `Names`, `Guild`, `GuildCode` and `GuildCustom`.

## Preset guilds

The tag has **exactly 3 letters, from A to Z**.

| Guild | Tag | Shape | Symbol | Accent | Colour |
| --- | --- | --- | --- | --- | --- |
| Faroleiros | FAR | Shield | Lighthouse | Bars | Cyan |
| Lota | LOT | Circle | Fish | Wave | Coral |
| Gaivotas | GVT | Diamond | Gull | Dots | Sand |
| Âncora | ANC | Hexagon | Anchor | — | Cyan |
| Foz | FOZ | Banner | Crown | Star | Gold |
| Raio | RAI | Square | Bolt | Slash | Violet |

## Player name

- **Rule:** the name has 3 to 14 letters, numbers, `_` or `-`, the same rule as the guild service (`validAlias`).
- **Where it applies:** the server applies it on entry (`?ShadyportName=`) and on every name change (`AShadyportGameMode::ChangeName`, including `setname`).
- **Missing or invalid name:** a name that is empty, too short or has invalid characters becomes `PlayerNNNN`, unique per player. A long name is cut to 14 characters.
- **Elimination log:** the killfeed shows the same emblem, tag and name as the nametag, for bots too. The monochrome emblem, 20 px and with a shadow, comes first and the tag follows, smaller and slightly faded. For an assist it reads `+ emblema SIGLA Nome`. The server fixes name and tag at the moment of the elimination. Whoever is knocked enters the log when eliminated, whether finished by a shot, by bleeding out or by giving up, with the credit going to whoever knocked them, or to whoever finished them when nobody did the knocking. The practice bots in the Alpha-Tester room also appear, without counting towards the score. The colours still indicate the role (thief or police).
- **Maximum width:** the whole nametag (emblem, tag and name) does not exceed 9 times the text height. A wide name, such as `WWWWWWWWWW`, shrinks the whole stamp instead of growing.

## TestZone bots

- In the TestZone, each bot spawns with a different street name, for example Ruca, Tico or Vasco.
- Five in every six bots have a guild: half use one of the 6 presets and the other half a random tag and emblem. The rest have no guild, to show the case with the name only.
- The server writes these values (`ShadyportNametags::DressBot`) and marks them as signed, so they do not change during the match.
- Bots are never allies, so they always appear in red.
- **Repeat the capture:** `-NametagBots -ShadyportNametagTest=<pasta em output/>` in the TestZone, solo. The log lists the name and guild of each bot and saves `bot-1..4.png` with the aim on them.

## Code

- **`UI/ShadyportGuildEmblem.*`:** emblem geometry on the Haze structure.
  - Grid of 96, stroke of 6.2 and one accent colour.
  - Drawing on the HUD (Canvas).
  - Validation of the tag and the name.
  - `CLA1.` codes, the same as in the study.
  - Compact 16-bit form for the network (`PackLook`).
- **`UI/ShadyportNametags.*`:** drawing on the HUD, preferences and Settings rows.
  - It also has `ServerGuild`, which validates the tag and the emblem on the server.
- **`AShadyportPlayerState`:** `GuildTag` and `GuildLook` are replicated.
  - The client sends its guild with `ServerGuild`, at most once every 2 s, when it changes.
- **Links:** `ShadyportHUD.cpp` calls the nametag right after the Haze canvas, underneath the rest of the HUD. `ShadyportSettings.cpp` and `ShadyportSettingsPanel.*` pass the new rows to the module.

## Limits and pending work

- **Validation in Unreal (17 Dec 2026, DebugGame, TestZone, host + 1 client, 1280×720):**
  - The guild reaches both sides: the host sees `Rival=FAR/530` and the client sees `Johnny=FAR/530`.
  - Without aiming only the red dot appears. On aiming, the `FAR RIVAL` Stamp comes in with emblem and drips. On moving the aim away the name stays 0.3 s and then returns to the dot. The same happens on the client with `JOHNNY`.
  - Settings → General shows the Nametags (friend and enemy samples) and Guild emblem (150 px and 16/24/32 px) groups.
  - The test found and fixed an assert in the emblem's `Paint`, caused by a `TArray::Add` of an element of the array itself.
  - **Occlusion (17 December 2026, TestZone solo):** with the aim on a bot at 8 m, the name appears; a wall between the two hides dot and name; the smoke of the Mist does too; when it clears, the name returns. Result `PASS` in all four steps, with captures in `output/nametag-occl-1217/run1/`. **Repeat:** `-ShadyportNametagTest=<pasta em output/> -NametagOcclusion` on the `TestZone` map; each step logs `SHADYPORT_NAMETAG_OCCLUSION`.
  - **Low cover (24 December 2026):** the same test now has a `2-low-cover` step, where only the top of the capsule clears the wall. Compiled, not run yet.
  - **Not tested yet:** colour vision mode in play, more than two players and the Bay with a squad ticket.
  - **Repeat:** launch the host and the client with `-ShadyportNametagTest=<pasta em output/>`, as in `Tests/ShadyportNametagTest.cpp`. Each window saves `aim`, `linger` and `dot`, and the host also saves `settings-nametags` and `settings-emblem`.
- **Stencil slant:** Canvas text does not slant. What remains is the Archivo stroke in capitals with a shadow, dark halo and paint drips, without the −9° slant of the preview.
- **Origin of the tag and the emblem ([Guilds](Guilds.md)):**
  - `SyncGuild` uses the service guild (`UShadyportGuild::State`) when there is one, with the emblem in `CLA1.`. If the guild has no emblem, it uses the local design.
  - Without a guild in the service, it uses the guild from Settings.
  - In the Bay with a squad, the server writes the tag and the emblem from the signed ticket (`JoinGuildSquad`, `bGuildSigned`). From then on, `ServerGuild` ignores the client.
  - Without a ticket, the server accepts the client's value, after validating the tag and the emblem.
