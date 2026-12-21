# Prompt · Loot, heists and missions in Bahia

Open a new Codex session at the Shadyport root and paste everything below the line. The points marked **[assumed]** have not yet been decided by the player. Delete or change whatever you do not want before pasting.

---

Implement the Bahia loot system in Shadyport: sites to rob, containers to open, tools, alarms, missions and the value of all this in the economy. The inspiration is the heist genre, with its own names, shapes and rules.

## What the player must be able to do

1. They enter a server and open the map. They see sites to rob, with the risk and the tool each one asks for, and the missions available.
2. They start with a house or a corner store. They go in through a real door, open drawers, wardrobes and a small safe, and choose what fits in the backpack.
3. They find a tool, a key or a pass that opens a better site.
4. They set off an alarm. The police on the server receive the alert and they have to run.
5. They sell at the wharf, improve their equipment and try the jewelry store, the hospital, the police station and the bank.

**The cycle:** easy site → tool or information → hard site → escape → sale at the wharf.

## Player decisions

- **The map stays as it is.** Bahia remains geometric and untextured. Do not touch streets, relief, water, bridges, player entries or lighting, and do not do any artistic finishing of the city.
- **The interiors are real rooms inside the city**, in simple blocks, with doors and no loading screen. The other players and the police go in after the thief.
- **The containers are planned now.** All of them become playable in simple shapes made in Blender, with a 2D concept and a sheet. **Tripo only comes in after the player approves the concepts**, because it spends their credits.
- **Looting is opening an inventory and choosing.** The player opens the wardrobe, the safe or the drawer, sees what is inside next to their backpack and **clicks on what they want to take**. The object moves to their backpack. The rest stays in the container, for them or for another player. This applies to every container in this document. Nothing enters the backpack by itself.
- **There are no NPCs.** No shopkeepers, no guards, no customers, nobody to hand out missions. The only people in the city are players. Missions are accepted on the map or at a board, and deliveries are made at boxes and lockers.
- **The defence is made of alarms, cameras, time and alerts to the police players.**

### Authorisations for this run

- You can use up to **6 sessions at the same time**, yourself included. It replaces, only here, the limit of two specialists in `AGENTS.md` and in the global instructions.
- I authorise Astra 6.3 (`gpt-6.3-astra`) for the concepts, the previews and the sound of this work, without asking again.
- Do not spend credits on Tripo, ElevenLabs or any other paid service. Prepare the requests and leave them ready.
- The rest of `AGENTS.md` stands: work on `main`, no branches or stashes, three fixed copies, `Tools/Build.ps1` and `Tools/RunTest.py`.

## Other sessions

This work is independent of what is in `Docs/Future/Prompt-Lobby-Shop-BlackMarket.md` (lobby, shop, house, mask and profile). Do not implement it or wait for it. Both touch nearby files, so:

- At the start, see which sessions are active, `git status`, `git log main..origin/main` and `python Tools/Copies.py status`. If the local `main` is behind the remote, integrate first, with a backup in `output/`, without losing anyone's work.
- Put almost everything in **new files**, in `Source/Shadyport/Gameplay/Heists/`. In the existing files, make only small connections. If another session is changing one of them, agree the order with it and carry on elsewhere.
- Concentrate the question "can this player rob?" in a single function. Today the answer is the `Thief` profile. If the mask is already integrated, it becomes the crook with the mask on. The rest of the code does not need to know which of the rules is in force.
- The same goes for the shop, the balance and the profile: use what exists on `main` when you get there. Do not create a second shop or a second profile.
- If the container draw has already been made by the other session, use it as a base and extend it.

## What already exists

Confirm these references before using them.

