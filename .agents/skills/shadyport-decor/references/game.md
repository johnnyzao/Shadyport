# Putting it in the game

Only after the player approves the model. Check first whether there is a standing order not to open the game. If there is, build, prepare everything and leave the import and the Unreal tests listed as pending.

## Archive and import

Copy the final sources to `Assets/Environments/<Interiors or area>/<Piece>/final/`: image, `CONTROL.md`, `prop.json`, scripts, sheet if it owns one, GLBs and `.blend`. Correct `sheet` to the new relative path. Then:

```powershell
blender -b <Piece>.blend --python-exit-code 1 -P .agents/skills/shadyport-decor/scripts/export_prop.py
$env:SHADYPORT_PROP='<full path of final>'; python Tools/RunTest.py -n 1 -- <UnrealEditor-Cmd.exe> <Shadyport.uproject> "-ExecutePythonScript=<full path of import_prop.py>" -RenderOffscreen -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics "-abslog=<log>"
```

Look for `PROP_IMPORT PASS` in the log. The importer compares triangles and size with the sources. `/Game/Shadyport/Environments/Interiors` is already in `DirectoriesToAlwaysCook`. Another folder has to be added there, or the piece vanishes from the packaged game.

## Code

Edit source only through Bulk, always chained: `python -B Tools/Bulk.py edit "<task>" && <edit> && python -B Tools/Bulk.py ready`. It refuses during someone's build, and an edit that goes on anyway breaks theirs. Build with `Tools/Build.ps1`.

House and robbery furniture lives in `AShadyportFieldCache`. The block kit draws each model number, and the chest of drawers replaces model 0 in `OnRep_Furniture`:

- Closed is one mesh. When it starts to open, the body and the moving part take its place.
- Load the meshes softly. If one is missing the blocks come back, so the game never shows a hole.
- Late arrivals and dedicated servers take the final position. Everyone else sees the travel.
- Moving parts only block once open, so the server and the clients agree.
- Tick runs only while something moves.
- The names `DrawerTravel`, `SoundDrawers` and `SlidingDrawers` belong to the first piece. When the second opening piece arrives, turn them into one table of model, meshes, movement and sound. Do not copy the block. A door turns around its hinge instead of sliding.

Pieces that only decorate do not belong there: place them with the map, repeated ones as instances, without shadows when small.

**Opening.** Holding E for two seconds opens it, leaves quickly and eases out, and closes again if the key is released. That is the approved feel. `OpenSeconds` sets the time per piece. A lock, a tool or a longer robbery is a gameplay decision and needs the player.

**Reach.** Standalone pieces have their origin on the floor. `Handle()` measures the reach at mid height. Check it for low, tall and wall pieces.

**Loot.** Taking things out uses the single approved gesture. `LootPoint` gives the place the object leaves from. Other loot than desk money and the drawer needs its own request.

**TestZone.** Put one near the entrance, beside the chest of drawers and out of the way (`TendFurniture` in `ShadyportBlock.cpp`). It refills when the player walks away. Any visible name is in English with its pt-PT entry.

## Sound

Follow [shadyport-sound](../../shadyport-sound/SKILL.md), then this, learned with the drawer:

- The sound is the opening, not a hit. A drawer slides, a door turns, a safe lets go. Knocks were rejected as «um som a bater, eu quero a abrir».
- Short and clean. The approved **Direto** is one 0.8 s slide over a two second movement. Slides that lasted the whole movement were rejected as long and noisy.
- Two takes of the same sound, picked at random, one per hold, faded out in 0.08 s if the key is released.
- The movement follows the sound: fast at first, easing out.
- Look in [Furniture](../../../../Assets/Shared/Audio/Furniture/README.md) first. Another wooden drawer can use the same takes.
- Gain 0.14, full level up to 5 m because the camera is behind the player, silent at 14 m.

## Tests

`Tests/drawer_chest.py` looks at the piece in house H1 closed, open and emptied. `Tests/testzone_furniture.py` opens it with E in the TestZone and waits for the refill. `Tests/furniture_photo.py <model>` photographs it outdoors. Extend them for the new piece. In the captures check scale beside the character, floor contact, the open position and that no material is missing.

Inside the houses the only light is blue, so brown wood looks almost black. Do not brighten the texture to fix it. Judge the colour outdoors and tell the player. The light of the houses is still an open decision.

The city frame cost is measured per batch of pieces, before and after. Until it is, say that it was not.

## Close

Update the README of the piece, its row in the inventory and, with sound, `Docs/Identity/Audio-Inventory.csv`. Say in plain words what is in the game and what was not tested.

Commit only when the player asks. Other sessions work in the same folder: take only the files and lines of the piece, leave what others have staged as it is, and compile that set alone before pushing if any file is shared.
