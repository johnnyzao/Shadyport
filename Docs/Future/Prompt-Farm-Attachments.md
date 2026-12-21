# Prompt · Plantation, bunker and attachment manufacturing

Before pasting:

1. Save the plant GLB in `C:\Users\guiga\Downloads`, preferably under the name `coca_plant.glb`.
2. Close the game, the editor and any sessions you do not need. The PC has 32 GB and each Unreal takes about 3.3 GB.
3. Open a new Codex session at the Shadyport root and paste everything below the line.

The **[assumed]** points are design choices the player has not confirmed yet. Change them here before pasting, if you like.

---

Implement a plantation and manufacturing system in Shadyport. The player brings cuttings and blueprints from Bahia, sets up a clandestine operation in a bunker under the base and comes back later to collect what it produced, even with the game closed.

**This is not work for one session.** You are the orchestrator of a swarm. You open several Codex sessions in parallel, hand out the workstreams below, integrate the result and keep this conversation free for the player. You do not implement the workstreams: you write the contracts and make the connections to the shared code.

Work until the acceptance criteria pass. Do not stop to ask for confirmation of **[assumed]** points. Stop only if a decision is missing that makes the work useless or if there is a risk of losing someone's work.

## The experience

1. In Bahia, the player pulls up a **coca cutting** or opens a **weapon safe** and finds a **blueprint**.
2. They take the blueprint to **Zé Bitola**, a clandestine gunsmith. He deciphers it and returns a **job card**.
3. They leave through the wharf with the cuttings and the card. If they die on the way, they lose them.
4. At the base, they go down to the bunker: rows of pots on tables, floodlights aimed at the plants, a processing bench, another one for weapons and a shelf filling up.
5. They plant the cutting. They can harvest and process by hand for a better yield, or walk away and let the operation work on its own.
6. They put the card in the weapon bench. From then on, the bench knows how to manufacture that attachment and does it by itself.
7. They come back the next day, find the shelf full, choose what to take to Bahia and sell the cocaine to Bitola, use it or lose it in an ambush.

## Rules decided by the player

- **Production with the game closed.** Real time counts until a storage with a limit is full. Nobody has to stay at the base.
- **Optional manual work.** Doing it by hand yields more. Leaving the operation alone yields less, but always works.
- **Attachments are physical items.** They take up inventory, are fitted to the weapon, go with it and are lost on death. The job card stays learned forever.
- **3D plant:** use the GLB the player left in Downloads. It is the only model supplied. Build the rest in Blender, without spending Tripo credits.
- **Map:** the player is the one who will spread the plants and safes around Bahia. You deliver the objects ready to place and an easily edited table of positions, with a few provisional positions so that it can be tested.
- **Cocaine:** the bag already exists in the game, with model, icon, sound and animation. Do not redo it.
- **Upgrades:** there is equipment to put around the plants that increases production.

### Names

| Thing | In the game (English) | In Portuguese |
| --- | --- | --- |
| Plant picked up in Bahia | Coca Cutting | Muda de coca |
| Plant in the pot | Coca Plant | Planta de coca |
| What is harvested | Coca Leaves | Folhas de coca |
| Final product, already existing | Cocaine | Cocaína |
| Blueprint found in the safe | Weapon Blueprint | Plano de armas |
| What the gunsmith returns | Job Card | Ficha de fabrico |
| Gunsmith **[assumed]** | Zé Bitola | Zé Bitola |
| Underground room **[assumed]** | The Basement | A Cave |

Processing is a game abstraction: leaves go in, time passes, bags come out. Do not show or write recipes, reagents, quantities or real techniques in texts, props, code or documentation.

## Initial numbers [assumed]

Put all these values in a single table, in `ShadyportFarmRules.h`.

### Plantation