- **Containers:** `Gameplay/ShadyportFieldCache.*` has five types (`House`, `Locker`, `Crate`, `Safe`, `Person`), represented by cubes. They open with **E** and show a grid.
- **Contents:** `SpawnFieldCaches` in `Gameplay/ShadyportFieldInventory.cpp` creates ten crates in the street and three containers next to the shops. The contents are **fixed and do not restock**.
- **Crate positions:** `LootSites` in `Gameplay/ShadyportBay.h`. The entries must be at least 75 m away from them.
- **Robbable shops:** only the `FABRIC SHOP` and the `JEWELRY STORE`, in `Raids` of `Gameplay/ShadyportCity.h`. They are counters without a room, which put an item straight into the backpack with **E**. They restock after 60 seconds (`RefillAt` in `Gameplay/ShadyportTrade.cpp`). `Gameplay/ShadyportPort.cpp` draws them. They now get containers where you choose.
- **Bank:** `Vault`, `Card` and the three-symbol cipher are in `ShadyportCity.*`. In Bahia that mission is **disabled**. The same code serves the TestZone, where it must keep working. The civilian counter of the bank remains active.
- **Sellable loot:** `Silk` (450), `Watch` (950) and `Cash` (1 per note), in `ShadyportFieldGrid.*`. There are also old counters `Cloth` and `Watches` on the player. `IsValuable`, `FieldLootValue` and `SellFieldPouch` decide what is sold at the wharf.
- **Inventory:** the player's backpack and each container have their own grid, and objects can already be passed between the two. Reuse that screen (`UI/ShadyportFieldInventoryUI.*` and `UI/ShadyportFieldInventoryInput.cpp`) and **do not change the backpack space**.
- **Item numbers:** 1–20 trade, 32 onwards weapons, 64–67 loot, 70–76 utilities, 80–84 ammunition, 85–87 pouch. Use a free range from 100 onwards.
- **Wanted and reports:** `bWanted`, `Report` and `ReportUntil`. A report marks a fixed position for 30 seconds.
- **Buildings:** they are façades without an interior, generated by `Tools/foz*.py` and `Tools/build_baia.py`, which deletes and recreates the actors with the `ShadyportGenerated` tag.
- **Tests:** `Tests/check.ps1`, `Tests/economy.py`, `Tests/field_inventory.py`, `Tests/open_bay.py` and `Tests/languages.py`.

## Sites to rob

The English names are the ones the player sees. The values are the average total of a complete heist, in credits. **[assumed]** All the values, times and quantities are for trial and are kept in a single table.

| Tier | Site | How many | What is there | Needs | Alarm | Average value | Back in |
| --- | --- | ---: | --- | --- | --- | ---: | ---: |
| 1 | **Street** · crates, lockers and ATMs | 10 + 4 | The current crates and four ATMs | Nothing. Crowbar for the ATMs | ATMs only | 300–900 | 6 min |
| 1 | **Small House** | 6 | Drawers, wardrobe, kitchen and piggy bank | Open door or lockpick | Silent, 1 in 3 | 1 200 | 10 min |
| 1 | **Corner Store** | 3 | Cash register, shelves and safe behind the counter | Nothing. Key for the safe | Sensor, 20 s after the first theft | 1 500 | 8 min |
| 1 | **Gas Station** | 2 | Cash register, display stand, workshop with tools | Nothing. Crowbar in the workshop | Sensor | 1 300 | 8 min |
| 2 | **Townhouse** | 3 | Office with a hidden wall safe, bedroom with jewels | Lockpick | Panel: 30 s to turn it off | 3 500 | 15 min |
| 2 | **Fabric Shop** (the current one) | 1 | Rolls of silk, till and storeroom | Nothing. Lockpick in the storeroom | Sensor | 2 500 | 10 min |
| 2 | **Electronics Store** | 1 | Display cases, phone cabinet, camera server | Crowbar | Glass | 3 800 | 12 min |
| 2 | **Pawn Shop** | 1 | Objects drawn from every tier and a gun cabinet | Lockpick or key | Sensor | 4 000 | 15 min |
| 3 | **Hospital** | 1 | Pharmacy, offices, operating theatre and archive | Medical pass | Silent in the pharmacy | 6 000 | 20 min |
| 3 | **Jewelry Store** (the current one) | 1 | Quick display cases and a safe at the back | Crowbar, drill for the safe | Audible, on the very first glass | 8 000 | 20 min |
| 3 | **Dock Warehouse** | 1 | Containers, pallets and dispatch office | Crowbar, code of the day | Cameras | 7 000 | 20 min |
| 3 | **Marina Yacht** | 1 | Cabins, bar and the owner's safe | Lockpick, drill | Silent | 7 500 | 25 min |
| 4 | **Police Station** | 1 | Evidence room, lockers and armoury | Police pass | Audible and immediate alert | 12 000 | 35 min |
| 4 | **Bay Bank** | 1 | Tills, safe deposit boxes and vault | Bank pass, drill | Silent, then audible | 30 000 | 45 min |

