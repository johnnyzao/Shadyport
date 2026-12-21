# Prompt · Lobby, legal shop, house and black market

Open a new Codex session at the Shadyport root and paste everything below the line. That session is the orchestrator and opens the others. The points marked **[assumed]** have not yet been decided by the player.

Before pasting, close the game, the editor and any sessions that do not need to stay open. Each Unreal takes about 3.3 GB and the PC has 32 GB.

---

Implement the player's initial journey in Shadyport: arriving in the city, lobby with a legal shop, travel through the map, loot in Bahia, life as a crook or as police, buying a house and the black market.

**This is not work for one session.** You are the orchestrator of a swarm: you open several Codex sessions in parallel, hand out the workstreams below, put the result together and keep this conversation free for the player. Do not implement the workstreams yourself.

## Swarm execution

### Player authorisations for this run

- You can have up to 15 sessions at the same time: you and the 14 workstreams in the table. This replaces, for this run only, the limit of two specialists in `AGENTS.md` and in the global instructions.
- I authorise Astra 6.3 (`gpt-6.3-astra`) for the previews, the art direction and the sound of this work, without asking again.
- Everything else in `AGENTS.md` stands: work on `main`, no branches or stashes, three fixed copies, `Tools/Build.ps1`, `Tools/RunTest.py` and respect for the work of the other sessions.

### Clock

The window runs from **22:32 to 00:00**. Confirm the system time on every pass.

| Time | What happens |
| --- | --- |
| 22:32 | D1, D2, D3, D4 and D6 start straight away, since they do not depend on code. The orchestrator does the preparation and the contracts. |
| 22:47 | Contracts compiled and copied to the three copies. Workstreams A, B and C and the reviewer D5 start. |
| 23:15 | First integration into the root, with whatever already compiles. |
| 23:35 | Second integration. From here on nothing new is started. |
| 23:45 | Only corrections, tests of the full journey and commits. |
| 00:00 | Final report, even if work is missing. |

If the contracts are not ready at 22:52, cut them down to what workstream A needs and start. Do not wait for a late workstream to integrate the others.

**If time runs short, this order applies:** stages 1 and 2, then 4, 3, 5, 6 and 7. A working new profile → shop → Bica → Bahia → wharf journey is worth more than eight half-done stages. Never declare ready a stage that did not meet the criteria.

The intention is to use the quota until midnight on useful work. When a session finishes, give it the next item from the **Reserve work** list. Do not repeat work or launch agents just to spend.

### How to open sessions

Codex on this PC limits each session to two agents. So each workstream is a **session of its own**, launched with `codex exec` in the background. The 14 requests are already written in `output/enxame-1219/<frente>/pedido.md` and so is the launcher:

```powershell
powershell -ExecutionPolicy Bypass -File output\enxame-1219\lancar.ps1 -Frente D1,D2,D3,D4,D6
```

The launcher chooses the folder, the model and the effort of each workstream, waits 5 seconds between them and does not open the same one twice. The log is kept in `sessao-<hora>.log` and the answer in `final.md`, in the workstream's folder.

- Launch only D4 first and confirm in the log that it started. Only then launch the rest.
- If a session stops, launch the same workstream again: it continues from its `estado.md`. D5 does one review at a time. Relaunch it after each integration. Only end processes you launched, by the saved number.
- If Codex refuses more sessions because of a usage limit, lower the number and continue in order of priority.

If you change the workstream table, the coexistence rules or the **Machine** section, run `python output/enxame-1219/gerar.py` to rebuild the requests before launching them.

### Workstreams and file owners

Each file has **a single owner**. Check the table against the current code during the preparation and correct it before launching the sessions.

