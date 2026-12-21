# Official Colour Palette · Salt & Cobalt

**Colour direction approved by the player on 13 December 2026** for the interface, the Haze HUD, the final menu (**Farol · Sol da Foz**) and the competitive FPS/TPS legibility of **Shadyport**.

## Official tokens

| Role | Name | Hex | RGB | Main use |
| --- | --- | --- | --- | --- |
| Surface / Night | **Night Cobalt** | `#0C1726` | `12, 23, 38` | Translucent panel backgrounds, reading veils, preloading and context cards. |
| Text / Ivory | **Salt White** | `#FFFFFF` | `255, 255, 255` | Main typography ([Contentor](Typography.md)), crosshair, normal health, ammunition and menu items. |
| Main Accent | **Signal Cyan** | `#4AD8E8` | `74, 216, 232` | In the match HUD: vest plates, shield and own marks. The focus, the compass and the objective use the gold `#FFC01A` of the [Drum](HUD.md). |
| Alert / Critical | **Alert Orange** | `#FF6B3D` | `255, 107, 61` | Critical health, extraction alerts, hostile warnings and the second signature bar of the `Shadyport` wordmark. |
| Allies / Active | **Tactical Lime** | `#B8F25A` | `184, 242, 90` | Allies, server/active state indicator in the Bay and instant peripheral detection. |
| Fog / Secondary | **Fog** | `#A8BDD0` | `168, 189, 208` | Captions, server metadata, secondary compass directions and utilities on standby. |

## Contrast and FPS/TPS legibility

- All the foreground roles on **Night Cobalt (`#0C1726`)** meet **WCAG AA / AAA**:
  - **Salt White** (`#FFFFFF`): **18.0:1** (AAA)
  - **Tactical Lime** (`#B8F25A`): **13.8:1** (AAA)
  - **Signal Cyan** (`#4AD8E8`): **10.6:1** (AAA)
  - **Fog** (`#A8BDD0`): **9.6:1** (AAA)
  - **Alert Orange** (`#FF6B3D`): **6.8:1** (AA+)
- In outdoor scenes with intense sun (**Sol da Foz**), preserve a soft shadow in **Deep Cobalt (`#060D18`)** behind text placed directly over the image.

## Approved final menu and preloading

- **Entry menu:** the **Sol da Foz** photograph (`Assets/Interface/Menu/T_Bay.png` → `/Game/Shadyport/Art/Menu/T_Bay`) with parallax and haze, and over it the [Drum menu](Menu.md), with the focus in gold `#FFC01A`. It keeps the ambient sound of the wharf (`SFX_Harbour`).
- **Preloading:** the [Drum entry](Entry.md).

## Canonical implementation in Unreal Engine 5.9

- **Shared Haze base (Menu, Inventory and Fitting Room):** [Source/Shadyport/UI/ShadyportHaze.h](../../Source/Shadyport/UI/ShadyportHaze.h) (`Ivory`, `Gold`, `Fog`, `Coral`, `Night`, `Lime`)
- **In-game HUD (Canvas):** [Source/Shadyport/UI/ShadyportHazeCanvas.h](../../Source/Shadyport/UI/ShadyportHazeCanvas.h) (`Paper`, `Sand`, `Haze`, `Alarm`, `Night`, `Sea`)
- **Farol menu and preloading:** [Source/Shadyport/UI/ShadyportGalleryUI.cpp](../../Source/Shadyport/UI/ShadyportGalleryUI.cpp)
- **Menu texture importer:** [Tools/import_menu.py](../../Tools/import_menu.py)

## Reference CSS variables (web previews)

```css
:root {
  --surface: #0C1726;
  --surface-deep: #060D18;
  --ink-ui: #FFFFFF;
  --accent: #4AD8E8;
  --alert: #FF6B3D;
  --poente: #B8F25A;
  --nascente: #A8BDD0;
}
```