Each site must have its own decision, so that they are not all the same room under another name:

- **Small House:** it may be empty. Through the window you can see whether it has already been robbed.
- **Corner Store:** take the till and leave at once, or risk more time for the safe.
- **Townhouse:** look for the panel and turn the alarm off, or run with whatever you can get in 30 seconds.
- **Electronics Store:** turning off the camera server also turns off the cameras of the neighbouring sites for 3 minutes.
- **Hospital:** you walk in freely through reception, without being wanted. The crime only begins on going through the restricted door. It mainly gives medical supplies, to use or to sell.
- **Jewelry Store:** quick and noisy. Each broken display case shows what there is to take and makes more noise. The safe forces you to stay.
- **Dock Warehouse:** the valuable cargo is large and goes in the trunk. It is worth bringing a car.
- **Police Station:** it is in the opponents' territory. The evidence room contains part of the loot seized in the arrests of that session.
- **Bay Bank:** designed with three people in mind, but possible for one. It is described below.

### The bank, by phases

1. **Prepare:** get the bank pass and a drill. The pass appears in the hospital, in the Townhouse and in a mission.
2. **Enter:** through the main door, with an alarm after 30 seconds, or through the back with the pass, with 60 more seconds of silence.
3. **Lobby hall:** cash registers and 12 safe deposit boxes, opened one by one with a lockpick.
4. **Vault:** the three-symbol cipher that already exists opens the gate. The drill takes 90 seconds, can jam twice and warns with sound and light.
5. **Exit:** the gold is heavy. Whoever carries it in hand cannot run or shoot. They need a car or several trips.

The civilian counter always works, except during the alarm. Nobody gets trapped inside the bank when it closes again.

## Containers and interior pieces

This is the list for the design. Each piece has a **sheet** (measurements, moving parts, pivot, collision and triangles), a **2D concept** and a **playable block version**. The states are closed, opening, open, empty and, where it makes sense, broken. The state can be seen at a distance, without text.

| Piece | Grid | Open | With what | Noise | Where |
| --- | ---: | ---: | --- | --- | --- |
| Chest of drawers | 4 | 1 s | Hands | Low | Houses, hospital |
| Nightstand | 2 | 1 s | Hands | Low | Houses, yacht |
| Double wardrobe | 8 | 2 s | Hands | Low | Houses, yacht |
| Kitchen cabinet | 4 | 1 s | Hands | Low | Houses, yacht |
| Fridge | 4 | 1 s | Hands | Low | Houses, corner store |
| Bookcase | 4 | 2 s | Hands | Low | Houses. It may hide the wall safe |
| Painting with wall safe | 6 | 25 s | Lockpick or key | Medium | Townhouse, yacht |
| Small safe | 6 | 20 s | Lockpick or key | Medium | Houses, shops |
| Large safe | 12 | 60 s | Drill | High | Jewelry store, pawn shop |
| Cash register | 2 | 3 s | Hands | Medium | Shops, bank |
| Shop shelf | 6 | 2 s | Hands | Low | Corner store, gas station |
| Glass display | 2 | 1 s | Crowbar | High | Jewelry store, electronics |
| Jewelry counter | 4 | 2 s | Crowbar | High | Jewelry store |
| ATM | 4 | 25 s | Crowbar | High | Street |
| Metal locker | 6 | 4 s | Lockpick | Medium | Police station, hospital, warehouse |
| Filing cabinet | 4 | 2 s | Hands | Low | Offices, hospital |
| Office desk with locked drawer | 4 | 5 s | Lockpick | Low | Offices |
| Pharmacy cabinet | 8 | 6 s | Medical pass or crowbar | Low or high | Hospital |
| Nursing cart | 4 | 1 s | Hands | Low | Hospital |
| Evidence box | 6 | 3 s | Hands | Low | Police station |
| Gun cabinet | 8 | 30 s | Police pass or drill | High | Police station, pawn shop |
| Wooden crate | 12 | 4 s | Crowbar | Medium | Warehouse, street |
| Shipping container | 30 | 10 s | Code of the day or drill | High | Warehouse |
| Wall of 12 safe deposit boxes | 2 each | 4 s each | Lockpick | Medium | Bank |
| Vault door | – | 90 s | Drill | High | Bank |
| Gold cart | 12 | 2 s | Hands | Low | Bank |