| Session | Folder | Mission | Files it owns |
| --- | --- | --- | --- |
| **A1** · captain of copy 1 | Copy 1 | Profile, saving, inventory travel, credits and selling (stage 2) | `ShadyportBase.cpp`, `ShadyportTrade.*`, `ShadyportTradeRules.h`, `ShadyportTradeUse.cpp`, `ShadyportConnection.*`, `ShadyportGame.cpp`, `ShadyportGameMode.h`, new `ShadyportProfile.*` |
| **A2** | Copy 1 | Rarities, death, pouch, loot draw, test inventory (stages 1 and 2) | `ShadyportFieldGrid.*`, `ShadyportFieldInventory.cpp`, `ShadyportFieldCache.*`, `ShadyportAlpha.*` |
| **A3** | Copy 1 | Rarities and pouch on the screens, Admin menu, removing the Tide House from the interface (stage 1) | `ShadyportFieldInventoryUI.*`, `ShadyportFieldInventoryInput.cpp`, `ShadyportAdminMenu.*`, `ShadyportTradeUI.cpp` |
| **B1** · captain of copy 2 | Copy 2 | Civilian and crook rules, firing, damage and checking ammunition on reload (stages 2 and 3) | `ShadyportCharacter.*`, `ShadyportCombat.cpp`, `ShadyportCaldera.*`, `ShadyportSquad.cpp`, `ShadyportPlayerState.h`, `ShadyportKeys.*`, new `ShadyportRoles.*` |
| **B2** | Copy 2 | Police, slots, arrest, salary, reputation, notices and HUD (stage 3) | `ShadyportCity.*`, `ShadyportHUD.cpp`, `ShadyportHazeHUD.cpp`, `ShadyportNametags.*` |
| **B3** | Copy 2 | Mask in the look and its section in the editor (stage 3) | `ShadyportStreet.*` |
| **C1** · captain of copy 3 | Copy 3 | Lobby, seller, police station, Bica delivery and edges (stage 4) | New files in `Gameplay/Modes/Lobby/` and the lobby level |
| **C2** | Copy 3 | World map, menu, travel, house, storage, computer and catalogue of the two shops (stages 4 and 5) | `ShadyportWorldMap.*`, `ShadyportMenu.h`, `ShadyportHomeMode.*`, `ShadyportStore.*`, new files in `Gameplay/Modes/Home/`, new `ShadyportShops.*` and `ShadyportTravel.*` and the house level |
| **D1** | `output/` | Preview with five proposals for the lobby and the seller | Only its own folder in `output/` |
| **D2** | `output/` | Study of the gesture of putting the mask on, with five proposals and a provisional mask (stage 7) | Only its own folder in `output/` |
| **D3** | Root | New tests and adaptation of the existing ones (stage 8) | `Tests/` |
| **D4** | Root | Translations and documentation (stage 8) | `ShadyportPortuguese.inl`, `Docs/` and `AGENTS.md` |
| **D5** | Read only | Continuous review of item duplication, server authority and losses on death | None |
| **D6** | Root, only in study folders | Alternative cinematic of the arrival in the city, only for the player to compare (version B). It does not go into the game | `output/enxame-1219/D6/` and `Content/Shadyport/Studies/ArrivalB/` |

The orchestrator is the only one that writes code in the root and makes commits. D3 and D4 are the exception for the files in their row.

**Outside the swarm: the opening cinematic.** It is not done yet. It has a request of its own, `Docs/Future/Prompt-Arrival-Cinematic.md`, which the player launches in another session when they want. It includes character creation, the name and taking Booking out of the first entry. It is version A. D6 makes a separate version B, as a study, and the other workstreams do not deal with cinematics. That request reserves for its session `ShadyportBooking.*`, `ShadyportGalleryUI.cpp`, `ShadyportGallery.*`, `ShadyportGalleryStreet.cpp` and the new `ShadyportArrival.*`. The swarm does not change them in the copies or copy them to the root. Workstreams that need a change in them leave the exact text in `output/enxame-1219/cinematica/`. Before applying them, the orchestrator confirms with the player whether the cinematic session is active. If it is not, it applies them in the root during the integration. If it is, it agrees the order with that session. This wait does not delay the other workstreams.

The connection point is a single function at the end of the cinematic, which today moves on to the menu. When the lobby exists, it opens the lobby instead.

### Contracts before the code

They are already written in `output/enxame-1219/contratos/`, with the explanation in `output/enxame-1219/contratos.md`: profile, roles, shops and travel. They compiled without errors in copy 2 on 19 December, with the root code from 20:11. They were not tested in the game. The bodies are minimal and the root does not have them yet.

During the preparation, copy them to the root, compile and update the three copies. If the code has changed in the meantime, adapt them before launching the workstreams. After that, only you change the signatures.

### Coexistence rules, to be copied into every request

