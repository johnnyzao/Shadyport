# Shadyport HUD · Haze

**Kill feed audience.** At elimination time the server sends one reliable notification per player within 150 m horizontally of the victim, including the boundary. The killer, victim and credited assistant always receive it. Height is ignored. For a delayed elimination use the victim's current position. Run `python Tools/RunTest.py -n 4 -- Tests/DamageNet.ps1 -FeedRadius` for the three-client boundary and participant regression.

**Kill feed - Outline 01.** The player chose proposal 01 from the five kill feed studies. Keep the four latest eliminations at the upper right, newest first, with no background, gradient or end stripe. At 1600 x 900 use a 32-unit right margin, top 26, 30-unit rows and 4-unit gaps. Barlow Condensed Bold names are 19, helpers 17 and guild tags 15. Use 22-unit monochrome emblems, white weapon silhouettes, warm white effects and gold headshots. Thief, police and civilian use #FF7973, #A5D2FF and white. Black outlines and shadows follow only the glyphs. Entry takes 120 ms and the last 300 ms of the 3.89 s lifetime fade out. Capture the reference events in Development with `python Tools/RunTest.py -n 1 -- Tests/HUD.ps1 -City -KillFeed -Width 1920 -Height 1080 -CaptureDirectory outline-check`.

**Minimap column · 21 December 2026.** Approved by the player as proposal 04 · Coluna of the study in `.runtime/previews/shadyport-minimapa-01`. It replaces the round minimap with the steel rim, the eight chambers and the golden tooth. This section prevails over the following ones on the minimap and the objective.

- **Shape.** One rectangle of 246 × 146 at x 32 and y 28, on the 1600 × 900 scale. It has the margin and the width of the health bar, and the 3-unit corner of the hotbar. The positions are in `MiniColumn` (`ShadyportHUDViews.h`).
- **Chart.** Streets light, blocks grey and water dark, 215 m across, always north up. `Tools/build_minimap.py` recolours the city charts into `PortoGaiaMini.png` and `MarinaMini.png`, and `Tools/import_hud.py -CityMini` imports them. The large map on **M** keeps the colour chart.
- **Signals.** White arrow for the player, gold for the objective (held at the edge when it is outside the window), lime for allies.
- **Under the map.** Mode and distance on one line, then the objective, its detail, the place, the city and the pockets, all aligned to the left. No dark band behind them.

**Knocked · Linha · 23 December 2026.** Chosen by the player as proposal 1 of five, studied in the browser. It replaces the dark band in the centre. On the 1600 × 900 scale, 77 units under the crosshair: **KNOCKED** on the left and the seconds left on the right, over a bar of 340 × 8 in Alert Orange. Under it, the use key with **Use syringe** (or **Wait for your squad** without one) and Space with **Give up**, both with the gold line of a held key. The seconds blink in the last 8. During a revive or an injection the bleeding is paused, so the bar goes pale. The keys leave during any timed action and Orbit shows its progress. The code is `ShadyportPrompt::Knocked`.

**Performance line · 23 December 2026.** The first look, a dark plate over the minimap, was rejected by the player the same day: only small letters, no plate, against the very top edge in the top right corner. This look was accepted by the player the same day. **Settings → Graphics → HUD and camera → Performance** has Off (default), FPS and Detailed. One line of 11 units with a thin dark edge on the letters. Detailed adds the 1% low of the last 1000 frames, the frame, game, render and GPU times and, in someone else's match, the ping and the packet loss. It updates twice per second, also shows in the menus and, when off, has no widget. The code is in `Source/Shadyport/UI/ShadyportPerformance.cpp`.

