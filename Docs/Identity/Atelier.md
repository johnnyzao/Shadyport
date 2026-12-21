# Shadyport Live · Study in Unreal

## Seeing changes

- The usual workflow uses the Unreal game window with Live Coding. [Training range](../Organization.md#atalhos-técnicos) is equivalent to `Tools/Shadyport.ps1 Live -Range` and opens the Treino map directly. Dock 07 and the Showroom use the normal game palette.

- [Shadyport Showroom](../Organization.md#atalhos-técnicos) is equivalent to `Tools/Shadyport.ps1 Live -Inventory`. It opens the inventory in UnrealEditor in game mode, with Live Coding and the normal look of the project. Esc leads to the pavilion. Another Esc opens the menu, where you can customise the character and play. The experimental atelier adjustments are restricted to training and to the full editor.
- The executable in `Builds/Shadyport/Windows` corresponds to the last delivery installed. The usual review uses the project's sources and content, without new packaging.

**Play Shadyport** opens the menu with `Tools/Shadyport.ps1 Live -Menu`. The technical entry **Shadyport Live** opens the Base directly. To create the optional shortcuts in `Tools/Shortcuts/`, run `Tools/Shortcuts.ps1 -Technical`.

Training with the atelier profile uses `Tools/Shadyport.ps1 Live -Training`. To open the full editor interface, use `Tools/Shadyport.ps1 Live`. The game window runs at 1280 × 800 with a 60 FPS limit. Structural C++ changes may require a new build.

The atelier reads [Assets/Characters/Atelier.ini](../../Assets/Characters/Atelier.ini) in the editor with `-ShadyportAtelier`. When the file changes, the engine applies the camera parameters again. The check happens every 0.55 s. To compare, save `Active=False` and then `Active=True`. Only the profile changes are automatic. C++ changes still require compilation. [Live Coding](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-live-coding-to-recompile-unreal-engine-applications-at-runtime) lets you apply many of them with Ctrl + Alt + F11. Structural changes may require restarting the editor. Close the sessions with Live Coding before a normal external build.

| Field | Function |
| --- | --- |
| HeadScale | Visual scale of the head, from 0.77 to 1.08 |
| Poente and Nascente | Colour on the sleeves, chest and back in hexadecimal RGB |
| Jacket and Denim | Main colour of the jacket and the trousers in hexadecimal RGB |
| Saturation, Contrast and Gain | Saturation, contrast and global gain of the camera |

Adjusting the appearance does not change the collisions, the health or the network simulation. The poses still come from the game animations. The [comparator](../../../.runtime/previews/fuga-unreal/index.html) shows direct captures from the engine. The running pose can vary between captures. It is not a live broadcast.

## Reproduction and validation

With the editor module up to date, run `.\Tests\Walkthrough.ps1 -Scenario Art -Render -Atelier -CaptureDirectory $pasta`, giving an existing, isolated folder. The visit passed in all eight views. In the same run three revisions appeared in the Unreal log, with HeadScale 0.87 → 0.91 → 0.87. The interactive training session recorded the start of Live Coding, the opening of the Bay and the reading of the profile.

The [confirmed GT](Tryout/GT-Impact.png) and the [GT in the garage](Tryout/Garage.png) use the same SportsCar family. The lighting and the camera position are different. The instructions are in the [settings menu](Tryout/Settings.png) and in the [list of controls](Tryout/Controls.png). The [drift](Tryout/Drift.png) is a game capture.

## Studies removed from the selection

Do not integrate the Three.js showroom proposal or the sounds in `Assets/Shared/Audio/Studies`. Visual review goes through Unreal. The audio proposals were refused. The next listening sessions should take place in the match mix. The study code in `Tools/Atelier` and the GLBs in `Assets/Weapons/Studies/Models` remain separate from the game content. The characters of that study, Rybo and Maya, have left the project. To rebuild it, recover `Assets/Characters/Estudos/Barro/Web` from commit `0195b1e`.

The study WAVs were mixed with CC0 samples from [Impact Sounds](https://kenney.nl/assets/impact-sounds) and [Interface Sounds](https://kenney.nl/assets/interface-sounds) by Kenney. The file `Tools/Atelier/audio.py` identifies the samples and the processing. The research references were [FPS menus](https://pt.pinterest.com/search/pins/?q=fps%20game%20main%20menu%20design&rs=typed) and [FPS HUD](https://pt.pinterest.com/search/pins/?q=fps%20game%20hud%20design&rs=typed).