- Edit only the files you own. To change another one, write the exact request in `output/enxame-1219/<dona>/pedidos/` and carry on with the contract.
- In the copies, **do not run `Tools/Copies.py update` in the middle of the work**: it replaces your code with the root's. `Content` is shared by the three copies and the root. Only the owner of each level or asset saves it.
- Only the captain of each copy compiles. The others tell it when their files are coherent.
- New texts: write them in English in the code and add the translation in `output/enxame-1219/textos/<frente>.txt`. Only D4 touches the `.inl`.
- Update `estado.md` every 10 minutes: done, to do, blocker and files ready to integrate. Do not wait more than 5 minutes for an answer.
- Do not open other sessions. Do not make commits. Do not undo changes that are not yours.

### Machine

The bottleneck is compilation and RAM, not the number of agents. A full build takes between 4 and 8 minutes and an incremental one about 1.

- Always compile with `Tools/Build.ps1`, up to two copies at the same time. Group changes, do not compile for every file.
- The copies do not have the `Tools` folder. Use the root's and give the project: `powershell -ExecutionPolicy Bypass -File C:\Users\guiga\Projects\Shadyport\Tools\Build.ps1 -Project C:\Users\guiga\Projects\Shadyport\output\copies\<n>\Shadyport.uproject`. Tests are launched with the root's `Tools/RunTest.py` and the copy's `Tests/` files.
- With a build running, two test Unreals at most. With none, up to four, always through `Tools/RunTest.py`.
- Below 5 GB of free RAM, do not open another Unreal. If memory runs out, the PC starts using the disk and every workstream slows down.
- Tests of pure rules do not need Unreal. Run them first.

### Integration

1. At the start, save the list and SHA-256 of the files in each copy. It serves to know what each workstream changed.
2. To integrate, copy to the root only the files changed by their owners. If the root has changed in the same file in the meantime, merge the two versions by hand.
3. Compile the root, run `Tests/check.ps1` and the test of the integrated workstream. If it fails, return the failure to the owner and keep the last good version in the root.
4. Only after a complete integration do you update the copies, with the workstreams stopped and their work already delivered.
5. Make one commit per validated stage, only with the files from this work. Integrate what colleagues published, without forcing, and push to `origin/main`.

### Player approvals

The stops in stages 6 and 7 only hold back the visual finish. As soon as a preview is ready, show it in this conversation and carry on with the rest. Without an answer by 23:35, the provisional version stays.

### Reserve work

In this order: correct what D5 found; network tests with two and three clients; cases of closing the game and losing the connection in the middle of a visit; reading the interface in 16:9, 16:10 and 21:9; missing translations; FPS measurement in the lobby and in Bahia; second independent review of the profile and of saving.

## The experience

1. The new player creates the character, a **civilian**, chooses the mask they will use as a crook and the name.
2. They see that same character arrive in the city in a cinematic.
3. They enter the **lobby** with 10 000 credits. The seller, **Ksum Nole**, has the legal shop and hands them their first car, the Bica.
4. They drive the Bica to the edge of the lobby. The world map opens by itself and the player chooses the destination. Without a house, they only have Bahia and the lobby.
5. In Bahia they walk around as a civilian, even armed, until they **equip the mask**. At that moment life as a crook begins: they can use the weapon and rob. Alternatively, they become police and earn by seizure.
6. They sell the loot at the wharf and leave with whatever they manage to get. If they die, they lose what they carry, except what is in the pouch.
7. They save up 100 000 credits and buy the house. That is where they have storage and a computer with access to the **black market**.

<a id="regras-decididas"></a>
## Decided rules

- **Scope:** these rules apply to the main game (lobby, Bahia and house). The TestZone and the Alpha-Tester rooms keep giving the full inventory on entry and never save anything to the profile. There you can also shoot without a mask.
- **Bahia:** it is for looting. It has no shop to buy from. Remove the Tide House from the map, including counter, marker, interaction notice and texts.
- **Start:** each new profile receives 10 000 credits, only once. It receives no weapons, utilities or consumables. After that it only earns money by robbing or as police.
- **Civilian:** everyone starts as a civilian. Bahia is not entered directly from the menu, you go through the lobby and the map.
- **Mask:** it is part of the character's look and **is not an item**. It is chosen when creating the character and changed in the same editor. It does not take up inventory, is not bought, is not lost and is not looted.
- **From civilian to crook:** a civilian can buy, carry and equip weapons and walk normally around the city, but cannot use them. On putting the mask on they become a crook. There is an animation for putting it on, visible to the other players.
- **What requires a mask:** firing, throwing utilities, robbing shops and opening the loot containers.
- **No going back:** once on, the mask does not come off in the city. It only comes off when the player leaves the city. On the next visit they enter as a civilian again.
- **Wanted:** putting the mask on does not make the player wanted. Only the first crime does.
- **Civilians and damage:** crooks can hurt civilians, but lose reputation. The police cannot hurt them.
- **Police:** the player enlists at the police station, a building in the lobby. It applies to the next visit. They use the weapon without a mask.
- **Police pay:** 10 000 credits every 30 minutes and, per arrest, 20% of the value of what was seized from the thief.
- **Police limit:** one for every four players in the city, counting the police themselves, rounded down and with a minimum of one. With the room full, at 24 players, there are six.

