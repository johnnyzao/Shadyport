# Shadyport · Bahia

<a id="dois-mapas-de-cidade"></a>
## Two city maps

By decision of 20 December 2026 the city is split into two maps: **Porto/Gaia** and **Marina**. [PortoGaia.umap](../Content/Shadyport/Maps/PortoGaia.umap) and [Marina.umap](../Content/Shadyport/Maps/Marina.umap) each have their own point on the world map. They are the only city maps in the game. Guild trips and the dedicated server open Porto/Gaia. The old Bay was removed from the project on the same day.

Heists, shops and wharves are drawn only once, in a common reference frame that comes from the old Bay. [ShadyportMaps](../Source/Shadyport/Gameplay/ShadyportMaps.h) says where each piece sits in each map, with position and rotation. To change one of the maps (replace `PortoGaia` with `Marina` in the paths):

1. Edit the plan in `Assets/Maps/PortoGaia/plan.json`. The generator that wrote it, `output/mapa-voo/nova.py`, is local and does not go to Git. The Marina one is `nova_marina.py`.
2. Run `python Tools/data_porto_gaia.py` to generate `ShadyportTwinData.h`. Do not edit that file by hand.
3. Rebuild the level with [build_porto_gaia.py](../Tools/build_porto_gaia.py), adding `-Cidade=Marina` for Marina, and compile.
4. Run the game on the map with `-CityAudit`. The [test](../Source/Shadyport/Tests/ShadyportCityAudit.cpp) confirms that every container, door, counter, wharf and van spot can be reached on foot.
5. If you changed streets or buildings, redo the chart with `-BayReview=<folder> -BayChart`, copy bahia.png to `Assets/Interface/HUD/PortoGaiaChart.png` and import it with `Tools/import_hud.py -PortoGaiaChart` or `-MarinaChart`. Then run `python Tools/build_minimap.py` and import the minimap with `-CityMini`.

Each bank of Porto/Gaia has a Tide House shop and a loading wharf. The police station and the bank are in Porto, the hospital and the warehouse in Gaia. The yacht and the captain's safe mission exist only in Marina, which also has a bank, a police station, a hospital, a warehouse, a Tide House shop and a loading wharf.

## Heists in the city

See [Heists](Heists.md) to locate the 37 permanent sites, choose tools and check the rewards. The map groups targets by level and shows the missions available to the current profile. The server keeps the state of each container. Joining halfway through a heist does not restock it. Whoever carries a gold bar moves slower and cannot shoot. If they go down, another player can recover the same bar. Sell the loot on the loading wharf strip or at the side counter.

The Bahia bank and the TestZone exercise have independent rules. To practise the card, the seal and the symbol sequence locally, use the map `/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=0?VaultPractice`. The normal TestZone still opens the laboratory.