**Pieces that hold nothing, but are needed:** simple door, locked door, card reader door, breakable window, gate, alarm panel, siren, camera, camera server, alarm sensor, counter, bed, sofa, table, hospital bed and mission board.

Build a **kit** and not loose pieces: the same 10 cm grid, the same hinges, handles and locks. Budget of 2 to 10 thousand triangles in the final model. Keep sources in `Assets/Environments/Interiors/<Peca>/` and import to `/Game/Shadyport/Environments/Interiores/`. Each one appears in the Admin menu.

## Loot

**[assumed]** About 30 new items. The size in the backpack is part of the decision: a large item must be worth the trip.

| Rarity | Items | Space | Value |
| --- | --- | --- | ---: |
| Green | Silver cutlery, portable radio, bottle of liquor, tobacco, perfume, silk | 1–2 | 60–450 |
| Blue | Mobile phone, digital camera, ring, game console, medicine box | 1–2 | 450–800 |
| Purple | Watch, necklace, laptop, antique coins, surgical supplies, documents | 1–4 | 900–2 200 |
| Red | Diamonds, painting, statuette, server, antibiotics crate | 1–6 | 2 500–5 000 |
| Gold | Gold bar, antique violin, Bahia crown | 2–6 | 6 000–15 000 |

- Silk and watch keep their current values. Convert the old counters `Cloth` and `Watches` to the grid, if that does not break the profile or the tests. Otherwise, record it.
- The sites also give cash, ammunition and consumables. **Weapons** only in the pawn shop and the police station, and rarely.
- There are no longer gold backpacks in street crates.
- There is a list per type of container and per site tier. Each container draws its contents on the server when the site restocks. A fridge never has diamonds, unless it is a rare and intentional joke.
- Each item has a provisional icon readable at 64 px, a clear visual weight in the grid and a name in English with a translation.

### Tools and keys

| Item | Space | Used up | Where to get it |
| --- | ---: | --- | --- |
| Crowbar | 2 | No | Gas station, warehouse, crates |
| Lockpick | 1 | One per lock, in stacks of 5 | Houses, corner store, crates |
| Drill | 4 | Three uses | Warehouse, pawn shop and missions |
| Safe key | 1 | Yes. It says which site it belongs to | Drawers of other sites |
| Medical pass | 1 | Yes | Houses, hospital offices |
| Police pass | 1 | Yes | Hospital, missions |
| Bank pass | 1 | Yes | Townhouse, hospital, missions |
| Code of the day | – | Changes on each restock | Dispatch office |

**[assumed]** Crowbar, lockpicks and drill go into whichever purchase catalogue exists, for 400, 100 and 6 000. All the tier 1 sites can be done without tools, so that nobody gets stuck at zero.

## Heist rules