| Players in the city | 1 to 7 | 8 to 11 | 12 to 15 | 16 to 19 | 20 to 23 | 24 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Police | 1 | 2 | 3 | 4 | 5 | 6 |

- **Arrest:** the arrested player loses the same as they would on dying, but keeps the pouch and the legal items, such as plates, medic kits and repair kits.
- **Without a house there is no storage.** The player only has what they carry.
- **Death:** the whole inventory and equipment are lost, including weapons, backpack and vest. What is in the pouch is saved. The player returns to the lobby, or to the house if they have one.
- **Pouch:** each profile starts with one of 4 slots. It only holds consumables, with the limits of the **Pouch** table below. Cash, silk and other loot stay out and are at risk until the wharf.
- **The pouch is an extension of the inventory:** what is inside is used as if it were in the backpack. It responds to the quick keys, the ammunition serves for reloading and the syringe is available at once when knocked.
- **Closing the game in Bahia** counts as death.
- **Selling loot:** stays at the Bahia wharf.
- **Lobby:** it is local. Each player has their own.
- **Ammunition:** reloading spends ammunition from the backpack in every mode, including the TestZone.
- **Grenades and other utilities:** sold only on the black market.
- **Current profiles:** they are cleared, without conversion or copy. Delete only the game profile data. Keep settings, keys, crosshair and guild.
- **House:** there is one, the starter one, for 100 000 credits.
- **Rarities:** remove grey. The order becomes green, blue, purple, red and gold.
- **Damage by rarity:** it is part of the concept, but stays out of this work. Do not change the damage.

| | Legal shop · Ksum Nole, in the lobby | Black market · computer, at home |
| --- | --- | --- |
| Access | Everyone | Only those who own a house |
| Weapons, backpacks and vests | Green and blue | Purple, red and gold |
| Plates, medic and repair kits | Normal price | 30% cheaper |
| Ammunition | Yes | No **[assumed]** |
| Cocaine and syringe | No | Yes |

The repair kit goes from purple to blue. The Dune and the Breaker start at purple and the Crag at red, so they only appear on the black market. The black market is a simple shop: no rotating stock, deliveries or ambushes.

### Pouch

Each pouch has two slots for basics (green). The other slots spend points according to the rarity of the item: blue 1, purple 2, gold 4.

| Pouch | Slots | Basics | Points | What fits besides the 2 basics |
| --- | ---: | ---: | ---: | --- |
| Purple | 2 | 2 | 0 | Nothing |
| Red, the starter one | 4 | 2 | 2 | 1 purple or 2 blue |
| Gold | 6 | 2 | 4 | 1 gold, 2 purple, 1 purple and 2 blue, or 4 blue |

| Rarity | Consumables that go in |
| --- | --- |
| Green | Plate, pills, Fonte, Conserva and ammunition of every calibre |
| Blue | Medic kit and repair kit |
| Purple | Cocaine |
| Gold | Syringe |

Use the rarity the item has after stage 1. The server validates the limits and the inventory shows the points and the basics in use.

- **[assumed] Stacks:** a stack takes one slot and counts once, with the current limit. For example, 10 doses of cocaine count as 1 purple.
- **[assumed] Two-cell kits:** the medic kit and the repair kit take a single slot in the pouch. In the backpack they still take two cells.
- **[assumed] Basics:** never more than two go in, even with points left to spend.
- **[assumed] Red:** costs 3 points. Today there is no consumable of this rarity.
- **[assumed] Utilities and devices:** grenades and other utilities, Escuta and Norteiro are not consumables and stay out.

<a id="pontos-assumidos"></a>
## Assumed points

