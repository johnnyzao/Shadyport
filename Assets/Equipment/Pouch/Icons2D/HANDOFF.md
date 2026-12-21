# Pouch 2D

Pouch icon supplied by the player on 19/12/2026, in three rarities: Epic (purple), Covert (red) and Legendary (gold). The drawing is the same in all three. Only the colour changes.

- `concept.jpeg` is the original. `build_cards.py` recreates the cutouts and the cards, with the approved weapons generator (Shadow variation). On the cards the pouch is centred.
- `Tools/import_pouch_pictures.py` imports `T_Pouch` (cutout, for the inventory) and `T_Pouch_3` to `T_Pouch_5` (cards, for the `K` menu).
- In the code they are types 85 to 87 of `ShadyportFieldGrid` (`PouchBase`). It takes one cell, does not stack and does not go in the quick bar.
- The test is `Tests/field_inventory.py --pouch`.

## How it works

- The pouch is an extension of the backpack for consumables only. It is put on with one click and sits below the Quick row. Only one can be used at a time.
- It has 2 slots in the purple one, 4 in the red one and 6 in the gold one, one stack per slot. The kits that take two cells in the backpack take a single slot here.
- It accepts ammo, cocaine, syringe, pills, medic kits, canned food, canteen, plates and repair kits. It refuses everything else, including money, silk, watch, weapons, utilities, vests, radio and compass.
- What is inside is used as if it were in the backpack. It responds to the quick keys and to the right button, it serves for reloading and the syringe appears in the knock. Reloading uses the backpack bullets first.
- On death, the worn pouch and what is inside stay. The consumables in the backpack are lost, bought or found, and drop in the player's crate.
- It cannot be taken off with objects inside, nor swapped for one where they do not fit.
- In an Alpha-Tester room, the kit refills on each life and deducts what stayed in the pouch. Solo, in the TestZone, what is lost only comes back when the practice is restarted.

The rules are in `FitsPouch` (`ShadyportFieldGrid.cpp`), `MoveToFieldPouch`, `ClearFieldLoot` and `FieldCarried` (`ShadyportFieldInventory.cpp`). The tests are `Tests/field_inventory.py --pouch` and `Tests/AlphaNet.ps1`.

**To do:** the pouch and what it holds last only for the session. A bought consumable left inside is lost on leaving the Bay. The starting weapons and vest still come back on each life. The pouch has no 3D model, price or place in the loot.