- **The server is in charge:** position, line of sight, tool, time, draw and ownership. The client only shows.
- **Opening takes time.** **E** is held. Releasing, taking damage or moving away interrupts. The progress of locks slowly goes back and that of the drill is kept, because it works alone once mounted.
- **Opening and choosing are two steps.** First the door, the lock or the glass is opened, with the time in the table. Then the container inventory appears next to the backpack. **One click** moves the whole object, with its stack, and dragging still serves to choose the position. If it does not fit, it stays where it is and the game says why. Objects can also be put into the container.
- **An open container belongs to whoever arrives.** Two players can view it at the same time and never receive the same item.
- **Crime:** entering a house or shop is not a crime. It is a crime to open, break, force or go through a restricted door. From then on the player is wanted.
- **Silent alarm:** the police receive the site after 15 seconds. The thief hears nothing, but sees a light on the panel if they look at it.
- **Audible alarm:** it is heard up to 120 m away and shows the site on the police map at once. It lasts 90 seconds.
- **Cameras:** if they see a crime, they mark the thief's last position. They break with one shot.
- **With no police online:** the times and alarms work all the same. The alarm closes the automatic doors of tier 3 and 4 sites after 60 seconds, which then only open from the inside. They never trap anyone.
- **Police:** **E** on the panel of a site in alarm, after the thief leaves or is arrested, closes the incident and pays **[assumed]** 200. Only once per alarm and only if there was a crime by another player. An arrest keeps the current 450.
- **Civilian:** can enter the sites and report. Does not open containers.
- **Restock:** it only starts after the last theft and only happens with no players within 80 m. Doors, glass, alarms and contents come back together. The site shows on the map whether it is ready, robbed or in alarm.
- **Distance:** no site is so close to an entry that it allows robbing the second you spawn. Review the entries with the current 75 m rule.
- **Death, arrest and exit** follow the rules in force on `main`.

## Missions

**[assumed]** One active personal mission at a time, plus one city event visible to everyone. They are accepted on a page of the map (**M**) or at the boards in the city, without a new key. The squad shares progress and each member receives their part. The server offers three to choose from, suited to the profile and to what the player carries. Anyone who cancels waits 2 minutes.

### Thief

| Mission | What you do | Reward |
| --- | --- | ---: |
| **First Night** | Rob a house and sell at the wharf. It is the tutorial | 500 and 3 lockpicks |
| **Shopping List** | Bring three given items, from different sites | 1 500 |
| **Quiet Hands** | Clean out a house without setting off the alarm | 1 200 |
| **Smash and Run** | Break four display cases and leave the jewelry store in 45 seconds | 2 500 |
| **Night Shift** | Take an antibiotics crate out of the hospital without being seen by a camera | 3 000 and police pass |
| **The Wrong Painting** | Find the right painting among three houses, from the description | 2 800 |
| **Special Delivery** | Take a small container in a van, without denting the cargo | 3 500 |
| **Lost Evidence** | Recover a bag from the evidence room at the police station | 5 000 |
| **Inside Job** | Three steps that end with the bank pass | Pass and 1 000 |
| **Captain's Safe** | Board the yacht, open the safe and leave through the Marina | 4 000 |

### Police

| Mission | What you do | Reward |
| --- | --- | ---: |
| **Patrol** | Pass through four marked sites, on foot or by car | 600 |
| **Alarm Response** | Reach an alarm in less than 60 seconds | 500 |
| **Recovered Goods** | Return seized loot to the police station | 10% of the value |
| **Stakeout** | Guard a site named as the next target for 3 minutes | 900 |

### Civilian

| Mission | What you do | Reward |
| --- | --- | ---: |
| **Bank Parcel** | The current package, from the bank to the wharf | 300 |
| **Pharmacy Run** | Take medicines from the hospital to the delivery boxes of two houses | 500 |
| **Shop Restock** | Take goods from the wharf to the storeroom of a robbed shop, which restocks sooner | 600 |
| **Good Witness** | Report a crime that ends in an arrest | 400 |

### City events

One every 12 to 15 minutes, announced 60 seconds before.