Apply them as they are, isolate the values in a table and list them on delivery.

- **[assumed] Default mask:** anyone who chooses none gets the first in the list, so that everyone can be a crook.
- **[assumed] Putting the mask on:** it uses a key of its own, rebindable in **Keys**. It takes about 2 seconds and is interrupted by damage. A civilian who attempts a forbidden action sees a notice with that key.
- **[assumed] End of the wanted state:** it ends on selling, dying, being arrested or leaving the city.
- **[assumed] Reputation:** it is a new value in the profile, starts at 0 and is shown in the inventory. Hurting a civilian takes 5 points, at most once per minute and per victim. Killing them takes 25. Only civilians without a mask count. In this phase it has no other consequences and no way to go up.
- **[assumed] Police slots:** the lobby is local and does not know who is in the city, so the slot is decided on the server, on entry and already counting the person entering. If there is none, the player enters as a civilian, with the notice "Police is full". Those who are already police keep their place if the city empties. The slot is freed when they leave.
- **[assumed] Police equipment:** they start with what they bring and cannot put the mask on.
- **[assumed] Arrest value:** the loot counts at the selling price, banknotes at face value and the rest at the normal shop price. The pouch and the items the arrested player keeps do not count, so that two friends do not earn money by repeating arrests. With nothing seized, there is no payment. The percentage is kept in a constant.
- **[assumed] Salary:** only time as police inside Bahia counts and it accumulates between visits. The server stops counting after 5 minutes without activity, so that nobody is paid for standing still. The value and the interval are kept in a table.
- **[assumed] Legal items on arrest:** they are the consumables sold in the legal shop. Weapons, ammunition, utilities, loot and black market items are always seized, green and blue weapons too. The arrested player keeps the backpack and the vest if they are green or blue. If they lose the backpack, they keep the consumables that fit in their pockets. Correct the current notice, which says the equipment stays with them.
- **[assumed] Balance:** account credits are not lost. Banknotes picked up as an item are lost.
- **[assumed] Pouch models:** there are already three, with 2, 4 and 6 slots. The starter one is the red, with 4. The gold one, with 6, is sold on the black market for 25 000. The purple one, with 2, no longer appears in loot. The equipped pouch and its contents cannot be looted or seized.
- **[assumed] Leaving Bahia:** the exit is the wharf, for every role and also without loot. Staying in the zone for 2 seconds sells the loot, if there is any, and opens the world map with the rest of the inventory intact. The current key for abandoning the visit now counts as death. If the connection fails with the game open, the state from the entry is recovered.
- **[assumed] Knock:** anyone with a syringe or a squad keeps the current rules. The loss only happens on death.
- **[assumed] Bica:** it is free and always becomes available again in the lobby.
- **[assumed] Lobby name:** provisional, `Southgate`, "Porta Sul" in Portuguese.
- **[assumed] Utilities:** they keep the current cooldown.
- **[assumed] Other items:** Fonte, Conserva and Escuta in the legal shop. Norteiro on the black market.

### Starting prices [assumed]

Keep the current prices of backpacks, vests and consumables in `ShadyportTradeRules.h`. The medic kit costs 350 in the code and 9 350 in `Docs/Economy.md`. The code prevails. Correct the document.

| Weapon | Green | Blue | Purple | Red | Gold |
| --- | ---: | ---: | ---: | ---: | ---: |
| Ember | 1 500 | 3 000 | 6 000 | 12 000 | 24 000 |
| Anchor | 2 000 | 4 000 | 8 000 | 16 000 | 32 000 |
| Northwind, Riptide | 3 500 | 7 000 | 14 000 | 28 000 | 56 000 |
| Brine, Basalt | 4 000 | 8 000 | 16 000 | 32 000 | 64 000 |
| Breaker, Dune | – | – | 18 000 | 36 000 | 72 000 |
| Crag | – | – | – | 50 000 | 100 000 |

Each full stack of ammunition costs 200. Each utility costs 1 500.

## What already exists

Confirm these references before using them, because there is work in progress in these files.