**Driving · Arco Fino · 26 December 2026.** Chosen by the player as proposal 01 of five from the driving HUD study (`output/driving-hud-study`). Right-aligned with the hotbar directly over the scene, with no dark band or box: on the right, a 270° rounded speed arc (radius 39, Salt White turning gold above 85% of the vehicle's top forward speed) framing the centered speed readout (29-unit title digits with full 3-digit clearance up to 299) and `km/h` in Fog in the lower opening; to its left, the vehicle name or priority state (`Bag on board` in gold, `Trunk open`, `Passenger`) over a rounded 156 × 8 integrity bar (Salt White, turning Alert Orange at `<= 40%`). Timed effects and the seat picker sit above this cluster. The code is in `Source/Shadyport/UI/ShadyportHazeHUD.cpp`.

**Drum in the match · 16 December 2026.** Approved by the player and made with Claude, with express authorisation to dispense with Astra 6.3. The HUD, the shops and the admin inventory use the language of the [entry](Entry.md) and the [menu](Menu.md). This section prevails over the following ones on colours and shapes.

![HUD on foot in the Bay](Drum/HUD.jpg)

- **Colour.** The gold `#FFC01A` is the focus: heading, objective, destination, active weapon and warnings. Signal Cyan is kept only for the vest plates and the shield. Orange is still danger.
- **Objective.** The mode carries a golden bullet and the title uses the title typeface in capitals, over a dark band that fades out before the compass. The round minimap of this version was replaced by the column above.
- **Weapon.** The drum turns one chamber per shot and fills during the reload. The large number is the current load. The name of the active weapon sits on a bullet in the shortcut.
- **Driving.** Replaced on 25 December 2026 by **Driving · Minimal** above.

  ![HUD while driving](Drum/Driving.jpg)

- **Captions and notices.** They follow [Captions at the object](#captions-at-the-object--03) and have no band. Timed actions and confirmations follow the two rules after it.

### Captions at the object · 03

Approved by the player on 21 December 2026. Use `Source/Shadyport/UI/ShadyportPrompt.h` in the match.

- `Action` draws the key and what it does on the object. A gold line under the key and the seconds mean that it is held. If the object is outside the view, the caption sits under the crosshair.
- Do not caption what is already obvious: the trunk, loot, furniture that is already open and the stations of the base have no text. Fire and gas only tint the screen.
- The field inventory has no notice strip. For 0.55 s, accepted moves highlight the receiving item in lime. Refusals shake the source outline in orange and show a cross. Tooltips wait until the feedback ends. Closing the inventory clears these signals. Check with `Tests/field_inventory.py --slot-feedback`.
- `Notice` draws the server message. `CityNotice(Message,true)` marks an action that was refused: orange text in the place of the caption. Everything else is an event and goes under the compass, with the next step on the second line.
- Do not announce a success that the player can already see. Do not go back to bands in the centre or at the bottom.

### Confirmations · 02 Tide

Use `Source/Shadyport/UI/ShadyportTide.h` in all confirm or cancel dialogs. The approved reference is the deletion of 120 rounds of ammunition in an earlier preview (Shipyard 07, already withdrawn). Darken the scenery, without a blue box. Show the question, the icon and the quantity when applicable and the data needed for the decision. Preserve the costs, the balance, the hold duration and the real shortcuts.

Use `Centered`, `Heading` and `Action` for the composition. Share `FLayout::Button` between drawing and click. The operation stays in the screen's controller. Do not create a new confirmation where the action is direct.

### Actions with progress · 01 Orbit

Use `ShadyportOrbit::DrawRing` from `Source/Shadyport/UI/ShadyportOrbit.h` for timed actions in the match that do not belong to a hotbar slot (reviving, being revived, injecting while knocked, taking the bag, leaving a car, boarding, selling and opening furniture/caches). **Crosshair ring · 26 December 2026:** approved by the player (Proposal 01 without text) — draws a clean 360° radial ring around the crosshair (`CX, CY`) with a dark casing, neutral track and Drum Gold (`#FFC01A`, or Alert Orange for giving up) fill, with no label or seconds, keeping the center dot clear. Register the action in `Progress` of `ShadyportHUD.cpp` with the start and the end on the player's clock. In UI panels (such as the basement bench), keep `ShadyportOrbit::Draw` next to the action. Do not draw a background band.

- **Consumables and armor plates in the hotbar · 25 December 2026.** Chosen by the player (Proposal 02 with item rarity colour). Instead of drawing Orbit in the centre, active consumables (`Consuming`, `ConsumeStart`, `ConsumeEnd`) fill their closed hotbar slot vertically from bottom to top behind the icon using the item's rarity colour (`Shade(*I, 0.62f)`) with a matching rarity outline and the remaining seconds (`%.1fs`) discreetly at the top of the slot. A consumable used directly from the backpack or pouch without a hotbar shortcut appears in a temporary 52 × 52 slot to the left of the hotbar with the inventory key underneath. The wait between doses (`Cooldown`) still appears on shortcuts of the consumed kind. Medic kits have no cooldown. An interrupted use briefly lifts the retained icon above its shortcut (or the bag for an unbound item), with no central notice. When taking the bag, omit icon and seconds in Orbit.
- Hide during map, inventory or shop. An interruption removes the indicator immediately. Only after reaching 100% is there a 190 ms pulse. The retraction ends at 250 ms, with no tick and no completion message.
- Persistent values of health, protection and weapon reload stay in their own indicators. Do not confuse waiting time with an action in progress.
- Validate in Unreal with `Tests/field_inventory.py --consumables` and `--delete-items` in separate runs via `Tools/RunTest.py`, with `--capture` in output.

### Shops and admin inventory

![Tide House](Drum/Shop.jpg)

![Admin inventory](Drum/Admin.jpg)

All the pages are drawn by `ShadyportStore`. Each owner fills in an `FPage` with the cards and keeps its own purchase rules. The **arrows** and the wheel move through the grid, **Tab** changes section, **Enter** confirms and **F** searches in the admin inventory. In the admin inventory and in the TestZone, clicking a card confirms straight away. In the Tide House the card only selects, because it spends real credits.

The photographs come from `ShadyportStudio`. The game places the real model in a set of its own, with the same lights, lens and background, and photographs it when the card appears for the first time. It keeps the 72 most recent. A new item with a model does not need an image. If the model is missing, the card shows "No photo" and the game log writes `SHADYPORT_PHOTO missing`. The Tide House pieces are imported with `Tools/import_equipment.py`. `SHADYPORT_EQUIPAMENTO=Faltam` imports only the ones that do not exist yet.

**Haze Refined · 16 December 2026.** Proposal 01 was chosen for on foot and driving. It preserves the composition of Haze. It uses Signal Cyan in the objective mode, in the central heading, in the outline of the destination and in the speed. Health and vehicle integrity use rounded bars. The minimap has a double outline and the inactive shortcuts have a discreet lower line. The capture below documents the previous version.

**Contrast reinforcement · 16 December 2026.** Requested by the player after trying Refined in the Bay and made with Claude, with express authorisation to dispense with Astra 6.3. The objective sits on a Night Cobalt background that extends the minimap and fades out before the compass. The speed, the car name and the integrity are on a dark card aligned with the shortcuts. The speed goes to size 50 and the objective to 44. The car name and the objective detail use Salt White.

**Visual direction approved by the player on 12 December 2026 · Series 02, proposal 05.** The words that guide the choice are «discreta, cinematográfica». The Bay fills the screen. The eye finds each signal close to what it refers to.

![Haze in the Bay, with the objective on the left, the compass in the centre and the zone on the right](Haze/InGame/scenes/bay/HUD.png)

## What to preserve

- **The scene in the foreground.** Leave the centre free for the action. Use text directly over the image, with a soft shadow so it can be read both in the garage and in the sun. Reserve the larger surfaces for lookups.
- **Orientation.** Place the objective and the distance in the top left corner, the compass in the centre and the lighthouse next to the place name under the objective, with the pockets below it. The top right corner is reserved for the killfeed. Show the clock when the activity justifies it. The destination marker uses the bag or ferry symbol depending on the objective. The other destinations use a diamond in Signal Cyan.
- **Player state.** At the bottom left, combine the health value with a thin line. Each weapon shows the ammunition inside its own card, in first and third person. The reload fills a cyan line at the base of the active card. While carrying the bag, the delivery gesture takes priority. In admin sessions, **Admin** in gold follows the name above the health bar. The TestZone and the city draw no strip with shortcuts. The keys are in **Settings → Keys**.
- **Typeface and colour.** Use the [Contentor typography](Typography.md) with the [official Salt & Cobalt palette](Salt-Cobalt-Palette.md): Salt White (`#FFFFFF`) for main text, Signal Cyan (`#4AD8E8`) for orientation and focus, Alert Orange (`#FF6B3D`) for critical health, Tactical Lime (`#B8F25A`) for active state/West, Fog (`#A8BDD0`) for metadata and Night Cobalt (`#0C1726`) for surfaces. Distinguish the main value from the caption by size and weight.
- **Map, scoreboard and settings.** Keep the scene visible at the margins, with a translucent background and a clear hierarchy of titles, values and selection. In the demonstration, try **M**, **Tab** and **Esc**.

## Crosshair

The [original crosshair](Crosshair.md) is the dot when not aiming and the smaller point when aiming down the weapon's sight. Each player can edit their own in **Settings → Crosshair**.

## Proximity voice

Hold **V** to talk. **Z** throws the bag. You can change both in **Settings → Keys**. The game preserves custom shortcuts. The icon appears next to your name or in the teammate's orbit when there is audio above the voice threshold. Pressing in silence keeps the icon hidden.

The server only sends the voice to players less than 25 metres away, including teammates. The volume holds up to 3 metres and decreases linearly to silence at 25 metres. When you release the key, open the text chat, lose focus or change team, the game stops the capture. The test `python -B Tests/voice.py --render` uses three local players in the TestZone and synthetic audio, without depending on microphones or headphones.

## Lower bars · 13 December 2026

On the left, each ally has a name, a colour dot, health and respawn status. The cross identifies the player's health. The group shows how many are active. The shield appears during respawn protection and the exclamation mark shows that the player is wanted. In the Bay, the coin shows the balance and the coffee shows the movement bonus while it lasts.

On the right, the name and the ammunition share the footer of the card. In the compact slots, the count has priority over the name. If the equipped weapon loses its shortcut, its card stays visible next to the backpack. The field inventory presents two wide slots and three compact ones. The backpack shows the occupied cells in the 24-cell personal grid. The line next to the city zone still indicates the commercial capacity. The first number of the counter is the bullets in the magazine and the second is the ones you have in the backpack for that weapon. Each weapon keeps its own bullets.

[Function assessment for Shadyport](HUD-Functions.md)

## Haze hits and eliminations · Series 13

The particles and the halo of Hits 03 surround the crosshair in a reference diameter of 6° at 84° of horizontal field. Six warm dots mark the head and four cool ones the body. The Ubuntu digits show the health taken in the match. In Dock 07, **N** activates the mannequin and the examples of 48 and 24.

The local damage confirmation uses [Direto 11 · body 01](../../Assets/Interface/HUD/Feedback11/Direct11_body_01.wav) at 0.88 and [Cinema 10 · head 01](../../Assets/Interface/HUD/Feedback11/Cinema10_head_01.wav) at 1.05. Each event confirmed by the server plays once in 2D, with the zone given by the server and without distance attenuation. It respects the confirmation option and the impact volume. The spatial impact continues for the other players and for whoever landed the hit if they turn the confirmation off. On eliminations, Laura 1 comes in 78 ms later.

To check in Unreal in standalone mode, open `/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1` with `-game -ShadyportHitDistanceProbe -ShadyportAudioProbeVolume=100 -ShadyportAudioProbe=<pasta-absoluta>`. The trial uses bots 6 and 7 at 3 and 65 metres, first body and then head. It repeats the four contacts with shot audio. In the Bay, the same test compares the body with the confirmation on and off.

Each elimination confirmed by the server counts once for the player who got it. The streak restarts on respawning or when more than five seconds pass between eliminations. A hit without an elimination does not extend the window. Dock 07 simulates an elimination on a head contact and restarts the streak when the practice is reset.

The voice and the skull advance through **Elimination → Double Kill → Multi Kill → Ultra Kill → Fantastic → Unbelievable**. From the sixth onwards the same recording and animation repeat, while the counter keeps going up. The previous voice fades out in 25 ms when another starts. The 75 ms pause affects only the animation.

The interpretation approved on 14/12/2026 is [Laura 1](../../Assets/Interface/HUD/Series13/Source/ElevenLabs/Laura-1.mp3). The game loads the six lines from `/Game/Shadyport/Audio/Laura1`. To record the sequence in Unreal in development, open Menu with `-game -ShadyportWardrobe -ShadyportAudioProbe=<pasta-absoluta> -ShadyportAudioProbeSeries` and sound on. The test session records ShadyportAudioProbe.wav and ends. The `-ShadyportFirstKill` option only swaps the opening of the practice for "First Kill".

[Originals and reproduction](../../Assets/Interface/HUD/Series13/Credits.txt) · [Animation shared by the HUD and Dock 07](../../Source/Shadyport/UI/ShadyportHitFeedback.h)

## Haze in game · Approved for the open Bay on 12 December 2026

The [Haze icons in Salt & Cobalt](Icons.md) are the approved reference for the bag, the Tidal GT, the ferry, the lighthouse and the compass. In the HUD and on the chart, the Cobalt variant uses a white line and cyan details. The chart has a slightly cooled grey base and protects the glyphs over the map with a dark plate. The Salt variant is kept for interfaces with a light background.

[Balcony in Unreal](Haze/Unreal.png) · [Review the native captures](Haze/InGame/index.html#bruma) · [Compare with the original](Haze/InGame/index.html#original) · [See the arsenal](Haze/InGame/index.html#arsenal)

The [open Bay](../OpenBay.md) is the official reference for the HUD. The city stays active when someone enters, leaves or extracts. The profile and the activity determine the objectives. The minimap is in the top left corner with the objective below it. At the bottom left, the health of the allies present appears above the player's health, without preset places. **Tab** shows the population by profile. The game's regression tests take place in the TestZone.

The strip in the bottom right corner identifies the selection in cyan. Items without ammunition keep their icon. In the Dock 07 field the ten models of the training catalogue appear in two rows of five. The field arsenal remains independent of the Bay equipment. In the Dock 09 simulation, the strip follows the shop choices in the order of the shortcuts. In the gallery, compare [one slot](Haze/InGame/index.html#primeira), [three choices in the inventory](Haze/InGame/index.html#inventario) and [ten shortcuts](Haze/InGame/index.html#atalhos).

When the player loses health, the four edges of the screen turn coral and fade in about 0.65 s. The centre stays clear. The signal also appears with grenade damage.

### Marking a place

In the Bay and in the Dock 09 simulation, press the mouse wheel or **Y** (defaults of **Ping** and **Ping · 2nd key**) to mark the crosshair point. **M** opens the map and frees the cursor. Click with the left button, or use one of the ping keys over the chart. Return with **M** or **Esc**. Both keys are chosen in **Settings → Keys**, including the side mouse buttons. The button chosen earlier in Controls is recovered. In the Dock 07 shooting range, **M** remains reserved for the targets and **Tab** for the inventory.

- Each player can keep one mark for 20 seconds. A new point replaces the previous one. Repeating less than 2.5 m away erases the mark. The server applies a minimum interval of 250 ms.
- The position is fixed. The side arrow shows the direction when the point leaves the frame.
- The server sends the position to the author and to the authorised allies. In the city, police officers share among themselves. Thieves and civilians have personal marks while there are no private groups.
- The scenery and the metrics come from the match. The chart filter is applied when the texture is generated. The Unreal overlay uses shading and transparency. The original HTML demonstration used CSS blur.

### Reproducing in Unreal 5.9

The shared projection is in `ShadyportChart.h`, the drawing in `ShadyportHazeHUD.cpp` and `ShadyportHUDViews.cpp`, the marking in `ShadyportPings.cpp` and the keys in `ShadyportKeys.cpp`. The Dock 09 chart is imported and its generator left with the old Bay. For the city charts, follow [Two city maps](../OpenBay.md#dois-mapas-de-cidade). The imported texture is `Content/Shadyport/Art/Clay/HUD/HazeChart.uasset`.

Compile ShadyportEditor Win64 DebugGame. Run `Tests/HUD.ps1 -DebugGame -City -CaptureDirectory Bruma/Baia -Width 1600 -Height 900` to capture the reference HUD. Run `python -B Tests/haze_pings.py` for the local network trial, with `--engine` if the installation is on another disk. For the ten Dock 07 slots, use `Tests/Gallery.ps1 -DebugGame -Range -FixedStep -Fps 30 -Width 1600 -Height 900 -CaptureDirectory Bruma/Arsenal`. Each capture opens in the viewer through its own address.

## Visual sound effects

24 December 2026. The option in Settings, Audio, Accessibility has four positions (`ESoundStyle` in `ShadyportSettings.h`). It is off by default. Only sounds that other players can hear appear.

- **Crosshair.** The soft arc around the crosshair, with the icon in the middle of the line.
- **Compass.** Hotbar boxes under the compass, at the bearing of the sound. The line fills as the sound gets closer. Sounds from behind wait at the shorter end, two per side. Messages under the compass move down while this style is on.
- **Icons.** The icon and an arrow, larger when the sound is close.

Vehicle range, 25 December 2026. All three styles use absolute speed for moving cars and motorcycles. The icon appears inside 30 m plus 0.25 m per km/h, capped at 60 m. This gives 35 m at 20 km/h and 50 m at 80 km/h. A visible icon keeps updating for an extra 2 m, still capped at 60 m, then fades over 0.32 s at its last reported position. Throttle changes alone cannot trigger the icon. The local player's own vehicle remains hidden.

Standing footsteps still use two thirds of the audio range (8 m below 540 cm/s, 12 m from 540 cm/s). Crouched steps stay hidden. The cutoff is exclusive. Audio and one-shot cues keep their original ranges.

The icons are always white, in the style of the empty hotbar slots. Coloured icons were refused because they distract. Only the line and the arrow use orange for shots and red for explosions. `Tools/build_sound_icons.py` makes the strip from the cutouts in `Assets/Interface/HUD/Sound`. The study is in `.runtime/previews/shadyport-surdez-02`.

## Inventory and fitting room

The [Wardrobe](../../Assets/Characters/Models/Street/README.md) opens from the menu and shows only the street characters. The sections and options are on the left, with the character on the right.

The first [character editor](Haze/Character/index.html), with Duarte and Leonor, stays as a record. Those models left the game in December 2026.

The [shared Haze base](../../Source/Shadyport/UI/ShadyportHaze.h) brings together the palette, the typography and the drawing of the inventory and Wardrobe controls.