| Rule | Value |
| --- | --- |
| Initial pots | 4 |
| Initial gift | 1 cutting, only once, to try the cycle straight away |
| Growth | 60 min |
| Manual harvest | 10 leaves per plant |
| Automatic harvest | 15 min after the plant is ready, 6 leaves |
| Plant life | 24 harvests, about 30 hours with nobody there. Then it dries out and the pot is free for another cutting |
| Automatic processing | 5 leaves give 1 bag in 5 min |
| Manual processing | Holding **Interact** for 3 s finishes the current bag |
| Leaf storage | 120 |
| Shelf | 40 bags |

With the automatic harvest and the 4 pots, this gives about 4.8 bags every 75 minutes, and the shelf fills in about 11 hours. With the shelf full, processing stops. With the leaf storage full, the automatic harvest waits and the leaves are not lost.

### Upgrades

| Upgrade | Price | Effect | What appears in the bunker |
| --- | ---: | --- | --- |
| More pots, 2 levels | 5 000 each | +4 pots, up to 12 | Another table with pots |
| Strong floodlights | 7 500 | Growth in 48 min | Larger fixtures and more intense light |
| Ventilation | 5 000 | +1 leaf per automatic harvest | Fans and ducts |
| Irrigation | 10 000 | +2 leaves per automatic harvest | Tank and pipes to the pots |
| Second processing table | 12 000 | 1 bag in 2.5 min | Second bench |
| Large shelf | 8 000 | 80 bags | Larger rack |

### Items in the inventory

| Item | Cells | Stack | Rarity | In the pouch |
| --- | --- | ---: | --- | --- |
| Coca cutting | 1 × 2 | 1 | Uncommon | No |
| Weapon blueprint | 2 × 1 | 1 | Rare | No |
| Job card | 1 × 1 | 1 | Epic | No |
| Attachment | 1 × 1 | 1 | Rare, or epic for Astrolabe, Sunset and Low Mist | No |

The leaves never leave the base, so they are not an inventory item. `FitsPouch` today accepts any one-cell object: exclude these, so that transport carries risk.

### Cocaine and economy

- Bitola buys each bag for **110 credits**. The shop sells it at 180 and the future black market may sell it at a 30% discount, at 126. The buying price must always stay below the lowest selling price, so that nobody profits from reselling. Write a test for that.
- Bags taken from the base enter Bahia as normal field items, with `bPersonal=false`. They take up space, stack up to 10, can be used and are lost on death.

### Attachments

| Rule | Value |
| --- | --- |
| Deciphering a blueprint at Bitola's | 500 credits |
| Blueprint of a part already learned | Bitola buys it for 500 credits |
| Manufacturing | 90 min per part |
| Cost | 600 credits per part, paid on starting |
| Queue | 3 parts, which can be repeated |
| Locker | 12 finished parts |

Use the nine parts that already exist in `ShadyportAccessories`. Each one has its own blueprint, card and item.

| Line | Parts | Effect |
| --- | --- | --- |
| Sight | Buoy, Lighthouse Keeper, Astrolabe | Reduces the visual shake when firing while aiming: 10%, 15% and 20% |
| Grip | Dockside Wrap, Double Stow, Sunset | Reduces the spread on the move: 6%, 9% and 12% |
| Muzzle | Seashell, Backwash, Low Mist | Reduces the visual shake by 8% and 12%. The Low Mist muffles the shot, as it already does |

- Damage, ammunition, rate of fire and field of view do not change. The camera is fixed at 94° and 85° by approved rule. No part changes the crosshair chosen by the player.
- The effect on the spread must be the same on the server and the client.
- The Crag already has its own scope and refuses sights. The remaining combinations must be seen and approved one by one. A part that does not sit well on a weapon becomes incompatible, with a notice, instead of appearing to float.

## What already exists

Checked on 19 December 2026. There is active work in these files, so confirm each reference before using it.

