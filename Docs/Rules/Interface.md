## Interface research

Apply [shadyport-ui](../../.agents/skills/shadyport-ui/SKILL.md) automatically for UI work. Check approved local decisions first. For every open UI question, consult both Game UI Database and OpenGame GUI under the [Studio lookup](Studio.md#referências-externas). This includes menus, inventory, HUD, maps, icons and transitions. Routine fixes and reuse of settled patterns need no external search.

## Menu interface

- The main menu follows the approved [Basement](../../Docs/Identity/Menu.md): the live scene behind and text rows with no plates. Settings is an electrical panel on its wall, with General, Graphics, Controls, Audio, Keys and Crosshair, and the same panel opens in a match. The pages that have not changed yet keep `ShadyportDrumMenu`.
- Keep the title Shadyport on its own. Until the brand is explicitly approved, do not add graphics to the title, slogans, subtitles or secondary phrases. Avoid repeating the selection in cards or labels and never simulate status data. Keep necessary instructions, warnings and action feedback.

## Internal icons · Haze

- Use the [Haze icons in Salt & Cobalt](../../Docs/Identity/Icons.md) by default. Reuse the five approved drawings for the trunk, the vehicle, the ferry, the lighthouse and the compass. The **Cobalt** variant is the main one for the HUD and the map. The **Salt** variant is meant for light backgrounds.
- For new internal icons, follow the same language of line, rounded corners and orientation accents. Keep the SVGs in the family `Assets/Interface/HUD/HazeIcons/` and check legibility at 16, 24 and 32 px. On the map, keep a dark protection behind the light glyphs.

## 2D icons of items, weapons and inventory

- **Inventory V3, approved on 22 December 2026.** Apply [the V3 source artwork and shadow recipe](../../Assets/Interface/Inventory/V3/README.md) to every new or revised item icon across inventory, hotbar, shops and Admin. This includes weapons, ammunition, utilities, equipment, consumables, loot and mission items. Preserve the actual model silhouette, colour, labels and attachments. Keep weapon icons horizontal at their original size and position. Draw single-cell items at 80% in the field inventory grid. Let larger items use more of their footprint and align elongated artwork with the lower-left to upper-right diagonal. Keep Painkillers upright and the remaining items diagonal. Keep a clearly visible black contour, dense contact shadow and soft downward shadow on every new icon. Use the fixed V3 recipe regardless of drawing size. Weapons and the syringe retain their lighter fixed profile. Use charcoal inventory and hotbar backgrounds with rarity fading in to 20% opacity at the bottom. Keep selection independent from rarity. V3 supersedes older icon recipes. Keep the existing rarity system.
- **Look and cut-out:** semi-realistic 2D illustration/painting with a crisp dark outline, tactile materials with subtle wear and immediate legibility at 64 px (with tactical symbols/stencils when they help distinguish the type of item, as on the grenades). Generate the 2D concept on a solid dark background `#18181B` (with no baked shadow, UI text or frame) and cut it out to a transparent PNG with no dark fringe through the same pipeline as `build_weapon_cards.py`. When the item also has a 3D mesh in Tripo, use that same 2D concept in **Image-to-3D** so that the icon and the model in the hand match.
- **Colour backgrounds and cards (approved variant `Sombra`):**
  - **Items with rarity** (weapons and equivalents): generate the cards in the approved variant **`Sombra`** with the official palette and order (`Comum < Incomum < Rara < Épica < Covert < Lendária` — contained gradient, cast shadow and thin rule at the base; Legendary changes only the colour, with no halo or glowing frame).
  - **Items without rarity** (ammunition, grenades, consumables, equipment): deliver the **transparent PNG cut-out** (for slots where the inventory or the hotbar draw their own background) and the **neutral square card `Sombra`** (for the `K` Menu and loot cards).
  - **No numbers in the PNG:** never bake quantities, stacks or ammunition into the image; the numbers are drawn in code on top of the icon.
  - Never leave provisional procedural icons or raw 3D renders that clash with the illustrated family of the inventory.

## Admin inventory and folder names

- **Mandatory item rule:** whenever a new item, weapon, utility, equipment/shop piece, vehicle or playable object is created in Shadyport, it must automatically be visible and spawnable/equippable in the **Admin menu** inside **My Base** (`K`, implemented in `Source/Shadyport/UI/ShadyportAdminMenu.cpp`). Register the new item in its canonical table (`Shipyard::Designs`, `Caldeira`, `ShadyportTrade`, `ShadyportFleet::Catalog`) or as an asset under `/Game/Shadyport/` — if you introduce a new family of items that does not go through those registries, also connect it to `FShadyportAdminMenu::RefreshCatalog()` and `FShadyportAdminMenu::Execute()` in the same piece of work, without the user having to ask.
- **Folder names in the code:** all folders in `Source/Shadyport/` must use English names (e.g. `Equipment`, `Modes/Simulation`, `Modes/Gallery`, `Vehicles`, `Characters`). The project and the files keep the name **Shadyport**.
- **Game language:** English is the main language and European Portuguese is the second. Write in English, in the code, every text the player sees and add the translation in `Source/Shadyport/Core/ShadyportPortuguese.inl` in the same piece of work. Draw them through the existing text helpers, which already translate with `ShadyportText::Show`, or call that function at a new drawing point. For signs in the scenery use `ShadyportText::Sign`. Keep the internal identifiers. At the end run `python Tests/languages.py`. The approved names are in the [inventory](../../Docs/English-Inventory.md) and the title of the game is **Shadyport**.

## Base HUD

Follow [Orbit and Tide](../Identity/HUD.md) for all timed actions and all confirmation pop-ups. Reuse `ShadyportOrbit.h` for progress and `ShadyportTide.h` for confirmations. Preserve the data, the keys and the server authority of each action.
