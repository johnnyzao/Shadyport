# Caldera · 2D icons

The four supplied concepts are in `concepts/` and keep the original images. Mist uses `smoke.png`, Tremor uses `he.png`, Glare uses `flashbang.png` and Kelp uses `gas.png`.

`python Assets/Grenades/Caldera/Icons2D/build_cards.py` reuses the cutout with fringe unmixing and the neutral Shadow card of the ammo family. The inventory and the quick bar use the transparent cutouts and the K menu uses the cards. The PNGs include versions of 256, 128 and 64 px. The quantities are still drawn by the game.

`Tools/import_grenade_pictures.py` imports the 256 px versions as interface textures into `/Game/Shadyport/Caldera/Icons2D`. Use UnrealEditor-Cmd through `Tools/RunTest.py`.