- **Base:** `Core/ShadyportHomeMode.*`. It is an empty plot on the `Menu` map, created by code, where you can already walk around. The HUD is off at the base (`UI/ShadyportHUD.cpp`) and `Bay()` turns off the field inventory there.
- **Falling at the base:** `AShadyportHomeMode::Tick` teleports anyone below Z −350, and the floor goes from Z −312 to −12. An underground bunker needs to change that rule. Do not open a hole in the floor: use a door or a hatch with a short passage through black.
- **Local vault:** `FBase` in `Gameplay/ShadyportBase.cpp` saves `Saved/SaveGames/Base-v1.txt`. The format accepts only 4 or 9 fields and 130 characters. It stores credits, backpack, vest and consumables. **Do not put the plantation in this file.**
- **Bits of the purchased inventory:** `ShadyportTradeRules.h` uses 4 bits per consumable in 64 bits. **Do not add the new items to the `ShadyportTrade::Item` enum.** Use types of their own in `ShadyportFieldGrid`, in the range **150 to 189**: one cutting, nine blueprints, nine cards and nine attachments. The pouch ends at 87 and the loot work reserves from 100 onwards. Confirm that the range is still free and add a `static_assert`.
- **Field items:** `FShadyportFieldItem` in `Gameplay/ShadyportFieldGrid.h`, with a 6 × 5 grid, stacks, rarity and pouch. The transfers are in `ShadyportFieldInventory.cpp`.
- **Selling at the wharf:** there are two paths, `TradeStep` in `ShadyportTrade.cpp` and `CityTick` in `ShadyportCity.cpp`. They only start if there is silk, a watch, cash or the bank bag. `CityReward` with the thief profile opens the base map on the client straight away. **Everything else that was in the backpack disappears.**
- **Containers:** `AShadyportFieldCache`, with the positions in `ShadyportBay::LootSites`.
- **Attachments on weapons:** `Visuals/Characters/ShadyportAccessories.*`, with nine meshes in `/Game/Shadyport/Shipyard/Accessories/`. The choice comes from a settings file, per weapon model, in 6 bits. It reaches the server through `ServerAccessorySet` and is locked during the visit. Today no screen lets you change it. Only the Low Mist has an effect, on the sound.
- **Fittings:** the positions were tuned for weapons that have since been replaced. Expect adjustments on several.
- **Cocaine:** `ShadyportTrade::Cocaine`, with approved use, sound and gesture. The mesh is in `/Game/Shadyport/Equipment/Cocaine/SM_Cocaine`.
- **Interface:** shop page `UI/ShadyportStore.h` and the visual language of the Drum menu.
- **Admin menu:** `UI/ShadyportAdminMenu.cpp`, with `RefreshCatalog`, `Execute` and `Apply`.
- **None of this exists yet:** plants, blueprints, gunsmith, benches, production over time or saving of items brought from Bahia.

## Mandatory architecture

### Pure rules and time

- `Gameplay/Farm/ShadyportFarmRules.h` is plain C++, without Unreal, like `ShadyportTradeRules.h`. A single function advances the state from one instant to another. The open game, the return after hours and the tests all use that function.
- Advance by events (plant ready, harvest, bag made, part made) and not by frames. An absence of a week is calculated in an instant.
- Advancing 10 hours at once gives exactly the same as advancing one minute 600 times.
- Store the time in UTC. If the PC clock goes back, count zero and continue from the new time. Moving the clock forward allows cheating. It is an accepted limit while saving is local.
- Production continues during a visit to Bahia.

### Saving

- A file of its own, `Saved/SaveGames/Farm-v1.json`, with a version. Respect `-ShadyportBayProbe` in the tests, like `VaultFile()`, so that they never touch the player's profile.
- Atomic writing, with a temporary file and the previous copy. A damaged file is never replaced by an empty one: use the copy or show a notice and suspend the plantation.
- If another game window changed the file, refuse to save over it, as `LastSavedBase` does.
- The credits stay in the existing vault. Buying an upgrade or manufacturing touches two files. First record the pending operation with the balance before and after, charge it and only then complete it. On startup, compare the balance and complete or cancel. Closing the game halfway never charges twice or gives the part away.
- Access the credits and the inventory through a small interface. If the new profile from the lobby swarm already exists in the root, use it. If it does not, use `FBase`.

