# Shadyport

![Shadyport main menu overlooking the Bay, with the revolver cylinder navigation and logo](Docs/images/menu.jpg)

Shadyport is a third-person multiplayer crime-and-pursuit game for Windows, built with **Unreal Engine 5.9**. Enter an open coastal city as a **thief, police officer or civilian**, work on foot or behind the wheel, and return to a private base that stays off the servers. Players join and leave without restarting anyone else's session.

**In development · 0.6.0** · [Download the installer](https://github.com/johnnyzao/Shadyport-Alpha/releases/latest) · [Build from source](#build-from-source)

[🎮 The game](#the-game) · [🚀 Getting started](#getting-started) · [🌐 Multiplayer](#multiplayer) · [⌨️ Controls](#controls) · [🛠️ Development](#development) · [📚 Documentation](#documentation)

## The game

| Driving through Porto with the 0.6.0 HUD | Over-the-shoulder aiming in the Rivermouth Yard |
| --- | --- |
| ![A Tidal GT driving along the Porto waterfront beside the iron bridge, showing the circular minimap, hotbar and speedometer](Docs/images/porto-drive.jpg) | ![Third-person over-the-shoulder aim with the Breaker rifle in the Rivermouth Yard, facing the target range and a Tidal GT](Docs/images/aim-shoulder.jpg) |

*Captured in Unreal from development builds. Admin indicators appear only in test sessions.*

### Three roles, one city

| Role | What you do | How you get paid |
| --- | --- | --- |
| 🎭 **Thief** | Search crates and rob the fabric shop or the jewelry store. | Sell on foot at the loading dock: 450 credits for silk, 950 for a watch. |
| 🚓 **Police** | Patrol, follow up reports and arrest suspects on foot. | 450 credits for each arrest. |
| 📦 **Civilian** | Carry packages from the bank to the dock and report suspects. | 300 credits for each delivery. |

Loot stays at risk until you sell it: you can stash it in a trunk, drop it, or lose it on arrest. Gear bought at the **Tide House** stays yours even after you are eliminated. See the [economy guide](Docs/Economia.md) for every price and rule.

### The Bay

| Aerial overview of the Bay | Waterfront street in Porto |
| --- | --- |
| ![Aerial view of the Bay: Porto and Gaia on the left, the Marina on the right and Middle Island in the foreground](Docs/images/bay.jpg) | ![A street of colored buildings beside the river, with an iron bridge ahead](Docs/images/porto-street.jpg) |

A road circuit links **Porto**, **Gaia**, the **Marina** and **Middle Island**. Press **M** to open the map.

### Vehicles and arcade handling

![The core fleet: Tidal GT, Bica and Wharf on the top row, Thunder, Apex and Regent on the bottom row](Docs/images/fleet.jpg)

*Core fleet shown above — top: Tidal GT, Bica, Wharf; bottom: Thunder, Apex, Regent. The garage also includes the Lambo and Urus.*

- **Arcade handling and drifting.** Tuned for responsive cornering, handbrake drifts (**Space**), body roll, dents and progressive damage. You start with the **Bica** and can switch vehicles in your base garage.
- **Tires and glass.** Tires burst after 4 shots (12 when armored), dropping the wheel onto sparking rims that pull the steering while still letting you drive. Windows shatter on impact and let bullets pass through.
- **Trunks, seats and field repair.** Open the trunk from the driver seat (**E**), swap seats inside the vehicle (**Q**), exit while moving (hold **F**) to leave the car rolling, or repair a wrecked vehicle in 6 seconds with a **Dockhand** repair kit from your hotbar.

### Combat, camera and gear

- **Third-person only.** Fixed **94°** field of view on foot and **85°** aiming over the shoulder (hold right mouse button). Press **N** to switch shoulders at any time — the character mirrors to a left-handed stance in 180 ms. The **Crag** precision rifle is the one exception, opening a variable-zoom scope controlled with the mouse wheel.
- **Three damage zones and knockdown.** Hits register separately on head, upper body and legs with distance falloff, armor plates (**Bastilha**), and a downed state where you can rotate the camera, be revived with a medkit/syringe, or give up.
- **Weapons and utilities.** Nine weapons and seven utilities with arc preview on right-click and throw on left-click:

| Category | Equipment |
| --- | --- |
| 🔫 **Weapons (9)** | **Breaker** (rifle), **Ember** (pistol), **Anchor** (heavy pistol), **Brine** (shotgun), **Crag** (precision), **Dune** (auto rifle), **Northwind** (SMG), **Riptide** (suppressed SMG), **Basalt** (single-shot shotgun) |
| 💣 **Utilities (7)** | **Mist** (smoke), **Tremor** (HE), **Glare** (flash), **Pitch** (molotov), **Beacon** (signal), **Kelp** (gas), **Echo** (decoy) |

### Social and private base

- **Guilds and squads.** Create or join guilds of up to 50 players with custom three-letter tags and emblems, form role-matched squads of up to 3 players, and track verified nametags (hidden behind walls, smoke and flash) and killfeed entries.
- **Voice and chat.** Hold **V** for proximity voice and use match chat across Global, Squad and Guild channels.
- **The Cellar.** Below your private base sits an offline-progressing cellar with planter beds, workbenches and electrical upgrades that keep running while you are in the Bay or offline.

### Where to go from the menu

| Menu | What it opens |
| --- | --- |
| 🗺️ **Map** | The Bay, or **My Base** to pick a role, a vehicle, your cellar and a server. |
| 🛡️ **Guild** | Create, search and manage guilds, emblems, invites and squads. |
| 🧥 **Wardrobe** | Face, hair, clothing, jackets and masks for your character. |
| 🎯 **Test Zone** | The Rivermouth Yard, with all nine weapons, armor, vehicles and healing items. **F5** restocks everything and **F3** opens the shop. |
| 🧪 **Alpha-Tester** | Quick multiplayer rooms for up to four players with admin tools enabled. |
| 🛒 **Store** | In-game catalog and collection management. |
| ⚙️ **Settings** | General, Video, Controls, Audio, Keys and Crosshair. English by default, with European Portuguese available. |

## Getting started

### Play

Download `Shadyport-Setup.exe` from the [latest release](https://github.com/johnnyzao/Shadyport-Alpha/releases/latest) and run it. It downloads the game and creates the shortcuts. The Shadyport shortcut checks for a new version each time you open it.

The installer is not digitally signed, so Windows may show a SmartScreen warning.

### Build from source

You need a Windows PC with:

- **Git** and **Git LFS**
- **Unreal Engine 5.9**, with the templates
- **Visual Studio 2022** or its Build Tools, with the C++ tools for x64, the Windows SDK and the .NET Framework SDK 4.8

In PowerShell, go to the folder where you want the project and run:

```powershell
git lfs install
git clone https://github.com/johnnyzao/Shadyport.git
cd Shadyport
git lfs pull
.\Tools\Shadyport.ps1 Check
.\Tools\Shadyport.ps1 Build
.\Tools\Shadyport.ps1 Live -Menu
```

`Check` lists the tools it found. `Build` compiles the editor module and, on the first run, creates the `NS_Ricochet` effect from your engine's Niagara plugin. `Live -Menu` opens the game menu.

To add a **Play Shadyport** shortcut to the project folder, run `.\Tools\Atalhos.ps1`.

<details>
<summary>If something fails</summary>

- **Unreal is not found.** Set the `UE_ROOT` environment variable to your engine folder, or add `-EngineRoot 'D:\Path\UE_5.9'` to the command.
- **A character file is only a few lines of text.** It is a Git LFS pointer. Run `git lfs pull` again.
- **The editor reports an error.** Inspect `Saved/Logs/Shadyport.log`.

</details>

## Multiplayer

**Alpha-Tester** is the quickest way to play together. Every player must run the same game version.

1. One player chooses **Alpha-Tester → Create room** and shares the address shown on screen.
2. The other players enter that address on the same page and choose **Join room**.

To play across different networks, use a private mesh such as Tailscale. Rooms have no password, so do not expose UDP port `7777` to the public internet. See the [network guide](Docs/Equipa.md#alpha-tester) for details.

To run the Bay as a local dedicated server on your own PC:

```powershell
.\Tools\Shadyport.ps1 Live -CityServer
.\Tools\Shadyport.ps1 Live -Base
```

Then join `127.0.0.1:7777` from the base. This server only accepts local connections.

To run the optional local guild service (Node 24, no external dependencies):

```powershell
node Services/Guilds/local/server.mjs
```

See the [guilds guide](Docs/Guildas.md) for private-network hosting (`--host 0.0.0.0`) and client flags.

## Controls

These are the defaults defined in [`ShadyportKeys.cpp`](Source/Shadyport/Core/ShadyportKeys.cpp). You can rebind them in **Settings → Keys**.

| Action | Key |
| --- | --- |
| Move · look · walk | **WASD** · mouse · **Left Alt** |
| Sprint · jump | **Shift** · **Space** |
| Crouch · slide while sprinting | **Left Ctrl** |
| Fire · aim (Crag scope zoom: wheel) | Left button · right button |
| Reload · swap pistol / change vehicle seat | **R** · **Q** |
| Switch shoulder | **N** |
| Interact · open trunk (driver) · inventory | **E** · **B** |
| Hotbar slots · cycle items | **1**–**0** · mouse wheel |
| Utilities (Caldera) · weapon charm | **U** · **J** |
| Enter or exit vehicle (hold) · look back | **F** · **X** |
| Brake · drift while turning | **Space** |
| Drop bag · throw bag | **G** · **Z** |
| Proximity voice (hold) | **V** |
| Ping | Middle mouse button or **Y** |
| Report a suspect (civilian) | **C** |
| Map · scoreboard · guide | **M** · **Tab** · **H** |
| Settings · leave to base | **Esc** · **Home** |

## Development

### Commands

Run these from the project root as `.\Tools\Shadyport.ps1 <command>`.

| Command | What it does |
| --- | --- |
| `Check` | Checks for the engine, build tools, map and packaged game. |
| `Build` | Compiles the editor module. |
| `Editor` | Opens the Unreal editor. |
| `Live -Menu` | Opens the menu with Live Coding. |
| `Live -Base` | Opens the private base. |
| `Live -Patio` | Opens the Test Zone (Rivermouth Yard). |
| `Live -Wardrobe` | Opens the Wardrobe. |
| `Map` | Regenerates the Bay. |
| `Package` | Builds the Windows package in `Builds/Shadyport/Windows`. |
| `Play`, `Solo`, `Pair`, `Host`, `Join` | Launch the packaged game. Add `-FromSource` to run from source. |

Close the packaged game before running `Package`, and close the editor before running `Map`.

### Tests

| Command | What it covers |
| --- | --- |
| `Test -Suite Rules` | C++ rules, map data and sounds, without opening Unreal. |
| `Test` | Quick smoke suite: rules, menu, Wardrobe and a two-player session. |
| `Test -Suite Game` | Single-player scenarios: settings, driving, aiming and the Yard. |
| `Test -Suite Network` | Multi-client sessions, including simulated latency. |
| `Test -Suite All` | All of the above. |

Every suite except `Rules` requires a packaged build. Tests run locally with audio muted and do not replace human playtesting.

### Project layout

| Folder | Contents |
| --- | --- |
| [`Source/Shadyport`](Source/Shadyport/) | C++ modules: core, gameplay, vehicles, online, visuals, UI and audio. |
| [`Content/Shadyport`](Content/Shadyport/) | Unreal assets and maps. |
| [`Assets`](Assets/) | Editable originals: 3D models, art, textures and audio. |
| [`Services`](Services/) | Local/edge services such as the Guilds service. |
| [`Tools`](Tools/) | Launcher, build queue, importers, exporters and generators. |
| [`Tests`](Tests/) | Automated rules, gameplay and network test suites. |
| [`Docs`](Docs/) | Design specs, identity references and guides. |

### Contributing

Work goes directly to `main`. Pull before starting and run `.\Tools\Shadyport.ps1 Test -Suite Rules` before pushing. Unreal maps and assets are binary and cannot be merged, so coordinate before editing shared assets. Player-facing strings are written in English, with European Portuguese translations in [`ShadyportPortuguese.inl`](Source/Shadyport/Core/ShadyportPortuguese.inl) (validated with `python Tests/idiomas.py`).

## Current limits

- No public matchmaking, dedicated public servers or host migration yet.
- Progress is saved locally on your PC (`Saved/SaveGames/`). Online accounts are not required; guild identity is stored locally with Windows DPAPI.
- Prices, payouts and the 24-player cap are still under balancing.
- Some shop and cellar integrations are still in progress.

## Documentation

Project guides are written in European Portuguese.

| Guide | Topic |
| --- | --- |
| [Project guide](Docs/Organizacao-FUGA.md) | Folders, shortcuts and Blender setup |
| [The base and the city maps](Docs/BaiaAberta.md) | Roles, garage, inventory and server rules |
| [Economy](Docs/Economia.md) | Loot, shop, vests and backpacks |
| [Damage by zone](Docs/DanoPorZona.md) | Weapon profiles, head/torso/leg multipliers and range |
| [Vehicles](Docs/Identidade/Veiculos.md) | Arcade handling, tire bursts, seats, trunks and repairs |
| [Camera](Docs/Identidade/Camera.md) | Third-person shoulder camera and Crag scope |
| [Movement](Docs/Locomocao.md) | Crouching and sliding |
| [Guilds and squads](Docs/Guildas.md) | Guild service, emblems, invites and presence |
| [The Cellar](Docs/Plantacao.md) | Offline planting, workbenches and upgrades |
| [Visual style](Docs/Identidade/Baia-em-jogo.md) | World look, materials and palette |
| [Installer and releases](Docs/Instalador.md) | Packaging and releasing builds to alpha testers |

## Credits and licenses

The Tidal GT uses Epic's SportsCar base body. The project also includes Unreal Engine 5.9 template assets and an effect based on Niagara's `DirectionalBurst`, which remain under Epic's license terms.

Fonts keep their licenses in [`Content/Slate/Fonts`](Content/Slate/Fonts/). Credits for other third-party assets are kept beside their originals in [`Assets`](Assets/).

This repository has no license file. Read access does not grant permission to reuse or redistribute the code or assets.
