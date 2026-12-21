# English names · state of the renaming

State on 21 December 2026. Phases 0 to 4 are in the local commit `a0b01da2`. Phases 5 and 6 are done and have no commit yet. Nothing was sent to GitHub, by instruction of the player.

Goal: Shadyport folders, files and code in English. The PT-PT translation and the FUGA exceptions stay as they are. The documentation text has been translated to English since 21/12. The plan has seven phases, from 0 to 6, approved by the player on 20/12. The 31 proposed names were also approved.

## Tools

- [`Tools/rename_map.json`](../Tools/rename_map.json): the PT→EN map, with terms, decisions (all approved), C++ identifiers, aliases and `runtime_keys`.
- [`Tests/english_names.py`](../Tests/english_names.py):
  - `report`: what is left to translate;
  - `check`: fails if there are new broken references compared with the baseline [`Tests/Fixtures/english_names_baseline.json`](../Tests/Fixtures/english_names_baseline.json), which today has 36;
  - `propose <folder>`: proposed names for a folder.

## Done

| Phase | Result |
| --- | --- |
| 0 | Map, checker and baseline. |
| 1a | `Tools/Compilar.ps1`→`Build.ps1`, `Tools/Testar.py`→`RunTest.py`, `Tools/Copia.py`→`Copies.py`. The old names were removed in phase 6. English verbs in `Bulk.py` (`status edit ready start check success failure validated leave`) and in `Copies.py` (`reserve update release status`). AGENTS.md, Regras/Bulk.md, Regras/Desenvolvimento.md, skills, Docs and Tests updated. |
| 1b | 111 files and folders of `Tools/` and `Tests/` renamed, for example `Tools/Chegada`→`Arrival`, `foz_*`, `barro*`→`clay*`, `*tambor*`→`*drum*`, `Tests/filas.py`→`queues.py`, `bahia_*`→`bay_*`, `*Slide.cpp`. References rewritten in 165 files (Python imports, scripts, docs, skills and C++ comments). In `Source/` only comments changed, so the build is not affected. |

Tests that pass after phase 1b: `Tests/queues.py`, `Tests/Compilar.ps1` (queue), `Tests/QueueGuard.ps1`, `test_layout`, `regras_agentes`, `idiomas` (1737/0) and `english_names` (0 new).

## To do

1. **Leftovers of phase 1**: done on 21/12 (phase 1c). 24 names, among them `Tools/Rua` → `Street`, `Tools/Cais` → `Wharf`, `Tools/Ficha` → `Booking`, `Tools/Atalhos` → `Shortcuts` (the argument `-Tecnicos` is `-Technical`), `Tests/idiomas.py` → `languages.py`, `pele.py` → `skin.py`, `regras_agentes.py` → `agent_rules.py` and `Tests/Compilar.ps1` → `BuildQueue.ps1`. The checks of `QA.py` are called `languages` and `skin`. Map and copy in `output/english-names-1c/`. The Python functions and variables in Portuguese move to phase 4. Inside `Tools/Caldeira`, the project, the C++ module and the `Content` are left for phases 4 and 5.
2. **Phase 2, Docs and skills**: done on 21/12. 316 folders and files with names chosen by hand (`Regras` is `Rules`, `Identidade` is `Identity`, `Futuro` is `Future`), 1844 paths in all, and the root folder `skills/` became `Skills/`. `.agents/skills` and `.claude/skills` stay in lower case because the tools look for that name. The game package now carries `Team.md` instead of `Equipa.md`. Map, backup and scripts in `output/english-names-2/` (`components.json`, `files.json`, `plan.py`, `refs.py`, `hand.py`, `rename.py`, `verify.py`). Left for phases 4 and 5 were the nine accessory codes (`boia`, `astrolabio` and the rest, the same as the game models), the arguments of `catalog.py` (`entrada`, `definicoes`...), the agents `animador` and `revisor`, the `compilar.py` of the hooks and the names of the captures in `ShadyportLocomotionTest.cpp` and `ShadyportWalkthrough.cpp`.
3. **Phase 3, Assets**: on 21/12 all the **folders** moved to English, the main ones (3a and 3b) and 134 subfolders (3c), for example `Equipment/Weapons`, `Weapons/Shipyard`, `Interface/Inventory`, `Shared/Materials` and `Characters/Models/Street`. Unreal resaved 667 `.uasset` in 3c and 641 in 3b. Left on purpose were the proper names and the item codes in the galleries `Equipment/Revision-0x` (`mareta`, `vazante`…), because they are identifiers and change in phase 4. In 3d **731 files** changed inside those folders and 31 `.uasset` were resaved. About 590 were left on purpose and change with phase 4 or 5: those that have the name of the `Content` asset itself (street clothing, grenades, vehicles, door sounds, drum menu) and those that use item codes. Changing them now would mean resaving twice. The names of the files that the generators write in the previews did not change either. Reversal, to keep until the commit: `output/english-names-3b/`, `output/english-names-3c/` (`folders.json`) and `output/english-names-3d/` (`files.json`), each with `content-backup.zip` and `backup/`.
4. **Phase 4, names inside the code**: done on 21/12.
   - **C++**: 113 identifiers in 281 files and 25 files renamed (`ShadyportFarol` → `Lighthouse`, `Estaleiro` → `Shipyard`, `Varanda` → `Balcony`, `Bruma` → `Haze`, `Mare` → `Tide`, `Tambor` → `DrumMenu`, `Gesto10` → `Gesture10`, among others). Comments, test switches, console variables and log marks changed at the same time in the scripts and in the Docs. `ShadyportTradeRules.h` has a `static_assert` that pins the item numbers.
   - **Python**: 336 names in 44 scripts of `Tools/` and `Tests/`. The structure of each file was compared before and after and only the names change. New options: `--thief`, `--gesture repair|cocaine|vest`, `--limit` and `--factor`. New environment variables: `SHADYPORT_GESTURE11_REF`, `SHADYPORT_THIEF_REF` and `GESTURES_OUTPUT`.
   - **Left for phase 6**: `SHADYPORT_TESTAR`.
   - Map, simulation and backup in `output/english-names-4/` (`identifiers.json`, `python-names.json`, `cpp.py`, `pyren.py`, `backup/`).