### From Bahia to the base and back

- **Leaving through the wharf:** cuttings, cards, blueprints, loose attachments and attachments fitted to weapons go to the base storage. Unsold bags of cocaine also come back. This applies to both selling paths and also to anyone carrying nothing that sells.
- The server sends the owner a receipt with a unique identifier **before** `CityReward`, because that call changes map. The client saves it and ignores repeated receipts.
- **Entering Bahia:** in the bunker, the player prepares the cargo in a list. On entry, the client takes it out of the storage and the server validates types, quantities and space before creating it. If the connection fails before the server accepts, the load comes back.
- Once accepted, dying, being arrested, abandoning the visit or closing the game loses the cargo. What the player dropped can be picked up by others, only once.
- The city still trusts the player's local file, as it already does with the vault. Do not try to solve that here, but limit everything that arrives from the client.

### Attachments on weapons

- Each weapon now stores its three parts in the item itself, with the same 6 bits of `ShadyportAccessories::Kit`. Include them in `operator==` and in the replication.
- In Bahia, the server derives `AccessorySet` from the equipped weapons and ignores the choice saved on the PC.
- Dragging a part onto the weapon fits it. If there is already another, they swap. Removing requires space. Parts are not touched during a reload.
- The parts follow the weapon when it is dropped, stored in the trunk, looted or swapped.
- In the Wardrobe, the TestZone and the Alpha rooms, all the parts are available and nothing is saved.

## The plant: from the GLB to the game

Apply `Docs/Tripo-Polish.md` in full, with the same care the Ember, the Crag, the Northwind and the Lambo received. Before you start, read `Assets/Vehicles/Lambo/README.md` and a recent `HANDOFF.md` in `Assets/Equipment/Weapons/`. The player cannot be the one who finds the defects.

1. **Find the file** in `C:\Users\guiga\Downloads`. Look for `coca_plant.glb` and, if it does not exist, the most recent GLBs with `coca`, `plant` or `planta` in the name. Open it and confirm that it is a plant. `black duffel bag 3d model.glb` and `white sports car 3d model.glb` belong to other work. If in doubt between two, ask the player and carry on with the rest.
2. **If it is not there yet,** use a simple provisional plant, give notice once and check again on every integration. Do not generate one in Tripo.
3. **Keep the original** intact in `Assets/Environments/Farm/Coca/Original/`, with SHA-256 and origin. Copy, do not move. Always work on copies. If the GLB uses `EXT_meshopt`, which Blender 4.5 does not read, convert it first.
4. **Inspect** from six sides, in grey, with base colour only and with grazing light. Record the defects in the README before correcting them.
5. **Separate** pot, soil, stem, leaves and fruit, with their own materials and cuts along the real boundaries. The pot and the soil are fixed. The leaves disappear on harvest.
6. **Correct** colour stains, shadows baked into the texture, cracks, flipped faces, loose leaves and excess shine. Give the leaves a two-sided material, with some light passing through.
7. **Create five states** from the same model: cutting, young, ready, harvested and dry. They must be distinguishable at 5 metres, without text.
8. **Budget:** up to 10 000 triangles in LOD0, with LOD1 to LOD3. There are 12 plants in the same room, so use instances.
9. **Pivot** at the centre of the pot base, real scale (close to 90 cm with the pot) and simple collision. For Bahia, make a version without a pot, with the base resting on the ground.
10. **Movement** of the leaves, very slight, only with the ventilation on, done in the material.
11. **Validate in Unreal** up close, at a distance, under the bunker floodlights and in the Bahia light. If a defect appears, correct the source and repeat the full inspection.
12. **Deliver** `.blend`, `.glb`, `.fbx`, textures, reproducible script and README with the tests and the limits.

## The bunker

