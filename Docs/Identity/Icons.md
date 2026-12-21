# Shadyport internal icons · Haze

**Family approved for the interface in Salt & Cobalt.** The bag, the Tidal GT, the ferry, the lighthouse and the compass are the reference for the other icons of the game. Reuse these SVGs whenever the same motif appears in the [Haze HUD](HUD.md), on the map or in the menus.

## Choosing the background

The names of the variants indicate the background on which they read best. Both use the same outlines.

- **Cobalt** is the default variant. It uses Salt White (`#FFFFFF`) for the line and Signal Cyan (`#4AD8E8`) for the orientation details. Over the chart or over a scene of variable brightness, place a dark protection behind the glyph.
- **Salt** uses Night Cobalt (`#0C1726`) on light backgrounds. The orientation detail darkens to `#2F8595`, a mix of 57% Signal Cyan with 43% Night Cobalt. The darker ink keeps the small details visible on white.

See the [official palette](Salt-Cobalt-Palette.md) for the other states of the interface.

## Editable originals and atlas order

| Index | Motif | Cobalt · dark background | Salt · light background | Origin in pixels |
| --- | --- | --- | --- | --- |
| 0 | Bag | [SVG](../../Assets/Interface/HUD/HazeIcons/Cobalt/bag.svg) | [SVG](../../Assets/Interface/HUD/HazeIcons/Salt/bag.svg) | 0, 0 |
| 1 | Tidal GT | [SVG](../../Assets/Interface/HUD/HazeIcons/Cobalt/tide-gt.svg) | [SVG](../../Assets/Interface/HUD/HazeIcons/Salt/tide-gt.svg) | 128, 0 |
| 2 | Ferry | [SVG](../../Assets/Interface/HUD/HazeIcons/Cobalt/ferry.svg) | [SVG](../../Assets/Interface/HUD/HazeIcons/Salt/ferry.svg) | 256, 0 |
| 3 | Lighthouse | [SVG](../../Assets/Interface/HUD/HazeIcons/Cobalt/lighthouse.svg) | [SVG](../../Assets/Interface/HUD/HazeIcons/Salt/lighthouse.svg) | 384, 0 |
| 4 | Compass | [SVG](../../Assets/Interface/HUD/HazeIcons/Cobalt/compass.svg) | [SVG](../../Assets/Interface/HUD/HazeIcons/Salt/compass.svg) | 0, 128 |

The [transparent atlas](../../Assets/Interface/HUD/HazeIcons.png) contains the Cobalt variant in RGBA at 512 × 256 px. The 128 × 128 px cells are spread over four columns and two rows. The last three stay empty. Keep the order of the indices and the original transparent margin when updating a drawing.

## Drawing a new motif

1. Confirm whether a motif with the same meaning already exists. Start from the recognisable silhouette of the object in the game.
2. Use a square artboard of 96 units, corresponding to the 24 px grid. The main line is 6.2 units, about 1.55 px at 24 px. Keep the ends and joins rounded and the interior open.
3. Reserve cyan for a detail that helps to identify the object, such as the bag's diamond or the ferry's wave. The silhouette must remain recognisable without colour.
4. Save both variants in their respective folders and compare them at 16, 24 and 32 px on a dark background, a light background and the chart. If the motif enters the atlas, add it to the generator without changing the existing indices.

## Generating and importing into Unreal 5.9

In the Shadyport root, run `node Tools/hud_haze_icons.cjs`. The [generator](../../Tools/hud_haze_icons.cjs) uses Node.js and `@resvg/resvg-js` 2.6.2, the same installation as the fitting room in `.artifacts/bruma-provador`. On a new machine, install it with `npm install --prefix .artifacts/bruma-provador --no-save @resvg/resvg-js@2.6.2`. The canonical SVGs are enough to repeat the generation.

With the path of UnrealEditor-Cmd.exe in `$editorCmd`, run the [importer](../../Tools/import_hud.py) in PowerShell.