5. **Phase 5, Content through Unreal**: done on 21/12.
   - **Game resources**: 1262 `Content` files changed through Unreal, with Fix Up, with no redirectors at the end. The content of 1670 resources was compared before and after and is the same. `Pessoas` is `People`, `Equipamento` is `Equipment`, `Frota` is `Fleet`, `Ladrao` is `Thief` and `Rua` is `Street`.
   - **Originals**: 377 files in `Assets/`, with the source record of each resource updated.
   - **Player settings**: `Ficha.ini` became `Booking.ini` and `Rua.ini` became `Street.ini`. On the first read the game renames the old file (`Core/ShadyportSavedFile.h`). The section `Shadyport.Estaleiro` and the keys `Caldeira` are still read when the new ones do not exist yet. Do not remove these reads while there are players with old versions.
   - **Switches**: `-ShadyportFicha*` is `-ShadyportBooking*`.
   - **Grenade study**: `Tools/Caldeira` is `Tools/Caldera`, with the module and the 38 resources. The clothing `Tools/Street/Clothing/Onda` is `Wave`.
   - **Still in Portuguese inside the resources**: material parameters and slots, the shapes `Corpo_` and `Cara_` and the prefix `Porta_` of the `.fvc`. Changing them requires reimporting the meshes. The place names in the map data also stay. `SK_Onda_Raven` comes from the Humanoit FitLab, outside this project.
   - **Licensed folder**: `Content/Shadyport/People/Street/` is in `.gitignore`, as `Pessoas/Rua/` was. Both lines stay while there are copies with the old name.
   - Map, backup and checkers in `output/english-names-5/` (`files.json`, `assets.json`, `content-assets-backup.zip`, `verify.py`, `compare.py`).
6. **Phase 6**: done on 21/12. The `report` is at zero in all scopes.
   - **Removed**: `Compilar.ps1`, `Testar.py`, `Copia.py` and the Portuguese verbs of `Bulk.py` and `Copies.py`.
   - **Shared names**: `Intermediate/Compilar` is `Intermediate/BuildQueue` (`presas` is `held`), `%TEMP%/Shadyport-Testar` is `Shadyport-TestQueue`, `SHADYPORT_TESTAR` is `SHADYPORT_IN_QUEUE`, `output/copias` is `output/copies` (`arquivo` is `archive`), `RESERVA.json` is `RESERVED.json` with `for` and `since`. The mutexes start with `Local\Shadyport-Build-`. The states of Bulk are `edit ready test fix validated`, the answers `NORMAL BULK PENDING COORDINATOR` and the option `--session`. The registrations of the other sessions were carried over.
   - **Files**: the item codes of the galleries `Equipment/Revision-0x` and `Docs/Shipyard/Accessories`, the garage and motorbike models, the grenade cards, the sounds `Slice09` and `Consumables/raw`, the pictures of `Docs/Economy` and the `Bench` of the Caldera study. The kits `kit.zip` keep the old names inside, and so do the keys of `Tools/import_equipment.py` that read them.
   - **Kept on purpose**: `.claude/hooks/compilar.py`, because open sessions load that hook by name, `Coca` (the plant, same word in English) and `Mate` in `SquadMate`.
   - **Redirects**: `[CoreRedirects]` in `Config/DefaultEngine.ini` leads the private files of Raven from the old Portuguese paths to the current ones. The checker ignores `OldName`.

## Risks and notes