- **Rarities:** `ERarity` and `LowestRarity` in `Gameplay/ShadyportFieldGrid.h/.cpp`. There are repeated lists of names and colours in `UI/ShadyportFieldInventoryUI.cpp`, `UI/ShadyportAdminMenu.cpp` and `UI/ShadyportTradeUI.cpp`. The last one only has five levels and does not include red.
- **Weapon cards:** `T_Weapon_<Nome>_<número>`, where the number is the rarity value.
- **Free inventory:** `BeginField` in `Gameplay/ShadyportFieldInventory.cpp` today gives utilities to everyone and the eight weapons to anyone who is not a civilian, in Bahia too. `ShadyportAlpha::Equips` only covers the Alpha rooms and the solo TestZone with `Kit`. Do not use it as the only condition for recognising the TestZone.
- **Purchases and profile:** `ShadyportTradeRules.h`, `ShadyportTrade.cpp` and `FBase` in `ShadyportBase.cpp`. The file `Saved/SaveGames/Base-v1.txt` stores balance, backpack, vest and consumables. It does not store weapons, rarities or grid positions.
- **Personal items:** `bPersonal` today protects purchases on death, in `ClearFieldLoot`.
- **Mask:** it does not exist in Shadyport. There is none either in the catalogue of the local project `../humanoit`, which for the head only has the `beanie` cap.
- **Character look:** `ShadyportStreet` in `Visuals/Characters/`, with the editor in `ShadyportGalleryStreet.cpp`. It is saved in `Saved/Street.ini` and is already sent to the server and the other players. The characters come from Humanoit, with hair and beards attached to the `head` bone. See `Assets/Characters/Models/Street/README.md`.
- **Windows package:** today it does not include these characters, because of the licence of the resources. Masks from the same pack have the same limitation. Record it on delivery and do not work around it.
- **Profile:** `Thief`, `Police` or `Civil` is set on entry, in `EProfile`. It must now be able to change during the visit, decided by the server and replicated.
- **Reputation and salary:** they do not exist. Arrests today pay a fixed 450. Replace that value with the percentage.
- **Ammunition:** another session has already made reloading spend ammunition from the backpack, with `TakeFieldAmmo` and `SyncMagazines`, and `RestockFieldAmmo` for the tests. Do not redo it. Confirm that it works and complete only what is missing.
- **Civilian:** the restrictions are spread over `ShadyportCharacter.cpp`, `ShadyportCombat.cpp`, `ShadyportCaldera.cpp`, `ShadyportFieldInventory.cpp`, `ShadyportSquad.cpp` and `ShadyportTrade.cpp`.
- **Shop page:** `UI/ShadyportStore.h`, already in the language of the Drum menu. Reuse it in both shops.
- **World map:** `UI/ShadyportWorldMap.h/.cpp`, with Bahia and the base. It lacks the lobby.
- **Current cinematic:** `UI/ShadyportBooking.h/.cpp`, a film with a thief being booked at the police station, where the name is also typed.
- **Pouch:** it already exists, made by another session on 19 December. It is equipped, holds one-cell objects and keeps them on death. Do not redo it. The code is in `FitsPouch`, `CanPouch` and `PouchSpaces` (`ShadyportFieldGrid.*`) and in `MoveToFieldPouch`, `ClearFieldLoot` and `SellFieldPouch` (`ShadyportFieldInventory.cpp`). The summary is in `Assets/Equipment/Pouch/Icons2D/HANDOFF.md`. The same session has already put in the root, with solo and network tests, the restriction to consumables, use from the pouch (`FieldCarried`), two-cell kits in a single slot and the loss on death of consumables that are outside it. Confirm that the three copies have this version before launching the workstreams. Left for you are the limits by rarity in the **Pouch** table, saving it in the profile and giving it to the new player.
- **Lobby:** it does not exist.

## Stages

They describe what is delivered and when it is ready. The order of execution is that of the workstreams, above.

### 0 · Preparation
Read `Docs/Economy.md`, `Docs/OpenBay.md`, `Docs/Identity/Entry.md` and `Docs/Identity/Menu.md`. Look at `git status`, the active sessions and `python Tools/Copies.py status`. You need the three copies: if any is taken by active work, tell the player immediately and group the workstreams in those available.

The root folder has uncommitted work and the local `main` may be behind `origin/main`. Integrate the remote first, with a backup in `output/`, without losing either side. If another session is changing a file you need, agree the order with it. Do not undo other people's work or include it in your commits.

### 1 · Remove grey
Goes to A2 and A3. It is the first delivery of copy 1.

