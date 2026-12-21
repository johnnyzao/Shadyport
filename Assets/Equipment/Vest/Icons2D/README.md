# Vest 2D

The player supplied the only drawing on 20/12/2026. The inventory and the usage indicator use T_Vest. The shop and the K menu use Shadow cards according to ShadyportFieldGrid::Describe. The four Kevlar levels use 1, 2, 3 and 5 (uncommon, rare, epic and legendary). The old ID 6 is reserved. Old bases convert the common vest to uncommon and keep any charge that exceeds the capacity in the reserve. The colour changes only in the background.

To reproduce, run `python Assets/Equipment/Vest/Icons2D/build_cards.py` at the root and import with `Tools/import_vest_pictures.py` in UnrealEditor-Cmd through Tools/RunTest.py. The destination folder is /Game/Shadyport/Equipment/Vest.