Direction: the basement of someone who started with four pots and lost all sense of proportion. It is cinematic and exaggerated, but readable. It is not a clean laboratory or a cavern.

- **Entrance:** a hatch or a discreet metal door on the surface. Inside, a short staircase and the whole room in view at first glance.
- **Shape:** about 18 × 12 m, 3.5 m high. Concrete, columns, pipes, exposed cables and pools of light. The third person camera must move around without hitting anything. Corridors of 1.8 m at least.
- **Plantation, in the centre:** metal tables with pots in rows and a marked place for each pot still to be bought. Floodlights on tripods and hanging fixtures aim at the plants, with warm magenta and white light, a visible beam and spinning fans.
- **Processing, on one side:** long bench, scales, trays, bags, tape, low lamp and a box of banknotes. Nothing that teaches a real process.
- **Weapons, on the other side:** heavy bench with a vice, tool panel, drawings held up with tape and cold white light. The part being manufactured appears in the vice.
- **Shelf:** shows the bags piling up, in five fill levels. The locker shows the finished attachments.
- **Electrical panel:** the point where upgrades are bought. Each purchase changes the room in the player's sight.
- **Life:** transformer hum, fans, drips and a distant radio. Reuse sounds already approved in the project. Do not spend ElevenLabs credits. Record what was left without sound.
- **Colour:** follow the Salt & Cobalt palette on the screens and signage. Magenta is reserved for the plants.

Build the furniture in Blender, from modular parts, with sources in `Assets/Environments/Farm/`. Budget of 2 000 to 10 000 triangles per part. Limit dynamic lights with shadow to four and use the rest without shadow. Measure the base FPS before and after, under the same conditions.

**Visual approval:** when the room has the right shapes, light and camera, show the player five Unreal captures with different proposals for light and layout, within this direction. Carry on with proposal 1 while they do not answer. The player authorises Astra 6.3 for this work from now on.

## Interaction and screens

- **E** (Interact) at each point: hatch, pot, processing bench, weapon bench, shelf, locker and electrical panel. Respect the key rebound in **Keys**.
- Empty pot: plant. Plant ready: harvest. Plant growing: shows the time left. Dry plant: clear.
- One panel per bench, in the language of the Drum, with mouse, keyboard and **Esc**. It shows what is being done, the time left, the limit and the reason for a stop.
- On entering the base after an absence, show a short summary: leaves harvested, bags made, parts ready and what stopped for lack of space.
- The **Cargo** panel prepares what goes to Bahia: bags, attachments and blueprints still to be deciphered.
- Never show a number that does not come from the real state.
- Write the texts in English in the code, with a translation into European Portuguese.

## In Bahia

- **Wild plant:** **E** for 2 s gives a cutting and the site stays empty for 20 minutes for everyone. The server decides.
- **Weapon safe:** **E** for 6 s, interrupted by damage or by moving away. It contains a random blueprint, with a higher probability for the simple parts, and normal loot. It refills after 30 minutes. Do not use the bank vault or change its mission.
- **Zé Bitola:** an original, fictional character, made with the street characters already approved, at a simple stall. He deciphers blueprints, buys repeated blueprints and buys cocaine. He does not attack and cannot die in this phase.
- **Who can:** only the thief profile. If the crook mask from the lobby swarm already exists, require it too. Arrest seizes cuttings, blueprints, cards, cocaine and loose attachments.
- **Selling to Bitola** cannot use `CityReward` with the thief profile, because that takes the player out of the city. Use the purchase route, `ClientStatement` with code −2.
- **Positions:** a single table, `Gameplay/Farm/ShadyportFarmSites.h`, with type, coordinates and rotation. Put three plants, three safes and one Bitola, provisional, in accessible places more than 30 m from the entries. Explain at the top of the file, in three lines, how to add another. In the Admin menu, an action copies the current position already in the table format, so that the player can spread them quickly.
- The plants and the safes do not appear on the map.

## Swarm execution

### Player authorisations, for this run only