- **Armoured Van:** a stopped van with its door jammed, in one of five sites. A 60-second drill and 10 000 credits.
- **Blackout:** the cameras and alarms of one area are off for 3 minutes.
- **Hot Goods:** one category of loot is worth 50% more at the wharf for 10 minutes.
- **Auction Night:** a gold item appears in the pawn shop and everyone knows.
- **Shipment:** a container arrives at the warehouse with the code hidden at another point of the map.

It must be possible to finish every mission. If the site is restocking, choose another. If the objective disappears or is destroyed, it ends without penalty. The same reward is never paid twice.

## Economy

**[assumed]** Targets for tuning the table:

| Player | Earnings per hour, losses included |
| --- | ---: |
| New, alone, without tools | 12 000–18 000 |
| With backpack and tools, alone | 25 000–35 000 |
| Squad of three, per person | 30 000–45 000 |
| Active police | 12 000–20 000 |
| Active civilian | 8 000–12 000 |

- Create a simulation without Unreal, with a fixed seed and at least 10 000 heists per site. Show average value, worst and best tenth, earnings per minute with travel included, space taken and time until each backpack can be bought.
- No site may yield more per minute than another of higher risk. If a tier 1 site is the best way to earn money, the table is wrong.
- The simulation uses the **same tables** as the game.
- If the values above do not meet the targets, change them and explain the change. The targets rule the values.

## Interiors in the city

1. **Survey first.** Propose a location for each site, spread over Porto, Gaia, Marina and wharf, with coordinates, area, car access, two exits and distance to the entries and to the wharf. Show it on an aerial view of the chart.
2. Use free space or a simple building already there. If a façade has to be opened, remove only that volume in the generator and put in a shell with the same outer measurements. The city's silhouette is kept.
3. Build the rooms with modules: wall, door, window, floor, ceiling and step. Corridors of at least 1.5 m, doors of 1.2 m and a ceiling of 3 m, so that the over-the-shoulder camera fits on both sides.
4. All sites of tier 2 or higher have two exits.
5. The container positions are kept in a table, with marks in the interior. Rebuilding the city with `build_baia.py` must not erase this work.
6. `Baia.umap` has only one owner at a time. Check that nobody else is changing it before saving it.

## Organisation of the work

You are the orchestrator: you write the contracts, merge, compile the root, make the commits and answer the player. Open the other sessions with `codex exec`, in the background, with a complete `pedido.md` in `output/loot-bahia/<frente>/`. Start one first and confirm that it works.

| Workstream | Mission | Owner of |
| --- | --- | --- |
| **L1 · Rules** | Sites, containers, draw, tools, alarms and restock. Pure rules, testable without Unreal | New `Gameplay/Heists/*`, `ShadyportFieldCache.*` |
| **L2 · Missions** | Missions, events, rewards and sharing within the squad | New `Gameplay/Heists/Missions/*` |
| **L3 · Interface** | Map, missions, opening progress, alarms, provisional icons and Admin menu | New `UI/ShadyportHeist*`, connections in the UI |
| **L4 · Pieces and rooms** | Sheets, block kit, modules, survey and assembly of the interiors | `Assets/Environments/Interiors/`, new scripts in `Tools/`, `Baia.umap` |
| **L5 · Concepts and tests** | First the 2D concepts and the preview, with Astra on `low`. Then the simulation and the network tests | `output/loot-bahia/`, new files in `Tests/` |

- Each file has a single owner. The connections in `ShadyportFieldGrid.*`, `ShadyportFieldInventory.cpp`, `ShadyportTrade.cpp`, `ShadyportCity.*`, `ShadyportPort.cpp` and `ShadyportPortuguese.inl` are yours.
- Before launching the workstreams, write and compile the contracts: definition of site, of container and of item, alarm state, "can rob?", events the missions listen to and the single operation of paying a reward.
- Use `high` effort in L1 and L2 and `medium` in L3, L4 and the tests. The workstreams do not open other sessions and do not make commits.
- Compile together, not for every file. With less than 5 GB of free RAM do not open another Unreal.
- Each workstream updates its `estado.md`. If it stops, relaunch it from there. Only end processes you launched.

