# Shadyport

![Aerial view of the Bay: Porto and Gaia on the left, the Marina on the right and Middle Island in the foreground](Docs/images/bay.jpg)

Shadyport is a multiplayer game for Windows, made with Unreal Engine 5.9. You enter an open city as a **thief, police officer or civilian**, do your job on foot or by car, and go back to a private base that stays off the servers. Players come and go without restarting anyone else's game.

**In development · 0.4.1** · [Download the installer](https://github.com/johnnyzao/Shadyport-Alpha/releases/latest) or [build it from source](#build-from-source).

[The game](#the-game) · [Getting started](#getting-started) · [Multiplayer](#multiplayer) · [Controls](#controls) · [Development](#development) · [Documentation](#documentation) · [Roadmap](ROADMAP.md)

## The game

| On foot in the Bay | Driving in the Rivermouth Yard |
| --- | --- |
| ![A thief in a yellow jacket faces the Marina, with the minimap, health and hotbar on screen](Docs/images/on-foot.jpg) | ![A green Tidal GT at speed in the test yard, with the speedometer on screen](Docs/images/driving.jpg) |

*Captured in Unreal from development builds. The admin labels come from test sessions.*

### Three roles, one city

| Role | What you do | How you get paid |
| --- | --- | --- |
| 🎭 **Thief** | Search crates and rob the fabric shop or the jewelry store. | Sell on foot at the loading dock: 450 credits for silk, 950 for a watch. |
| 🚓 **Police** | Patrol, follow up reports and arrest suspects on foot. | 450 credits for each arrest. |
| 📦 **Civilian** | Carry packages from the bank to the dock and report suspects. | 300 credits for each delivery. |

Loot is at risk until you sell it. You can hide it in a trunk, drop it or lose it when you are arrested. Gear you buy at the **Tide House** stays yours, even after you are eliminated. The [economy guide](Docs/Economia.md) has every price and rule.

### The Bay

![A street of colored buildings beside the river, with an iron bridge ahead](Docs/images/porto-street.jpg)

A road circuit links **Porto**, **Gaia**, the **Marina** and **Middle Island**. Press **M** to open the map.

### Cars

![The six cars: Tidal GT, Bica and Wharf on the top row, Thunder, Apex and Regent on the bottom row](Docs/images/fleet.jpg)

*Top: Tidal GT, Bica, Wharf. Bottom: Thunder, Apex, Regent.*

The handling is arcade, with drifting, dents and damage. You start with the Bica and can switch cars in the base garage. You can also get out while the car is moving, and it keeps rolling without you.

### Weapons and utilities

| Type | Names |
| --- | --- |
| **Weapons** | Breaker (rifle), Ember (pistol), Anchor (heavy pistol), Brine (shotgun), Crag (precision), Dune (burst carbine), Northwind (SMG), Riptide (suppressed SMG), Basalt (triple pulse) |
| **Utilities** | Mist (smoke), Tremor (HE), Glare (flash), Pitch (molotov), Beacon (signal), Kelp (gas), Echo (decoy) |

### Where to go from the menu

| Menu | What it opens |
| --- | --- |
| **Map** | The Bay, or My Base to pick a role, a car and a server. |
| **Wardrobe** | Face, hair, clothing and accessories for your character. |
| **Test Zone** | The Rivermouth Yard, with all seven weapons, a full vest and healing items. **F5** restocks everything and **F3** opens the shop. |
| **Alpha-Tester** | A combat room for up to four players. |
| **Settings** | General, Video, Controls, Audio, Keys and Crosshair. The game is in English, with European Portuguese as an option. |

## Getting started

### Play

Download `Shadyport-Setup.exe` from the [latest release](https://github.com/johnnyzao/Shadyport-Alpha/releases/latest) and run it. It downloads the game and creates the shortcuts. The Shadyport shortcut then checks for a new version each time you open it.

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

`Check` lists the tools it found. `Build` compiles the editor module and, the first time, creates the `NS_Ricochet` effect from the Niagara plugin in your engine. `Live -Menu` opens the game menu.

To add a **Play Shadyport** shortcut to the project folder, run `.\Tools\Atalhos.ps1`.

**If something fails**

- **Unreal is not found.** Set the `UE_ROOT` environment variable to your engine folder, or add `-EngineRoot 'D:\Path\UE_5.9'` to the command.
- **A character file is only a few lines of text.** It is a Git LFS pointer. Run `git lfs pull` again.
- **The editor reports an error.** Look in `Saved/Logs/Shadyport.log`.

## Multiplayer

**Alpha-Tester** is the quickest way to play together. Everyone needs the same version of the game.

1. One player chooses **Alpha-Tester → Create room** and sends the address shown on screen.
2. The other players type that address on the same page and choose **Join room**.

To play from different homes, use a private network such as Tailscale. Rooms have no password, so do not expose UDP port 7777 to the internet. The [network guide](Docs/Equipa.md#alpha-tester) covers the details.

To run the Bay as a separate server on your own PC:

```powershell
.\Tools\Shadyport.ps1 Live -CityServer
.\Tools\Shadyport.ps1 Live -Base
```

Then join `127.0.0.1:7777` from the base. This server only accepts connections from the same PC.

## Controls

These are the defaults. You can change them in **Settings → Keys**, with up to two keys for each action.

| Action | Key |
| --- | --- |
| Move · look | **WASD** · mouse |
| Sprint · jump | **Shift** · **Space** |
| Crouch, or slide while sprinting | **Ctrl** |
| Fire · aim | Left button · right button |
| Reload · swap with Ember | **R** · **Q** |
| Switch perspective · shoulder | **Z** · **N** |
| Interact · inventory | **E** · **B** |
| Utilities | **U** |
| Enter or exit a car · trunk | **F** · **X** |
| Brake, or drift while turning | **Space** |
| Drop · throw the bag | **G** · **V** |
| Ping | Mouse wheel button or **Y** |
| Report a suspect, as a civilian | **C** |
| Map · scoreboard | **M** · **Tab** |
| Settings · leave to base | **Esc** · **Home** |

## Development

### Commands

Run these from the project root as `.\Tools\Shadyport.ps1 <command>`.

| Command | What it does |
| --- | --- |
| `Check` | Looks for the engine, the build tools, the map and the packaged game. |
| `Build` | Compiles the editor module. |
| `Editor` | Opens the Unreal editor. |
| `Live -Menu` | Opens the menu with Live Coding. |
| `Live -Base` | Opens the private base. |
| `Live -Patio` | Opens the Test Zone. |
| `Live -Wardrobe` | Opens the Wardrobe. |
| `Map` | Regenerates the Bay. |
| `Package` | Creates the Windows game in `Builds/Shadyport/Windows`. |
| `Play`, `Solo`, `Pair`, `Host`, `Join` | Start the packaged game. Add `-FromSource` to use the source version. |

Close the packaged game before you run `Package`, and close the editor before you run `Map`.

### Tests

| Command | What it covers |
| --- | --- |
| `Test -Suite Rules` | C++ rules, map data and sounds, without opening Unreal. |
| `Test` | The quick check: rules, menu, Wardrobe and a two-player session. |
| `Test -Suite Game` | Single-player scenarios: settings, driving, aiming and the Yard. |
| `Test -Suite Network` | Sessions with several clients, including simulated lag. |
| `Test -Suite All` | All of the above. |

Every suite except `Rules` needs a packaged game. The tests run on one PC with the sound off, so they do not replace playing the game.

### Project layout

| Folder | Contents |
| --- | --- |
| [`Source/Shadyport`](Source/Shadyport/) | C++ code: core, gameplay, visuals, interface and audio. |
| [`Content/Shadyport`](Content/Shadyport/) | Assets used by Unreal. |
| [`Assets`](Assets/) | Editable originals: models, art and sound. |
| [`Tools`](Tools/) | Launcher, importers and generators. |
| [`Tests`](Tests/) | Automated tests. |
| [`Docs`](Docs/) | Design decisions and guides. |

### Contributing

Work goes straight to `main`. Pull before you start and run `Test -Suite Rules` before you push. Unreal maps and assets are binary and cannot be merged, so agree on who is editing a file first. Text that players see is written in English, with its Portuguese translation in [`ShadyportPortuguese.inl`](Source/Shadyport/Core/ShadyportPortuguese.inl).

## Current limits

- The game has no matchmaking, public servers or host migration.
- Progress is saved on your PC in a file you can edit. There are no online accounts.
- Prices, payouts and the 24-player limit are still being tested.
- Some shop items do not have their full effect yet. The shop says which ones.

## Documentation

The guides are in Portuguese.

| Guide | Topic |
| --- | --- |
| [Project guide](Docs/Organizacao-FUGA.md) | Folders, shortcuts and Blender setup |
| [The base and the Bay](Docs/BaiaAberta.md) | Roles, garage, inventory and server rules |
| [Economy](Docs/Economia.md) | Loot, shop, vests and backpacks |
| [Vehicles](Docs/Identidade/Veiculos.md) | Speed, weight and braking |
| [Movement](Docs/Locomocao.md) | Crouching and sliding |
| [Camera](Docs/Identidade/Camera.md) | First and third person |
| [Visual style](Docs/Identidade/Baia-em-jogo.md) | Matte clay look and colors |
| [Installer and releases](Docs/Instalador.md) | Sending builds to testers |

## Credits and licenses

The Tidal GT uses Epic's SportsCar body. The project also includes first-person template assets from Unreal Engine 5.9 and an effect based on Niagara's DirectionalBurst. These remain under Epic's license terms.

Fonts keep their licenses in [`Content/Slate/Fonts`](Content/Slate/Fonts/). Credits for other third-party assets are kept beside the originals in [`Assets`](Assets/).

This repository has no license file. Being able to read the code does not give you permission to reuse it.