- Up to **11 sessions** at the same time: you and the ten workstreams. It replaces the limit of two agents in `AGENTS.md` and in the global instructions.
- Use of Astra 6.3 (`gpt-6.3-astra`) in the previews, the art direction and the sound, without asking again.
- Commits on `main` and push to `origin/main`, once per validated stage.
- Everything else in `AGENTS.md` stands: no branches, no stashes, three fixed copies, `Tools/Build.ps1`, `Tools/RunTest.py`, anatomy, camera and language.

### Other swarms may be running

There are two more pieces of work, each with its own session, that may run on the same night. **They are independent.** Do not implement anything from them, do not wait for them to finish and do not touch their files.

| Document in `Docs/Future/` | What it does | Folder |
| --- | --- | --- |
| `Prompt-Lobby-Shop-BlackMarket.md` | Lobby, saved profile, house, mask and black market. Wants the three copies | `output/enxame-1219/` |
| `Prompt-Loot-Bay.md` | Heists, containers, missions and interiors in Bahia | `output/loot-bahia/` |

- Your weapon safes are objects of their own. If the loot container system is already in the root, use it underneath and add only the blueprint to the contents. If it has a single function that decides who can rob, use it too.
- Do not save `Baia.umap`. The plants, the safes and Bitola are spawned by code, from the table of positions.
- Check those two folders, the Codex processes and `python Tools/Copies.py status` at startup and before each integration.
- **Reserve one copy at most.** If none is free, go ahead with everything that does not need it: pure rules with native tests, plant, furniture, screens and texts, kept in `output/farm-1219/`. Try again every 10 minutes. Do not take a copy from anyone.
- Do not put incomplete code in the root, not even in new files. Unreal compiles everything there and you would break the others' build.
- If a shared file is being changed by another swarm, prepare your connection as a small block in `output/farm-1219/ligacoes/`, agree the order with the orchestrator of that work and apply it when the file is free.
- If the new house is already in the root, the bunker entrance goes in it. If not, it goes in the current base. Isolate the entry point in a single function, so that it can be changed later in one line.

### How to open sessions

Each workstream is a session of its own, launched with `codex exec` in the background. Create `output/farm-1219/<frente>/` and write the `pedido.md` there.