```powershell
& $editorCmd (Resolve-Path Shadyport.uproject).Path -run=pythonscript "-script=$((Resolve-Path Tools/import_hud.py).Path)" -BrumaIcons -NullRHI -NoLiveCoding -unattended
```

The `-BrumaIcons` option imports only `/Game/Shadyport/Art/Clay/HUD/HazeIcons.HazeIcons`. The texture uses the UI group, icon compression, sRGB, no mipmaps and streaming disabled.

## Item icons as photographs of the weapons

> **17 December 2026 · approved, to be implemented.** Matte clay was abandoned. The inventory icons become **loot cards with realistic 3D renders**, in the style of the player's reference ([weapons study](../../output/armas-render-1217/preview/index.html), copied in `referencia.png`). The text below records only what is still in the game.
>
> - **Approved finish: "Desgaste".** Edges worn down to the metal or to light paint, irregular roughness, dull varnish and dimmed lenses. Render in Cycles, in profile and on a transparent background, with a soft key, a rim light from behind and a reflection of the strip colour from below.
> - **Background by rarity.** The strip or card has a gradient, a vignette and a slanted divider, as in the reference, but the colour comes from the item's rarity (`Rarity` 0–4): **Common** steel grey, **Uncommon** green, **Rare** red, **Epic** purple and **Legendary** gold, with a halo and a shiny frame. The study shows everything in red and has to be corrected when it is implemented.
> - The count goes in the bottom right corner, in bold white, with the bullets icon.
> - **Not in the game yet.** The weapons are going to be redone in another tone before the final icons are generated. The reusable generator is [build_icon_models.py](../../Assets/Equipment/Weapons/build_icon_models.py) (Blender 4.5, `--props desgaste`). The remaining items follow the same rule when they are redone.

In the field inventory, the items were shown like the weapons: the 3D model lying down, in three-quarter profile, faceted, without background, halo or outline. The **Syringe** (`ShadyportTrade::Seringa`) is the first piece redone this way (17 December 2026). It replaces the 2D proposal «Âmbar», which the player considered different from the weapons.

- **Model:** [Assets/Equipment/Syringe/build_models.py](../../Assets/Equipment/Syringe/build_models.py) (Blender 4.5) generates `SM_Seringa.fbx`, `paleta.json` and the icon [T_Field_20.png](../../Assets/Interface/Inventory/T_Field_20.png). The syringe lies along X, with the needle on the side of the weapons' muzzle. The legendary rarity reads in the gold `DCA03A` of the wings and rings and in the amber liquid `F7921E`.
- **Importing:** `SHADYPORT_EQUIPAMENTO=Seringa` with [Tools/import_equipment.py](../../Tools/import_equipment.py), run by UnrealEditor-Cmd with `-ExecutePythonScript`. It imports `/Game/Shadyport/Equipment/Seringa/SM_Seringa` with the `MI_Equip_*` over `M_Clay` and the icon `T_Field_20`.
- **Where it appears:** the inventory, the hotbar and the action card load `T_Field_20`. The Admin menu and the shops photograph `SM_Seringa` with `ShadyportStudio::Gear`, like the rest of the equipment.
- **Cocaine** (`ShadyportTrade::Cocaine`, 17 December 2026) replaces coffee at the same index. The approved baggie is **Do bolso**: a 4 × 5 cm zip bag, bowed and creased, with a Cobalt `285990` closure. [Assets/Equipment/Cocaine/build_models.py](../../Assets/Equipment/Cocaine/build_models.py) generates `SM_Cocaine.fbx`, `SM_Cocaine.glb`, `paleta.json` and [T_Field_18.png](../../Assets/Interface/Inventory/T_Field_18.png). It is imported with `SHADYPORT_EQUIPAMENTO=Cocaine`. The Haze glyph [cocaina.svg](../../Assets/Interface/HUD/HazeIcons/Cobalt/cocaine.svg), in Cobalt and Salt, serves the HUD, the chart and the menus. The study of the five proposals is in `output/coca-item-1217/preview`.
- When redoing another item, follow the same framing and check it in the cell, in the hotbar and in Admin.