- Grey items become green and the repair kit becomes blue. The other rarities keep their colour.
- Keep the existing numeric values, with `Uncommon = 1` as the minimum, so that the cards and the data stay correct. Any rarity 0 read or received becomes 1.
- Use a single source for names and colours on every screen.
- The Lota and Barra vests still need four plates.
- Remove the `_0` cards from the game after confirming that nothing uses them.

**Accept when:** no screen, item, loot or Admin menu entry shows grey or "Common".

### 2 · Profile, pouch and death
- Create a new profile format, with a version, and clear the old one on first launch. The new one stores balance, inventory, equipment, rarities, quantities, positions, pouch, house storage, house ownership and whether the arrival has already been seen.
- What the player carries passes between lobby, Bahia and house, and persists when the game is closed outside Bahia.
- In Bahia the server is in charge. The profile is updated on entry, on selling, on leaving and on death. Save atomically, without duplicating or losing items.
- Apply the rules of the **Pouch** table. A2 deals with the rules, on the server, and A3 with the inventory: points and basics in use, slots refused during the drag and a notice with the reason for the refusal. The limits also apply when merging stacks and when changing pouch. A change that does not respect the new pouch is refused, without losing anything.
- Update the descriptions of the three pouches, which today only say how many items they protect.
- Purchases are no longer protected on death and can now go into the pouch. What is lost stays in the fallen player's crate, only once, and the others can take it.
- Take the free inventory out of Bahia and keep it in the TestZone and in the Alpha rooms.
- Check that reloading spends ammunition of the right calibre, including partial, interrupted and shell-by-shell reloads. The HUD shows what is left. Add to the default test inventory ammunition for the weapons it offers.
- The Bahia containers today have fixed contents, with a gold Calafate backpack in several of them. Replace it with a draw by rarity, with gold very rare, so that the shop makes sense. Record the probabilities in a table.

**Accept when:** with two clients, one player dies, loses everything except the pouch, the other picks up the crate and no item appears duplicated after both restart the game. The tests cover each row of the **Pouch** table at the limit and one item above it, the refusal of cash, silk, weapons and utilities, and the use of a consumable, a reload and a revive while knocked with the syringe, always from the pouch. The item spent leaves the pouch only once. If `Tests/field_inventory.py --pouch` or `Tests/AlphaNet.ps1` still store cash or silk in the pouch, change them to consumables.

### 3 · Mask, crook and police
- Implement the change from civilian to crook on the server, with a provisional mask and gesture. Test the rules first.
- Add the mask as a field of the look, with a list ready to receive the final masks. Looks already saved stay valid.
- In Bahia, the field only says which mask it is. Whether it is on or not is a state of the visit, stored on the server.
- Add the reputation, the police salary, the slot limit and the new arrest rule, with the percentage calculated on the server before removing the items.
- A civilian can have the weapon in hand, but cannot fire or aim at other players with effect. The server refuses the shot, hiding the button is not enough.
- Review each rule that today depends on the profile: damage, loot, reports, arrests, squads, guilds, nametags and HUD.
- Anyone who is far away or joins in the middle of the match sees correctly who has a mask.

**Accept when:** with three clients, an armed civilian cannot fire, puts the mask on and now can, the other two see the change and the police officer arrests them after a crime. The arrested player keeps the pouch and the legal items. On leaving and returning to the city, they enter as a civilian. A test with an accelerated clock confirms that the salary is paid only once for every 30 minutes. The police officer receives 20% of the seized value, only once. With the slot taken, a second enlisted player enters as a civilian and sees the notice.

### 4 · Lobby, legal shop and travel
- Create the lobby level with provisional shapes and correct scale: arrival point, shop, seller, police station, Bica spot and roads to the edges.
- **E** at the police station counter enlists the player in the police. Repeating it cancels. The HUD shows that they are enlisted.
- **E** next to Ksum Nole opens the shop. It shows balance, price, rarity and free space. The purchase is only charged if the item fits.
- In the first conversation, he hands over the Bica.
- On reaching the edge by car, the world map opens. Cancelling returns the player to the lobby, facing inwards.
- Add the lobby to the world map. The house appears locked, with the price.
- The main menu now enters the lobby, or the house for those who own it. Keep the direct accesses for development and testing. Entries through guilds use the same profile and inventory.

**Accept when:** a new profile manages to buy a green weapon, take the Bica, reach Bahia, sell loot and return to the lobby with the right balance, without a console.