```powershell
$f='C:\Users\guiga\Projects\Shadyport\output\farm-1219\F1'
$dir='C:\Users\guiga\Projects\Shadyport\output\copies\2'  # the copy you reserved
$p=Start-Process codex.exe -PassThru -WindowStyle Hidden -ArgumentList @('exec','-C',"`"$dir`"",'--skip-git-repo-check','-m','gpt-6.3-astra','-c','model_reasoning_effort=high','-o',"`"$f\final.md`"",'-') -RedirectStandardInput "$f\pedido.md" -RedirectStandardOutput "$f\sessao.log" -RedirectStandardError "$f\erros.log"
$p.Id | Set-Content "$f\pid.txt"
```

- Launch one session, confirm in the log that it started and only then launch the others, 5 seconds apart.
- If one stops, launch another with the same request and the latest `estado.md`. Only end processes you launched, by the saved number.
- If Codex refuses more sessions because of a usage limit, reduce the number and follow the order of priority.
- Each `pedido.md` stands on its own: path of this document, workstream, folder, files it owns, contracts, acceptance criteria and coexistence rules.

### Workstreams and owners

Each file has a single owner. Check the table against the code before launching.

| Workstream | Effort | Mission | Files it owns |
| --- | --- | --- | --- |
| **F1 · Rules** | high | Time, plantation, processing, manufacturing and upgrades, with native tests | `Gameplay/Farm/ShadyportFarmRules.h`, `Tests/FarmRules.cpp` |
| **F2 · Saving** | high | Plantation file, pending operations, receipts and cargo | `Gameplay/Farm/ShadyportFarmStore.*` |
| **F3 · Bunker** (captain of the copy) | high | Room, entrance, lights, interactive objects and visual states | `Gameplay/Farm/ShadyportBunker.*`, `Gameplay/Farm/ShadyportFarmStations.*` |
| **F4 · Screens** | high | Bench panels, upgrades, cargo and return summary | `UI/ShadyportFarmPanel.*` |
| **F5 · Bahia** | high | Wild plant, safe, Bitola and table of positions | `Gameplay/Farm/ShadyportFarmWorld.*`, `Gameplay/Farm/ShadyportFarmSites.h` |
| **F6 · Attachments** | high | Items, fitting, effects and seating on each weapon | `Gameplay/Farm/ShadyportAttachments.*`, `Visuals/Characters/ShadyportAccessories.*` |
| **F7 · Plant** | low | GLB from Downloads, polish, states and import | `Assets/Environments/Farm/Coca/`, `Content/Shadyport/Environments/Farm/Coca/` |
| **F8 · Furniture** | low | Tables, floodlights, benches, upgrades, safe, stall, blueprints and icons | Rest of `Assets/Environments/Farm/` and of `Content/Shadyport/Environments/Farm/` |
| **F9 · Tests and texts** | medium | Inclusion of `Tests/FarmRules.cpp` in `Tests/rules.cpp`, trials in Unreal and over the network, translations and documentation | `Tests/farm*.py`, `Docs/Plantation.md`, texts in `output/farm-1219/textos/` |
| **F10 · Reviewer** | high | Read only. Looks for duplication, losses, trust in the client and races between files | None |

F7 and F8 use `low` effort because `AGENTS.md` asks for it for art direction. Compensate with repeated inspections.

**Only the orchestrator changes the shared files:** `ShadyportFieldGrid.*`, `ShadyportFieldInventory.cpp`, `ShadyportFieldInventoryUI.*`, `ShadyportTrade.cpp`, `ShadyportCity.cpp`, `ShadyportConnection.*`, `ShadyportHomeMode.*`, `ShadyportHUD.cpp`, `ShadyportCharacter.*`, `ShadyportCombat.cpp`, `ShadyportRig.cpp`, `ShadyportAdminMenu.*`, `ShadyportPortuguese.inl` and `AGENTS.md`. The workstreams hand it each connection as an exact block, with the place and the reason. Keep those changes small: they call the new code, they do not contain it.

### Order

1. **Startup.** Read `AGENTS.md`, `Docs/OpenBay.md`, `Docs/Economy.md`, `Docs/Tripo-Polish.md`, `Docs/Identity/Menu.md`, `Docs/Identity/HUD.md`, `Docs/Identity/Camera.md` and `Docs/Identity/Icons.md`. The root has a lot of uncommitted work and the local `main` was 25 commits behind `origin/main`. Sort that out first, with a backup in `output/` and without losing either side. F7 and F8 can start right away.
2. **Contracts.** Write and compile only the shared interfaces: plantation state, advance function, saving operations, receipt, cargo, item types and fitting of parts. Save them in `output/farm-1219/contratos.md`. Once the workstreams have started, only you change them.
3. **Workstreams in parallel.** F1 and F6 first, then F2 to F5, F9 and F10.
4. **First playable integration:** plant, wait with accelerated time, harvest, process and find bags on the shelf after restarting the game.
5. **Second:** Bahia, wharf and return. **Third:** attachments. **Fourth:** final art, upgrades and finish.

**If the quota runs short,** this order applies: plantation cycle at the base, saving and production with the game closed, final plant, Bahia cuttings and selling, attachments, upgrades. A complete plantation is worth more than six half-done systems.

### Coexistence rules, to be copied into every request

- Edit only the files you own. To change another one, leave the exact request in `output/farm-1219/<dona>/pedidos/` and carry on with the contract.
- Only the captain of the copy compiles. The others give notice when their files are coherent.
- Do not run `Tools/Copies.py update` in the middle of the work, because it replaces your code with the root's. `Content` is shared by all the copies. Only the owner of an asset saves it.
- New texts: English in the code and translation in `output/farm-1219/textos/<frente>.txt`.
- Update `estado.md` every 10 minutes: done, to do, blocker and files ready. Do not wait more than 5 minutes for an answer.
- Do not open other sessions, do not make commits and do not undo other people's changes.
- Keep temporary files only in `output/farm-1219/` and clean yours up at the end.

### Machine

- Compile only with `Tools/Build.ps1`, grouping changes. Never call `Build.bat` or kill other people's builds.
- Open the test Unreal only with `Tools/RunTest.py`. The limit of four is for the whole machine, including the other swarms. Use two at most while any of them is active. Below 5 GB of free RAM, do not open any more.
- The pure rules are tested without Unreal. That is where you start.
- The window in which the player is playing is not to be closed.

### Integration

1. At the start, save the list and SHA-256 of the files in the copy.
2. Take to the root only the files changed by their owners. If the root changed in the same file, merge the two versions by hand.
3. Compile the root, run `Tests/check.ps1` and the stage trial. If it fails, return it to the owner and keep the last good version in the root.
4. One commit per validated stage, only with files from this work. Integrate the remote without forcing, push and confirm that `origin/main` has the commits.

## Accept when

**Plantation**
- A new profile plants the gift cutting, harvests by hand, processes and ends up with usable cocaine, without a console.
- With the game closed for 10 hours, simulated by the test clock, the result is the same as leaving it open. With a week, it stops at the limits and nothing goes negative.
- Setting the clock back gives no production and does not block the plantation.
- Closing the process during a purchase, a harvest and a save neither loses nor duplicates anything.

**Bahia**, with a server and two clients
- Two players pull up the same plant at the same time and only one receives the cutting.
- Anyone who leaves through the wharf with only a cutting, with nothing to sell, finds it in the bunker. A repeated receipt does not duplicate it.
- Anyone who dies loses the cargo, the other picks it up and takes it to their base.
- Selling to Bitola pays 110 per bag and the player stays in the city.

**Attachments**
- The full journey works: safe, blueprint, Bitola, card, wharf, bench, 90 minutes, part in the locker, weapon in Bahia and loss on death.
- The other player sees the right part, on the right weapon, including anyone who joins halfway.
- There is a capture of each permitted combination of part and weapon, on both shoulders and aiming, with no parts floating or clipping through the weapon or the hand.
- The TestZone and the Alpha rooms still give everything and save nothing.

**Bunker and plant**
- The five states of the plant and each upgrade can be told apart at a glance. There are captures up close and at a distance.
- The camera does not go through walls and the player does not get stuck, with the room at the maximum level.
- There is an FPS measurement before and after, with the conditions recorded.

**General**
- Cuttings, blueprints, cards, attachments, plant, safe and furniture appear in the Admin menu (`K`). There the plantation time can also be advanced by 1 and 10 hours. That advance does not exist in the final version for players.
- `python Tests/languages.py`, `Tests/check.ps1` and `Tests/field_inventory.py` pass.
- `Docs/Plantation.md` explains the rules and where to change the numbers. `Docs/Economy.md`, which says there are no manufacturing recipes, is updated.

## Out of scope

Other plants, raids on the base, stealing another player's plantation, hired workers, product quality, addiction, online accounts, protection against editing the local files, lobby, house and black market. Leave the plant type in a table, so that another can be added later, but do not create any.

## Delivery

Open the game at the base with `Tools/Shadyport.ps1 Live -Base`, in Development, and tell the player where the hatch is. Start the message with a table of each stage and its state: validated, to validate or to do. For each one, say how to try it, which tests ran and with what result. Show the plant before and after the polish. List the **[assumed]** points for them to confirm and the provisional positions they have to change on the map.

At the end, free the copy, confirm that no session or Unreal you launched was left open and save in `output/farm-1219/continuar.md` what is missing. Do not release any version to the testers.