The [planned journey](#planned-journey) awaits integration. For the current game, follow the destinations and development commands in [AGENTS.md](../AGENTS.md). The historical tests below refer to the December version that came before the new journey.

**13 December 2026.** The first menu option, **Jogar Bahia**, opened the loot city in the old Bay, since removed. Direct entry uses the profile and car of the session. To change them or join a server, choose **My Base**.

### Entries on the outskirts · revision 04

The place names and distances in this section are those of the old Bay. Each current map has its own eight entries and ten crates in `ShadyportTwinData.h`. The protection rules still apply.

The server shuffles [eight entries](../Source/Shadyport/Gameplay/ShadyportBay.h) per visit or return. Porto combines Arriba and Nascente with the two wall entries. Gaia keeps 05 and 08, Marina keeps 09 and 10. Sites 06 and 07 have loot only. Ilha do Meio and the bridges stay clear for traffic. The player and the car share the starting entry. The private base and the saved data are unchanged. The safe mission is disabled in the city.

The crates have independent coordinates. Entry centres are at least 132 m apart. The estimated route to the nearest crate ranges from 99 to 111 m, using a 1 m grid over the lower city floor. The estimated distances do not guarantee equal times in play. **E** opens the crate, **B** shows the backpack and **M** opens the chart.

The following values are for testing. An entry is left out of the draw if another active player is less than 80 m away, if the server has a direct line of sight to another player within 180 m, or if the position is less than 75 m from one of the ten crates. Shots block entries less than 100 m from the trajectory for 12 seconds, with a further 6.5 m margin for the lateral position. When there is no safe place for a new connection, the city refuses entry with a notice. When returning after an elimination, it checks again every second.

In Development, use `-BayEntry=N` with N equal to 1, 2, 3, 4, 5, 8, 9 or 10 to repeat an entry. With `-BayReview=<absolute folder in output>`, the [test](../Source/Shadyport/Tests/ShadyportBayTest.cpp) checks floor, capsule and room for the three cars, and saves the entry and the aerial view. Gallery 04 uses the same wide view as the chart. For the chart use `-BayChart` at 1920 × 1472, and follow step 5 of [Two city maps](#two-city-maps).

**Game direction approved by the player on 12 December 2026.** The base belongs to the player and sits outside the city servers. The player decides when to enter and chooses **Thief**, **Police** or **Civilian**. Each profile has its own objectives. Every entry and extraction preserves the session of the other players.

<a id="garagem-da-base"></a>
## Base garage

The garage starts with the **Tartan Mulligan**. Open **Garage** to choose any of the ten cars and two motorcycles. Use the mouse or the arrow keys and Enter. The base shows the active model and keeps the selection during the session, including on the return from the Bay. **Play solo** places the chosen car next to the character. Use **E** to get in, **WASD** to drive and **X** to open the rear doors of the Proxity Hauler. With **W** held, use **Space** with **A** or **D** to drift without losing pace. Release **Space** and the steering for the car to straighten up. Without **W**, **Space** locks the rear wheels and spins the car. Brake with **S**.

Driving is arcade, with [GTA V as the reference](Identity/Vehicles.md#comportamento). The drift settles at 42°. If you hold **E** to get out during a hard slide, the car loses speed along the slide path. In a straight line it keeps rolling by inertia. Impacts on bodywork and glass leave marks at the point of contact and follow the movement of the part. Repairing removes the marks and the damage.

The base selector gives immediate access to the four garage models. When you choose **Join server**, the Bay reserves a spot for your car and the other players see the same model. The car appears next to the entry point. If there is no free spot, entry is refused with a message. All players and the server need the same build. Purchases are left for a later phase.

Every garage model can be spawned from the Administrator menu (`K`). Use **O** with the Proxity Hauler stopped to open or close the cargo doors. Each car is generated from the files in its folder in `Assets/Vehicles`.

### Driving classes

Each model uses the complete tuning of its class. Two models of the same class accelerate, brake and corner in the same way and have the same speed limits. At the same perpendicular approach speed and against the same type of obstacle, they lose the same integrity. The shape of the bodywork determines where contact happens and which panel gets dented.

The [vehicle identity](Identity/Vehicles.md) page holds the table of accelerations, speeds and braking distances.

When adding a model in [ShadyportPlayableFleet.cpp](../Source/Shadyport/Gameplay/Vehicles/ShadyportPlayableFleet.cpp), choose the existing class. Adjust the common values in [ShadyportDriving.h](../Source/Shadyport/Gameplay/Vehicles/ShadyportDriving.h). To compare networked collisions in the Bay, run `Tests/Walkthrough.ps1 -Scenario FleetNet -Pair -Render -NoCapture`. The test compares integrity, dents, side bends and bodywork vertices on the server and the client.

**Chain collisions.** The 0.54 s interval that avoids counting bumper pressure twice applies to each pair. If a car is pushed into another, that new contact can cause damage immediately. The test `Tests/Walkthrough.ps1 -Scenario FleetChain -Pair -Render -NoCapture` rotates the four models through the three positions. Only the first car drives off. All three stay free until they settle. The test requires damage to the rear and front of the middle car, side bends on the last one and equal results in both processes. Add `-LagMs 60` to repeat with simulated lag.

## A trip to the city

The [trade and equipment guide](Economy.md) covers the West Garage shop, prices, cargo and selling at the wharf. Purchases stay with the player even after going down or being arrested.

At the base, choose a profile and join a server by IPv4 and port. You can also try the Bay solo. The balance, extracted bags, arrests and deliveries are kept in this PC's safe. The parcel and any loot not yet extracted belong to the current visit. **Home** abandons the visit without depositing them. **Esc → Controls** shows the commands. Hold **M** to get your bearings or **Tab** to check the population.

| Profile | What you do | When you get paid |
| --- | --- | --- |
| Thief | Explore both banks, the island and the Marina. Collect loot from the crates with **E**. | Sell the silk and the watches at the wharf. |
| Thief in the shops | Use **E** in the haberdashery or the jeweller's. Check your cargo with **B**. | You receive 450 per silk and 950 per watch after two seconds of selling at the wharf. |
| Police | Patrol the bank and the shops, investigate the last reported positions and use **E** next to a visible suspect on foot, up to 2.1 m away. An arrest only seizes the loot of the visit. | Each arrest is worth 450 credits. No report is needed to arrest a wanted player. |
| Civilian | Use **E** at the green bank counter to accept the parcel and again at the green wharf post to deliver it. Use **C** to report a visible suspect on foot up to 25 m away. The police receive a fixed position for 30 seconds. | The delivery is worth 300 credits. The job remains available even with no crime or police in the city. |

Cargo can travel in the boot. **E** gets in, a tap inside moves the lid and holding it gets out. Use **E** at the back of the car to transfer objects between the backpack and the boot.

Sell the loot on foot on the marked strip of the loading wharf. Being outside the strip or inside a vehicle does not count. Leaving the zone before the two seconds are up interrupts the delivery. The bridge may exist in the scenery and in the city traffic. Crossing it never deposits the loot.

## Transferring inventory during the visit

**B** opens the backpack, the equipment and the Hotbar. Use **Interact** (**E** by default) next to a house, cabinet, crate or cargo dropped by another player to look through the loot. To open the boot, use the same interaction on foot at the back of the stopped vehicle. You can then get in and drive with the panel open. The mouse is free to select and drag, and **Esc** closes the panel. The keys for **Personal inventory** and **Interact** can be changed in **Settings → Controls**.

In **Settings → Keys**, each action has a primary shortcut and an optional secondary one. With the inventory open, Ctrl starts neither a crouch nor a slide. Use **Ctrl + left click** to transfer an object between the backpack and the open container. Keep both held and move the mouse over other objects of the same grid to transfer them in turn, one every 0.15 s. Those waiting are marked and, if you release the button, stay where they were. **Take all** uses the same pace. Without Ctrl, the left button drags a single object to the cell you choose. Under **Quick move**, you can assign both wheel directions to transfer directly over the object.

The inventory grid has 30 cells (6 × 5). Pieces take up a continuous area. A Calafate takes two cells side by side. If you prefer, select an object and use the transfer action to find room automatically. The Hotbar in the bottom right corner shows up to six shortcuts. Drag an object to assign the number and right-click a shortcut to clear it. This also works with loot or the boot open. An object dragged from the container to the Hotbar goes to the backpack first. Weapons must be equipped. A stack assigned from the backpack occupies only its Hotbar slot. Drag it back to a free cell or right-click to return it automatically. If there is no room, the stack stays on the Hotbar. Equipped weapons and protected pouch items keep their shortcuts.

The map has containers with their own contents, and the boot stores the objects loaded into it. The city validates reach, space and ownership. Selling silk and watches keeps the values of the Bay economy. Loose loot and the contents of a boot belong to the current visit.

**Integration of 13 December 2026.** The first proposal of each group approved by the player entered the Bay as Cais, Janelas and Doca. The test `python -B Tests/field_inventory.py` confirmed in Unreal 5.9 running with the menu open, firing after closing it, weapon switching, the Hotbar, the 16 house items, the rejection of limits and collisions, and transfers with the car moving. `Tests/check.ps1` and the three-player Bay regression also passed during the integration.

## Running in development

Open **Play Shadyport** and choose **My Base**. The optional technical shortcut **Shadyport Live** goes straight to the base. If no local server is running, from the Shadyport root and with the editor module up to date, run `Tools/Shadyport.ps1 Live -CityServer` once to create an independent Bay on this PC. The console shows the process PID and the local address. Open `Tools/Shadyport.ps1 Live -Base` and choose **Join server**. The initial address is `127.0.0.1:7777`. Use the `-Port` option if the port is taken.

To play on LAN with a host, start `UnrealEditor-Win64-DebugGame.exe` with the absolute path of `Shadyport.uproject` followed by `/Game/Shadyport/Maps/PortoGaia?listen?Profile=0 -port=17931 -game`. The other players use the IPv4 address of that PC and port 17931 at the base. Everyone must use the same build. The host of a listen session keeps the city open and returns to the garage after extraction. On the independent server everyone can return to the base. The earlier Windows 0.4 executable still uses the old rules.

To test combat between two players without going through the base, use [TESTZONE > F4](Team.md#testzone).

## Current limits and tests

The bank keeps the civilian job. The configured limit of 24 connections is provisional. Payment values and times are test parameters. The current base is the private garage interface with a local safe in `Saved/SaveGames/Base-v1.txt`. The city validates actions. Saving is local and editable, with no accounts or protected online economy. Still to be developed: a base that can be furnished, persistent storage of individual objects, other targets and jobs, and extensive destruction.

**Game hypothesis.** A civilian on the way to deliver a parcel can see the card being stolen, warn the police and still earn the wage. If the civilian needs a crime in order to work, if the officer can follow the thief through walls or if one player boarding restarts everyone else's work, the experience fails.

**Regression.** `Tests/check.ps1` checks the pure rules. `python -B Tests/open_bay.py` uses three Unreal DebugGame instances with isolated profiles. The test places the players at meeting points, injects input and observes replicated state and deposits. To see the cipher, the arrival at the wharf and the return to the base, use `--capture` with an existing temporary folder. The human test should include finding the bank from the garage, choosing the route with the market blocking the straight line to the wharf, and deciding whether reporting is worthwhile.

## Knockdown, squads and syringe

**24 December 2026.** Lethal damage always knocks the player down, including solo players without a syringe. While down, they have a further **150 health**. Without further damage, bleeding drains **2.5 health per second** for **60 s**. They crawl slowly and cannot shoot, aim, drive or interact. Armour plates stop protecting. Whoever knocked them gets the kill in the kill feed, with the badge and the sound, even when someone else finishes them. Without a knocker, as after a fall, it goes to whoever finishes them.

- Losing the last standing squad mate or leaving the squad does not end knockdown. A squad mate can revive without either player carrying a syringe.
- **Giving up:** while down, hold the space bar for 3 s to bring forward the elimination by bleeding. Releasing the key, starting to use the syringe or receiving help from a mate cancels giving up.
- **Reviving:** next to a downed mate, hold **Interact** (**E**) for **5 s**. Both can move as long as they stay within reach. Hits still deal damage to the rescuer. While the rescuer remains on their feet, hits do not interrupt the gesture or reset the five-second timer. When the key is released, the bleeding resumes and the progress falls back one second per second down to zero. Any squad mate can pick up the remaining progress. Moving away during the revival or no longer standing interrupts it and clears the progress. The revived player returns with **50 health**. Bleeding stops while reviving.
- **Syringe (legendary):** can only be used while down. With the syringe in the inventory, hold the interaction key (E by default) without equipping it. Releasing interrupts the injection without spending the syringe. The progress falls back one second per second down to zero and, when the key is held again, the injection resumes from the remaining point. It can also be used from the quick bar or the backpack. It takes **4 s**, can be used while crawling, continues through nonlethal hits while down and gets the player up with **50 health**. For now it can only be obtained in the Administrator Menu (**K**). The shop and the loot are still to be decided.
- **No automatic recovery (19 December 2026):** in every mode, health and plates do not come back over time, even out of combat. Health is recovered with healing items, by being revived or by respawning. Plates are recovered by applying another or by respawning with the kit. Whoever is repositioned while still alive (falling off the map, leaving a car without room, completed sale) keeps the health, plates, knock and consumables they had.
- **Squads in the room:** up to 3 players on the same side. Turn to a mate less than 2.5 m away and press **Interact** to invite them. Whoever receives the invitation does the same, within 20 s, to accept. Whoever leaves the room also leaves the squad. Guilds will form these squads from the menu, as separate work.
- **Rules:** `Source/Shadyport/Gameplay/ShadyportDownRules.h`, tested in `Tests/DownRules.cpp` by `Tests/check.ps1`. Server logic in `Gameplay/ShadyportSquad.cpp`.

<a id="caldeira"></a>
## Caldera

The shortcut [Shadyport - Caldeira na Baia](Organization.md#atalhos-técnicos) opens Doca 09 as a thief in the main project. The [Caldera room](Organization.md#atalhos-técnicos) preserves the original study for comparing the models and the effects.

In the utility selection, use **U** to equip or put away and **1–7** or the wheel to choose. With the field inventory active, use the shortcut assigned to the grenade. Mist, Tremor, Glare and Kelp each stack to five per cell. Each K grant adds one grenade. Additional stacks use free backpack cells. When a shortcut runs out it takes another unbound stack of the same type, or clears if none remains.

The right button brings the aim in over the shoulder. Hold the left one to prepare the grenade and release it to throw. You can release the right before the left without losing the preparation. A quick click also throws on release. A thin white line appears when aiming or preparing the throw. It shows only the end of the arc, with a small ring where the grenade lands. Against a wall, a dot marks the hit and a fainter line follows the fall to the floor. Bounces on the floor are not shown, and nothing is drawn after the throw. The character turns to throw even when running sideways or backwards. The grenade leaves the hand at the end of the arm's forward swing.

### Throw and flight

The projectile and the aim line use the same step in `ShadyportCaldera.cpp`, so the grenade first touches the floor where the line ends.

- **Launch:** 22 m/s along the view plus 6 m/s perpendicular to it, upwards. The runner's speed is not added and the grenade never flies backwards. On flat ground a level throw stops about 26 m away and the longest reaches 37 m.
- **Flight:** gravity of 13 m/s² and a constant horizontal slowdown of 2 m/s².
- **Bounce:** it keeps 20% of the speed into the surface and 50% along it. After two bounces it lies still on the floor, or drops straight down beside a wall.
- **Fuse, from the release:** Tremor 3 s, Kelp 2.5 s, Mist and Glare 2 s. Tremor and Glare also go off in the air. Mist and Kelp grow from the ground, so a canister still in the air opens on its next floor contact.
- **Gesture:** 0.25 s to take it out, at least 0.45 s to pull back, 0.15 s of forward swing, 0.60 s until the weapon is ready and 1 s between throws.
- **Pose:** one hand holds the grenade high beside the shoulder and the other arm keeps the stride, standing or crouched and over both shoulders. The hand goes to the belt to take the grenade out, to change it and to put it away. In the throw the torso leads, then the collar, the elbow and the hand, and the arm follows through across the body before it returns to the weapon. A cancelled throw goes back to the hold.
- **Code:** `ShadyportThrowPose.inl` writes the right arm in joint angles over the empty-handed gait and the left shoulder mirrors it. The release is solved so the grenade leaves where the aim line starts, so change its heights together with the ones in `UtilityTick`. Each body has its own closed palm.

`python Tests/grenade_flight.py` replays the flight with the constants of the code, without opening Unreal.

Each piece has its own recovery time. After the throw, the character goes back to the Shipyard equipment. The civilian profile keeps the job and the reports.

| Key | Piece | Effect in the match |
| --- | --- | --- |
| 1 | Mist | Hides the scenery, the characters and their indicators. The player's HUD remains, also when aiming inside the cloud. The smoke closes the openings left by shots and by Tremor. |
| 2 | Tremor | Immediate damage, a reaction, and a fall when health reaches zero. |
| 3 | Glare | Covers the screen in white and restores vision gradually. The comfort option uses a dark tone with the same occlusion. |
| 4 | Pitch | Creates a fire zone with periodic damage. |
| 5 | Beacon | Lights the ground and leaves a visible signal column in the scene. |
| 6 | Kelp | Creates a green cloud that takes health while the character is exposed. |
| 7 | Echo | Attracts opposing autonomous characters that are free to investigate. |

Damage and flash affect the thrower and opponents on foot. Allies, civilians and players with respawn protection are safe. Smoke affects everyone's vision. Individual recovery ranges from 10 to 16 seconds and continues during respawn.

To repeat the validation, use `python -B Tests/caldera.py --capture output/caldeira-rede` and `python -B Tests/caldera.py --dock --capture output/caldeira-doca` with the DebugGame module up to date and Pillow installed. To check only the HUD when aiming inside the smoke, use `python -B Tests/caldera.py --mist --capture output/caldeira-fumo`. The tests use game input, local processes and temporary profiles. Controlled positioning requires the development test arguments.

The test confirms in the Unreal log which module each process loaded and checks its SHA-256. If a build replaces the module between the server start and the client start, repeat the test once the build finishes.

<a id="percurso-previsto"></a>
## Planned journey

**Specification of 19 December 2026, pending integration.** The following rules only apply to the new journey. See also the [planned economy](Economy.md#economia-prevista).

The [first entry](Identity/Entry.md#entrada-prevista) leads to the local lobby, **Southgate** (Porta Sul). On later visits, whoever owns a house starts at home. The normal menu goes through the local space and the world map before opening [Bahia](../Content/Shadyport/Maps/PortoGaia.umap). Entry through a guild uses the same profile and the same cargo.

1. Talk to Ksum Nole with **E**. You receive the free Tartan Mulligan in the first conversation and can buy equipment. The car becomes available again in the lobby.
2. To serve in the police on the next visit, use **E** at the police station counter. The HUD shows the enlistment. Repeat to cancel.
3. Drive to the edge of the lobby. The world map opens automatically. If you cancel, you return facing inwards. You can go back to the lobby, enter Bahia or confirm the purchase of the house for 100,000 credits.
4. The private house has parking, 60 cells of storage, a computer with access to the black market with **E** and an exit to the world map. Bahia is shared. Entries, exits and deaths preserve the activity of the other players.

### Mask and reputation

You enter as a civilian, unless you have a police place. You can buy, carry and equip weapons. The server blocks shooting, throwing utilities, heists and opening loot containers while you are a civilian. **M** shows the local map and **B** opens the inventory and shows the reputation.

Use **I** to put on the mask. You can change the key in **Settings → Keys**. The gesture takes about two seconds and damage interrupts it. When it ends, you become a bandit in everyone's eyes, including those who arrive later. The mask stays on until you leave. Only the first crime makes you wanted. Selling, dying, being arrested or leaving ends the search. The next visit starts without a mask.

Reputation starts at zero. A bandit who injures a civilian loses 5 points, at most once per minute per victim. Killing a civilian costs 25 points. For now, reputation does not rise and has no other effects. The police use weapons without a mask, bring their own equipment, and cannot put on the mask or injure civilians.

<a id="serviço-policial"></a>
#### Police service

The server decides the place on entry, counting whoever arrives and the officers on duty. There is one place for every four players, rounded down, with at least one. If the city loses population, officers keep their place until they leave. Without a place, you enter as a civilian and receive a notice that there are no police places.

| People in Bahia | 1–7 | 8–11 | 12–15 | 16–19 | 20–23 | 24 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Places | 1 | 2 | 3 | 4 | 5 | 6 |

The integration contract of 19 December provides for **5,000 credits per 30 minutes of service** in Bahia and **450 credits per arrest** of a wanted player with **E**, paid only once. The time accumulates between visits and stops counting after five minutes of inactivity.

The [initial journey plan](Future/Prompt-Lobby-Shop-BlackMarket.md#regras-decididas) gives different values (10,000 and 20% of the seizure). Confirm the version in force in `ShadyportRoles::SalaryPay` and `ShadyportRoles::ArrestReward` before comparing results.

#### Leaving by the wharf

See the [prices and losses per type of exit](Economy.md#fim-da-visita). Every role can leave even without loot. Abandoning the visit or closing the game in the city costs the same as dying. On death you return to the house or, without one, to the lobby.

Cargo can travel in the boot. **E** gets in, a tap inside moves the lid and holding it gets out. Use **E** at the back of the car to transfer objects between the backpack and the boot.

Stay on foot for two seconds on the marked strip of the loading wharf or next to the side counter to sell the loot and open the world map. Being outside the strip or inside a vehicle does not count. Leaving the zone before the two seconds are up interrupts the delivery. The bridge may exist in the scenery and in the city traffic. Crossing it never deposits the loot.

### Pending tests

The profile is local and editable. To check the journey, start from a new profile, buy a green weapon, drive the free car to the map, enter Bahia, rob a shop and leave by the wharf. Check the balance in the lobby. With three clients, check that the civilian is refused when shooting, the mask as seen by the others, the first crime and the arrest. Repeat with the place taken and confirm that the second candidate enters as a civilian. Also test the protection of the pouch after a restart and the isolation of the TestZone.

In the TestZone and in the Alpha-Tester rooms, the inventory is complete, shooting does not need a mask and the profile is untouched. Reloading spends ammunition in every mode. The syringe is sold on the black market and can be used from the pouch during the knock.
