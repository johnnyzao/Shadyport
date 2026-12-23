# V3 inventory artwork

Approved 22 December 2026 for every inventory item. The player chose **03 Ripstop** for the armor plate. The model stays unchanged. Use this same identity for new icons by default.

## Drawing

Use the actual item as the reference. Preserve its proportions, construction, label, colour and distinguishing marks. Draw a compact, semi-realistic painted cutout with crisp edges, restrained wear and readable material highlights. Weapons use the full-resolution horizontal illustrations from Assets/Equipment/Weapons/Icons2D/cutouts with the same V3 black outline and cast shadow. Preserve their original position and scale. The field inventory draws single-cell items at 80% and gives larger drawings more space. Keep Painkillers upright and use a diagonal pose rising to the right for the remaining items. Match the red head and lightning symbol on its white label. Keep the two blue stripes at the bottom corner of the black ripstop plate. The three lower cash tiers use one stack and 50k uses a brick. Keep quantities and text overlays out of the artwork.

Use transparent originals without an external shadow. Preserve the existing Sombra rarity order, gradient and baseline. No halo. Apply the visible black contour, dense contact shadow and soft downward shadow once with [shadow.cjs](shadow.cjs). Keep the full V3 shadow on new items regardless of footprint. Use a 2.1% rim, 92% contact opacity and 90% cast opacity with a 3.8% downward offset. Weapons and the syringe use the approved lighter treatment with 32% span, 52% contact and 36% cast opacity. Keep the original framing. V3Adaptive is a retained package path only. Check narrow openings and dark edges at 16, 24, 32 and 64 pixels.

## Production

[Originals](Originals/) contains the study artwork for 73 entries. The nine diagonal weapon drawings are archived references only. The V3 importer owns 146 textures including 9 horizontal cutouts and 44 weapon cards in V3Adaptive. Sources are Shadyport weapon, ammo and grenade illustrations, and the approved AI-assisted Shadyport inventory studies. The work uses no Rob Run artwork. [Textures](Textures/) contains the exports for Unreal. [textures.json](textures.json) maps these to their actual package paths. Do not overwrite this set with older family importers. For a new item, register its gameplay ID and Admin entry, save its original here and map its textures in [build.cjs](build.cjs) or [heists.txt](heists.txt). Dispatch code 109 is not a physical item.

Install the pinned Sharp dependency in a project output folder, set NODE_PATH to that folder's node_modules and run node build.cjs. Use the project build and Unreal test queues. Run [import_icons.py](import_icons.py) through the Unreal Python commandlet and repeat with -CheckInventoryIcons in a fresh process to check saved files. Validate in the inventory, hotbar, shops and K menu in Development. Check weapon links with Tests/weapon_catalog.py. Extra rarity variants reuse the base drawing.

Single-cell TestZone oral vials use T_Field_22 (Adrenaline, red ADREX) and T_Field_23 (Regenerator, green ORVEX), each paired with a neutral _Card texture. Apply the full V3 shadow to both vials.
