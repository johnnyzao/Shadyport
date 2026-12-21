# 2D ammo · Handoff for integration (19/12/2026)

Set of 5 2D ammo icons (Pistol, SMG, Rifle, Sniper and Shotgun) **approved by the player** on 19/12/2026, ready to import into Unreal and connect to the field inventory (`ShadyportFieldInventoryUI.cpp` / `import_field_icons.py`).

**State (19/12/2026):** Integrated in the game. They are types 80 to 84 of `ShadyportFieldGrid` (`AmmoBase`), with the textures `T_Ammo_<Nome>` (cutout, inventory) and `T_Ammo_<Nome>_Card` (Shadow card, `K` menu), imported by `Tools/import_ammo_pictures.py`. The test is `Tests/field_inventory.py --ammo`. Reloading uses up this ammo and the TestZone shop sells it. It does not appear in the Bay loot yet. The limits per stack are the player's (pistol 60, SMG 144, rifle 120, sniper 15, shotgun 24) and replace the `stack_exemplo` values in `ammo.json`. See [magazines and stacks](../../../../Docs/Shipyard-FPS.md).

## Decisions approved by the player

1. **Single composition per stack:** each type uses a single icon of 2 cartridges (1 standing on the right + 1 lying on the left showing the case head and the primer). The stack quantity is drawn in code on top of the card.
2. **Visual style:** the same illustrated/painted language as the weapons (`Assets/Equipment/Weapons/Icons2D/`), sharp dark outline, realistic materials and immediate distinction between the 5 calibres even at 64 px:
   - **Pistol (`pistol`):** classic golden brass, straight and sturdy body, round copper FMJ bullet (`Ember`, `Anchor`).
   - **SMG (`smg`):** same format as the Pistol (straight body, no neck), but in **brushed silver nickel-plated steel**, copper primer, thin copper collar and glossy gunmetal black bullet (`Riptide`, `Northwind`).
   - **Rifle (`rifle`):** brass with heat tint on the shoulder, intermediate neck, copper bullet and olive green M855 tip (`Dune`, `Breaker`).
   - **Sniper (`sniper`):** long magnum in dark bronze with rainbow heat tint, long bullet and black AP tip (`Crag`).
   - **Shotgun (`shotgun`):** ribbed red 12 GA shell with high brass head and copper primer (`Brine`, `Basalt`).
3. **Inventory card:** **neutral** square card in the approved variation **`Sombra`** (no rarities and no count baked into the PNG). There are also transparent PNG cutouts in case the HUD or the inventory draws them on its own background.

## Delivered files

| Folder / File | Content |
| --- | --- |
| `Assets/Equipment/Ammo/Icons2D/cards/shadow/{pistol,smg,rifle,sniper,shotgun}_q{256,128,64}.png` | Neutral square cards in the `Sombra` style (no baked number) at 256, 128 and 64 px |
| `Assets/Equipment/Ammo/Icons2D/cutouts/{pistol,smg,rifle,sniper,shotgun}.png` | Transparent PNG cutouts at original resolution (unmixed from the background, no dark fringe) |
| `Assets/Equipment/Ammo/Icons2D/cutouts/square/{pistol,smg,rifle,sniper,shotgun}_q{256,128,64}.png` | Square transparent PNG cutouts normalised at 256, 128 and 64 px |
| `Assets/Equipment/Ammo/Icons2D/ammo.json` | Catalogue of the 5 calibres and their link to the weapons |
| `Assets/Equipment/Ammo/Icons2D/build_cards.py` | Reproducible script for cutting out and generating the `Sombra` cards |
| `output/concepts/icon_ammo_{pistol,smg,rifle,sniper,shotgun}.jpg` | Original 1024×1024 concepts on a `#18181B` background |
| `output/ammo-2d/index.html` | Approved web preview |

## Quick notes for the integration in Unreal

- Suggested destination for the imported textures (aligned with the weapons in `/Game/Shadyport/Art/Clay/HUD/Inventory/Weapons/T_Weapon_<Name>_<Rarity>`):
  - `/Game/Shadyport/Equipment/Ammo/Icons2D/T_Ammo_Pistol` (from `cards/shadow/pistol_q256.png` or `cutouts/square/pistol_q256.png`, depending on whether the slot draws its own background)
  - `T_Ammo_SMG`, `T_Ammo_Rifle`, `T_Ammo_Sniper`, `T_Ammo_Shotgun`
- Visible texts in code must be in English (`Pistol Ammo`, `SMG Ammo`, `Rifle Ammo`, `Sniper Ammo`, `Shotgun Shells`) with a PT-PT translation in `Source/Shadyport/Core/ShadyportPortuguese.inl` + validation with `python Tests/languages.py`.
- Item rule in `AGENTS.md`: if they are registered as new inventory/drop items, make sure they are visible in the Admin menu (`K`, `ShadyportAdminMenu.cpp`).