### 5 · House and black market
- It is bought on the world map, with confirmation. It charges 100 000 only once.
- The house is a small space to walk around in, with an exit to the map, a car spot, storage of 60 cells and a computer.
- **E** at the computer opens the black market, with the existing shop page and the catalogue given above. The discount is calculated from the legal price, without a second table.

**Accept when:** without a house there is no way to open the black market, and with a house purchases can go to the inventory or to the storage and are still there after a restart.

### 6 · Character creation and arrival
**Outside the swarm.** The first three points belong to the request `Docs/Future/Prompt-Arrival-Cinematic.md` and are here only as context. The choice of mask in the editor stays with B3.

- Reuse the Wardrobe and the approved street characters to create the civilian and choose the name, with the current name rules.
- Make the arrival in the city in real time in Unreal, with the character the player created. It lasts 20 to 30 seconds, can be skipped and ends in the lobby, with no menu screen in between.
- Booking at the police station no longer runs on the first entry. Keep the files and the code for future use.
- Ksum Nole is an original, fictional character. Do not give him the face, the voice or the marks of a real person.

**Mandatory stop:** before the finish, show the player a preview with five proposals for the lobby and the seller. Wait for approval. Stages 1 to 5 do not depend on it.

**Version B, from workstream D6.** It is an independent study for the player to compare with version A and choose. It shows the same story, the character created by the player arriving in the city, with directing of its own: different framing, rhythm, light and transitions.

- It lasts 20 to 30 seconds, is made with the scene in real time in Unreal and uses one of the approved street characters as an example. Do not use AI-generated video.
- It goes through the journey or arrival, the moment when the player types the name, the document photograph and a close shot of the face. It ends at the entrance to the city, ready to move into the game.
- Start from the GASP mocap for the whole body and respect the ranges in `AGENTS.md`.
- Do not connect it to the menu, the code or the maps of the game, and do not include it in the commits. The orchestrator does not integrate it either. It is only implemented if the player chooses it.

**Accept when:** there is an MP4 rendered in Unreal, a preview for watching it and the editable scene for repeating it. If there is no time, deliver the shots already rendered and the storyboard, marked as provisional.

### 7 · Final mask and animation
- The masks are Humanoit assets supplied or chosen by the player. **Do not invent any on your own.** While they do not exist, keep the provisional one and leave this stage pending.
- Import them as separate meshes, attached to the `head` bone, by the same path as the hair and beards. They follow the face morphs.
- In the character editor, show them in a section of their own, with thumbnails and a preview on the face.
- Fit them to all the available faces, hair and beards and to the Lean and Slim bodies. Hide the hair or the beard when the mask covers them. Nothing may clip through the mesh.
- Animate the gesture of putting the mask on after the direction is approved. The hands really touch the mask, the weapon is stowed first and comes back at the end. It must work standing still and walking.
- Check ranges, contacts and skin frame by frame, and the view of the player and of an observer.

**Mandatory stop:** show the player a preview with five proposals for the gesture, with the real mask, and wait for approval.

### 8 · Closing
- Texts in English in the code, with the translation in `ShadyportPortuguese.inl`. Run `python Tests/languages.py`.
- Make sure that all the items and the Bica appear in the Admin menu, and that the mask can be put on and the role changed there for testing.
- Adapt the tests that bought at the Tide House or counted on free weapons in Bahia. Do not delete them to make them pass.
- Add tests for prices and catalogues, purchase without balance or without space, pouch, death, arrest, closing the game in Bahia, mask, reputation, salary, arrest percentage, police slots, ammunition, damaged profile, clearing of the old profile and level change.
- Confirm Bahia with two clients and confirm that the TestZone still gives the full inventory.
- Update `Docs/Economy.md`, `Docs/OpenBay.md`, `Docs/Identity/Entry.md` and the list of maps and destinations in `AGENTS.md`.

## Out of scope

Damage by rarity, shared lobby, effects of reputation, other houses, rotating stock, selling used weapons, online accounts and protection against editing the local file. Do not add any of this. Record whatever is needed for later.

## Delivery

Start with a table of the stages and the state of each one: validated, to validate or to do. For each stage, say what can be tried and how, which tests ran and with what result, and what was left to check. At the end, attach the list of **[assumed]** points for the player to confirm. Free the copies, confirm that no session or Unreal you launched was left open and save in `output/enxame-1219/continuar.md` what is missing, for the next session. Do not release any version to the testers.