- Validated on 21/12 in Unreal: the eight routes of `Tests/city_routes.py` pass on both maps, `Tests/StreetWardrobe.ps1` passes (47 steps) and the 16 Caldera assets find the original, already with the DLL recompiled after phase 3c. After 3d the routes and the wardrobe passed again, with a new build, and the 92 `.blend` find all the textures.
- Validated after phase 5, with a new build of the root: `Walkthrough.ps1 -Scenario Balcony -Pair`, `StreetWardrobe.ps1` (47 steps), the routes of `city_routes.py`, `caldera.py --hd`, `carry_testzone.py net`, `field_inventory.py --sweep` and `--ammo`, the 12 `heist_*.cpp`, `DamageBalance`, `CashRules`, MCP, queues and launcher. The study `Tools/Caldera` also compiles.
- Still failing as before phase 5: `field_inventory.py` without options (line 150) and `--consumables` (line 289), `test_inventory_audio` (83 missing sounds), `test_lighthouse_audio` and `test_slice_audio`.
- Phase 5 updated 191 SHA-256 in `Docs/Identity/Audio-Inventory.csv`, only for the sounds whose value was correct before the resave.
- Validated after phase 4: full build, `Walkthrough.ps1 -Scenario Balcony -Pair` (networked balcony), `StreetWardrobe.ps1` (47 steps), `carry_testzone.py net` (server and two players), the eight routes of `city_routes.py`, `caldera.py --hd` (the four grenades) and 11 of the 12 `heist_*.cpp` tests plus `heist_shift.cpp` with `/I Tests/Journey`.
- Failures that already existed before phase 4: `Tests/check.ps1` stops at `AfterHit(..., Designs[1])==80`, also with the code of the last commit; `Tests/journey_rules.py` looks for `Modes/Home/ShadyportStorage.h` and `Tests/bay_road_routes.py` imports `foz_circuito`, files that do not exist in the project. `Tests/caldera.py` without options and with `--solo` is out of date: it uses the U key, which `UtilityInput` ignores when the field inventory is active, and waits for `players=2` in a count that includes the bots. The code is the same in the last commit.
- `Tests/caldera.py --mist` fails at the limit of the capture `dentro-mira` (variation of 5 to 6 levels, maximum 3). It was not compared with the version before phase 4.
- Three inventory icons (`T_Field_13`, `17` and `21`) have in `Assets/Interface/Inventory` a PNG different from the one that was imported into the game. The resave updated the mark of the original, not the image: it remains to be confirmed whether to reimport.
- When moving another `Assets/` folder: use `output/english-names-3c/resave.py`, `run.py` and `verify.py`, which read the map `folders.json`. `resave.py` corrects all the source records of each file (234 had more than one), and updates the SHA-256 in `Docs/Identity/Audio-Inventory.csv`.
- **Recompile whenever a folder that the C++ reads changes.** `ShadyportFitting.cpp` reads `Assets/Characters/Models/Street/fbx/Clothing` at run time and `ShadyportRunnerAppearance.cpp` reads `Assets/Characters/Atelier.ini`. Between phases 3b and 3c the DLL was left pointing to `Assets/Personagens`, without any error: only the fine fit of the jacket was lost. `Tests/StreetWardrobe.ps1` catches this.
- To move files instead of folders, use the scripts of `output/english-names-3d/`, which read `files.json`. Names built with f-strings or keys (`f'GR12_{k}.wav'`, `'pano5'`) escape searches: they are in `hand.py`.
- `english_names check` shows 29 «new» references after phase 2. They are links that were already broken (deleted previews and recordings) and only changed prefix. The baseline has not been rewritten yet.
- `cena.js`, `anatomia.js` and `Rua_M.glb` keep that name when they refer to `output/knock-anim-1217/`. It was the AWX and syringe copies in `Assets/` that changed.
- The `.blend` files also store paths. `Cabeco_PolyHaven.blend` was saved in Blender 5.2: do not save it in 4.5.
- The `.uasset` of `Tools/Caldera` have an extra `./` or `//` in the path of the original. It is padding to keep the file size and is harmless.
- Also search for Python imports with dots (`Assets.Weapons...`, `Tools.echoes_audio`). Phase 1b left four files broken by this, fixed on 21/12.
- `english_names check` shows 3 «new» references: they were already broken before and only the prefix changed to `Assets/Equipment`. The baseline has not been rewritten yet.
- `test_inventory_audio` and `test_lighthouse_audio` fail because sounds removed by another session are missing (`Recorte09`, `Vaga`, `Salina`).

- For about 3 minutes (20/12, ~23:50) `RunTest.py`/`Testar.py` had a syntax error. It is already fixed. A test launched in that interval refused to start and just needs repeating.
- Backup of the files rewritten in phase 1b: `output/english-names-1b/backup/`, with the record in `apply.txt`. It can be deleted after the commit.
- Failure that comes from another session: `Tests/qa_tools.py` `test_selection`, because `QA.py` lost the `range` check and `Tools/Context.py` still asks for it.
- Careful with line endings: the repository uses `* -text` and the files are in LF. Edit them in binary, because a `write_text` on Windows writes CRLF.