## Stages

Work in playable slices. Do not move on to the next one without the previous one validated in Unreal. The concepts and the pieces can progress in parallel.

### 1 · One house from beginning to end
A Small House with a door, chest of drawers, wardrobe and small safe. Drawn contents, lockpick, silent alarm, restock and sale at the wharf.

**Accept when:** with two clients, a thief opens a wardrobe, clicks on two objects and leaves the rest, the other opens the same wardrobe and sees only what was left, no item is duplicated when both take at the same time, a police officer receives the alert, the thief sells at the right value and the house fills again.

### 2 · Tier 1 complete
Street, six houses, corner stores, gas stations and the kit of their pieces. The economy simulation already works.

**Accept when:** a new player, at zero and without tools, manages to do three different heists and buy the first backpack in less than 15 minutes.

### 3 · Tier 2 and basic missions
Townhouse, Fabric Shop, Electronics Store and Pawn Shop. Mission page with **First Night**, **Shopping List**, **Quiet Hands**, **Patrol**, **Alarm Response** and **Pharmacy Run**, the last one with provisional deliveries until there is a hospital.

**Accept when:** each profile accepts, completes, cancels and fails a mission, and a player joining or leaving does not restart those of the others.

### 4 · Tier 3
Hospital, Jewelry Store, Dock Warehouse and Marina Yacht, with cameras and automatic doors.

**Accept when:** each site was done by one player alone and by two, with and without police, and every exit works during the alarm.

### 5 · Police station, bank and events
Tier 4, remaining missions and the five events.

**Accept when:** three clients do the complete bank, with a jammed drill, a thief eliminated halfway with gold in hand and one joining the server during the heist. The TestZone keeps its old heist.

### 6 · Concepts for approval
- A preview on the Shipyard 07 base, PC only, with every piece, measurement and state. Actions panel to open, close, force and empty.
- **Five shape languages** for the kit, shown on the small safe, the wardrobe and the display case. After the player chooses one, apply it to the rest.
- For each piece, the clean concept on a plain background and the request for Tripo, already written, with the credit estimate if it can be consulted without spending.
- List of the sounds needed, with the requests ready. In this phase use only sounds that already exist in the project.

**Mandatory stop:** wait for the player's choice before generating any final model. Stages 1 to 5 do not depend on this.

### 7 · Closing
- Texts in English, with the translation in `ShadyportPortuguese.inl`. Run `python Tests/languages.py`.
- Admin menu: create any container, item or tool, restock a site, set off and stop an alarm, start a mission and an event.
- Tests of rules, draw, capacity, stacks, race between two players, repeated reward, disconnecting halfway, late entry, death, arrest and restock. Also run the old economy and inventory tests.
- FPS and server time before and after, on the same route and with the same players. Distant containers must not cost constant updates.
- Update `Docs/Economy.md` and `Docs/OpenBay.md`, and create `Docs/Heists.md` with the tables and the way to add a site.

## If quota is left over

In this order: correct failures found; second independent review of item duplication and server authority; full sessions with three clients and simulated latency of 60 and 120 ms; second floor plan variant for the houses; tune the economy with the times measured in the game; three more missions per profile. Do not repeat work or launch sessions just to spend.

## Out of scope

Textures and finish of the city, NPCs of any kind, lobby, player's house, black market, mask, heists on bases, item manufacturing, online accounts and final models without approval. Do not release any version to the testers.

## Delivery

Start with a table of the stages and the state of each one: validated, to validate or to do. For each site, say how to get there and what to try. Attach the result of the tests and the simulation, the list of **[assumed]** points with the final values, and what needs a decision from the player. Make one commit per validated stage, only with the files from this work, and push to `origin/main` without forcing. Free the copies, confirm that nothing you launched was left open and leave in `output/loot-bahia/continuar.md` what is missing.
