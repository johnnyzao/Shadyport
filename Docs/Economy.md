# Shadyport · Trading in the Bay

To play, see the [routes and alarms of the 37 sites](Heists.md). To compare heists, see the [results by ID](#resultados-por-local) and the [purchase times](#tempo-até-cada-mochila). The [historical reference](#comércio-anterior) and the [lobby and house proposal](#economia-prevista) have their own launch rules.

<a id="economia-dos-assaltos"></a>
## Heist economy

**One run without tools through H1, C2 and G2 covers the Bica if you manage to sell the three stacks of banknotes.** The minimum is 75 + 600 + 600 = 1 275 cr. The level 1 test sold 1 388 and left 188 after the purchase. The 10.12 min of the minimum route are an estimate with the most distant entry, with no losses, disputes or waits for restock. With 15% of trips lost, the saving simulation gives 11.61 min on average. There is no guarantee of a purchase within 15 min.

### Sale and tools

The server calculates `FieldLootValue` over the backpack, excludes personal items and adds up silk, watches, banknotes and types 110–137. The sale at the wharf requires 2 s on foot. Weapons, ammunition, tools and consumables do not enter this total. The `Cloth` and `Watches` counters are still available for the old routes. The balance limit in `ShadyportTrade::Limit` is 2 000 000 000 cr.

| Type | Item | Grid | Legal purchase | How to obtain or spend |
|---|---|---|---:|---|
| 100 | Lockpick | 1 × 1 | 100 | Stack up to 5. Spends one per lock. H1 guarantees one. The street has a 25% chance of giving 1–2. |
| 101 | Crowbar | 2 × 1 | 400 | Reusable. Gas station shelf (1/3), street and warehouse crate (1/5). |
| 102–104 | Keys C1–C3 | 1 × 1 | — | One use at the matching store. Drawers in stocked H2–H6 have a 30% chance of giving one of the three. |
| 105 | Medical pass | 1 × 1 | — | Stocked H2–H6 (10%) or hospital desk (25%). Consumed at the restricted door. |
| 106 | Drill | 2 × 2 | 3 000 | Three uses. Each one costs 1 000 if you use all three. Warehouse crate (25%), pawn shop cabinet (20%) or fabric shop storeroom (10%). |
| 107 | Police pass | 1 × 1 | — | Hospital filing cabinet (20%) or Night Shift. One access per pass. |
| 108 | Bank pass | 1 × 1 | — | Townhouse safe and hospital filing cabinet (10% each) or Inside Job. Consumed at the back entrance. |
| 109 | Dispatch code | — | — | Knowledge per player and per restock. Does not take a cell. |

Prices in [ShadyportShops.cpp](../Source/Shadyport/Gameplay/ShadyportShops.cpp). The dash means the legal catalogue does not sell that access. The probabilities refer to the draw of a stocked container.

### Sale value per unit

Width and height count separately. Six scattered cells may not fit a server. The dimensions come from [ShadyportFieldGrid.cpp](../Source/Shadyport/Gameplay/ShadyportFieldGrid.cpp) and [TierTwo.h](../Source/Shadyport/Gameplay/Heists/TierTwo.h).

| Type | Loot | Grid | Sale (cr) |
|---|---|---|---:|
| 64 | Silk | 1 × 1 | 450 |
| 65 | Watch | 2 × 1 | 950 |
| 67 | Cash | 1 × 1 per stack | 1 per banknote |
| 110 | Silver cutlery | 2 × 1 | 240 |
| 111 | Portable radio | 1 × 1 | 400 |
| 112 | Bottle of liquor | 1 × 2 | 160 |
| 113 | Tobacco | 1 × 1 | 100 |
| 114 | Perfume | 1 × 1 | 300 |
| 115 | Mobile phone | 1 × 1 | 650 |
| 116 | Digital camera | 2 × 1 | 700 |
| 117 | Ring | 1 × 1 | 550 |
| 118 | Game console | 2 × 1 | 800 |
| 119 | Medicine box | 2 × 1 | 550 |
| 120 | Necklace | 1 × 1 | 1 250 |
| 121 | Laptop | 2 × 1 | 2 200 |
| 122 | Antique coins | 1 × 1 | 1 250 |
| 123 | Surgical supplies | 2 × 2 | 1 800 |
| 124 | Documents | 1 × 1 | 1 000 |
| 125 | Diamonds | 1 × 1 | 3 000 |
| 126 | Painting | 3 × 2 | 4 200 |
| 127 | Statuette | 2 × 2 | 3 200 |
| 128 | Server | 3 × 2 | 5 000 |
| 129 | Antibiotics crate | 2 × 2 | 3 600 |
| 130 | Gold bar | 2 × 1 | 6 000 |
| 131 | Antique violin | 3 × 2 | 9 000 |
| 132 | Bahia crown | 3 × 2 | 15 000 |
| 133 | Evidence bag | 2 × 1 | 1 000 |
| 134 | Special cargo | 3 × 2 | 1 500 |
| 135–137 | Red sails, Blue lighthouse, White bridge | 2 × 1 | 2 500 each |

<a id="prémios-e-acontecimentos"></a>
### Rewards and events

The amounts in [MissionRules.h](../Source/Shadyport/Gameplay/Heists/Missions/MissionRules.h) are totals per mission. The eligible participants share credits and lockpicks. Passes have one recipient. The sale reward and the mission reward are separate accounts.

| Profile | Missions and rewards in credits |
|---|---|
| Thief | First Night 500 and 3 lockpicks · Shopping List 1 500 · Quiet Hands 1 200 · Smash and Run 2 500 (45 s) · Night Shift 3 000 and police pass |
| Thief | The Wrong Painting 2 800 · Special Delivery 3 500 · Lost Evidence 5 000 · Inside Job 1 000 and bank pass · Captain's Safe 4 000 |
| Police | Patrol 600 · Alarm Response 500 (60 s) · Recovered Goods 10% of the seized value, rounded down · Stakeout 900 (180 s) |
| Civilian | Bank Parcel 300 · Pharmacy Run 1 050 · Shop Restock 600 · Good Witness 400 |

Outside missions, closing an eligible incident pays up to 200 cr and an arrest pays 450 cr. [ShadyportRoles.h](../Source/Shadyport/Gameplay/ShadyportRoles.h) sets the salary at 5 000 cr per 30 min of duty and the inactivity threshold at 5 min.

**Armoured Van** yields 10 000 in banknotes after 60 s of drilling. **Hot Goods** adds half the value of the active category, rounded down. Electronics covers 111, 115, 116, 118, 121 and 128, jewellery 65, 117, 120 and 125, medicine 119, 123 and 129. **Auction Night** tries to place the crown and, failing that, a gold bar. **Shipment** uses statuette 127 (3 200 cr). **Blackout** changes the risk with no direct reward. The trials exclude the events. Only the [comparison by profile](#recalibração-por-perfil) includes missions.

<a id="resultados-por-local"></a>
## Results by site

**370 000 site draws**, 10 000 per ID, with the tables `RollTierOne` to `RollTierFour`. Each tenth is the average of the 1 000 lowest or highest results. The cells column includes the drawn cargo, even with no sale value. Walk is the estimated time from the nearest entry to the site and from there to the wharf. Total includes interaction and sale. The cr/min column divides the gross average by the total duration in minutes. The last column uses the visit and the restock of the same site, with the travel absorbed by the wait. The level 1 simulator does not print that column.

| Level | ID · Site | Average cr | Worst 10% | Best 10% | Cells | Walk s | Total s | cr/min | Repeat cr/min |
|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 0 · Small House | 1202.72 | 586.72 | 2116.23 | 6.40 | 255.8 | 300.8 | 239.93 | — |
| 1 | 1 · Small House | 1196.86 | 87.32 | 2210.80 | 6.22 | 129.6 | 172.5 | 416.38 | — |
| 1 | 2 · Small House | 1193.63 | 91.15 | 2211.58 | 6.22 | 90.8 | 133.7 | 535.75 | — |
| 1 | 3 · Small House | 1205.48 | 95.72 | 2217.17 | 6.22 | 250.7 | 293.6 | 246.39 | — |
| 1 | 4 · Small House | 1202.74 | 107.73 | 2215.11 | 6.25 | 318.0 | 360.9 | 199.93 | — |
| 1 | 5 · Small House | 1204.01 | 117.19 | 2211.79 | 6.25 | 323.3 | 366.2 | 197.24 | — |
| 1 | 6 · Corner Store | 1499.15 | 966.72 | 2472.66 | 4.24 | 124.8 | 171.8 | 523.59 | — |
| 1 | 7 · Corner Store | 1488.03 | 967.92 | 2471.52 | 4.20 | 235.5 | 282.5 | 316.07 | — |
| 1 | 8 · Corner Store | 1497.24 | 966.55 | 2476.18 | 4.24 | 330.0 | 377.0 | 238.27 | — |
| 1 | 9 · Gas Station | 1297.64 | 965.50 | 1633.67 | 6.66 | 145.1 | 176.1 | 442.08 | — |
| 1 | 10 · Gas Station | 1298.60 | 965.24 | 1632.49 | 6.66 | 230.6 | 261.6 | 297.83 | — |
| 1 | 11 · ATM | 899.99 | 764.86 | 1035.81 | 1.00 | 130.2 | 177.2 | 304.77 | — |
| 1 | 12 · ATM | 899.42 | 763.62 | 1035.07 | 1.00 | 61.9 | 108.9 | 495.32 | — |
| 1 | 13 · ATM | 899.95 | 764.47 | 1035.01 | 1.00 | 245.2 | 292.2 | 184.82 | — |
| 1 | 14 · ATM | 900.52 | 764.46 | 1035.88 | 1.00 | 319.6 | 366.6 | 147.37 | — |
| 1 | 15 · Street | 597.38 | 329.70 | 869.41 | 2.65 | 167.3 | 193.3 | 185.41 | — |
| 1 | 16 · Street | 601.33 | 329.96 | 871.67 | 2.65 | 82.1 | 108.1 | 333.71 | — |
| 1 | 17 · Street | 598.34 | 329.78 | 869.78 | 2.65 | 66.0 | 92.0 | 390.32 | — |
| 1 | 18 · Street | 598.24 | 329.99 | 870.58 | 2.64 | 106.7 | 132.7 | 270.40 | — |
| 1 | 19 · Street | 599.17 | 327.83 | 870.97 | 2.66 | 221.9 | 247.9 | 145.00 | — |
| 1 | 20 · Street | 599.23 | 329.10 | 871.00 | 2.66 | 232.9 | 258.9 | 138.87 | — |
| 1 | 21 · Street | 599.32 | 329.42 | 871.48 | 2.65 | 236.7 | 262.7 | 136.87 | — |
| 1 | 22 · Street | 597.31 | 328.59 | 871.86 | 2.65 | 205.4 | 231.4 | 154.90 | — |
| 1 | 23 · Street | 600.29 | 331.22 | 870.29 | 2.65 | 317.7 | 343.7 | 104.79 | — |
| 1 | 24 · Street | 599.70 | 329.48 | 870.67 | 2.66 | 302.0 | 328.0 | 109.70 | — |
| 2 | 25 · Townhouse | 3500.73 | 2402.47 | 4591.25 | 6.19 | 110.7 | 167.7 | 1252.30 | 219.94 |
| 2 | 26 · Townhouse | 3504.39 | 2393.13 | 4592.12 | 6.20 | 61.1 | 118.1 | 1780.10 | 220.17 |
| 2 | 27 · Townhouse | 3506.30 | 2418.82 | 4595.26 | 6.20 | 330.9 | 387.9 | 542.36 | 220.29 |
| 2 | 28 · Fabric Shop | 2505.37 | 1727.02 | 3271.62 | 5.40 | 93.3 | 124.3 | 1209.67 | 238.99 |
| 2 | 29 · Electronics Store | 3796.02 | 3550.00 | 4050.00 | 5.49 | 328.9 | 356.9 | 638.11 | 305.31 |
| 2 | 30 · Pawn Shop | 4013.97 | 2651.62 | 7484.05 | 5.50 | 238.9 | 294.9 | 816.55 | 252.45 |
| 3 | 31 · Hospital | 9103.72 | 8294.65 | 9905.49 | 15.06 | 260.6 | 296.6 | 1841.78 | 442.64 |
| 3 | 32 · Jewelry Store | 8007.37 | 7061.68 | 8901.50 | 9.49 | 89.1 | 175.1 | 2743.31 | 374.18 |
| 3 | 33 · Dock Warehouse | 7005.70 | 6577.75 | 7429.48 | 13.39 | 66.0 | 106.0 | 3966.41 | 339.53 |
| 3 | 34 · Marina Yacht | 13224.09 | 10100.06 | 16301.12 | 14.00 | 345.3 | 431.3 | 1839.83 | 500.91 |
| 4 | 35 · Police Station | 18408.06 | 17174.11 | 19636.33 | 8.54 | 117.64 | 176.64 | 6252.57 | 512.05 |
| 4 | 36 · Bay Bank | 30010.92 | 28308.35 | 31799.24 | 21.97 | 87.02 | 252.02 | 7144.85 | 628.94 |

**Observed progression in cr/min per trip** — N1 104.79–535.75 · N2 542.36–1 780.10 · N3 1 839.83–3 966.41 · N4 6 252.57–7 144.85. The margin between H3 and Townhouse 27 is only 6.61 cr/min. A real detour can invert that order. On repetition, the highest nominal ceiling of N1 is 187.50 (1 500 / 8 min, before counting the opening), below the 219.94 of N2. The maximums of N2 and N3 are 305.31 and 500.91, below the next minimums of 339.53 and 512.05.

**[assumed] Adjustments to the targets** — Hospital from 6 000 to 9 100 and Marina Yacht from 7 500 to 13 200 to compensate for the trip and exceed Townhouse 26. Police Station from 12 000 to 18 400 to overtake the yacht on repetition. With 12 000 and a cycle of 2 157 s, the police station would yield 333.80 cr/min. The targets are trial parameters. The actual average depends on the draw.

<a id="tempo-até-cada-mochila"></a>
## Time to each backpack

Average minutes per person to gather each price starting from zero, including the purchase route. Each column represents a strategy. The purchases are independent, without discounting a previous backpack. The prices come from [ShadyportTradeRules.h](../Source/Shadyport/Gameplay/ShadyportTradeRules.h). The trials use the 6 × 5 field grid and distinguish it from the slots of the old trade.

| Backpack | Price cr | N1 starter | N2 equipped | N3 equipped | Police station ÷ 3 | Bank ÷ 3 |
|---|---:|---:|---:|---:|---:|---:|
| Bica | 1 200 | 11.61 | 17.18 | 7.99 | 10.70 | 14.16 |
| Vazante | 5 000 | 25.58 | 17.18 | 7.99 | 11.48 | 14.16 |
| Giro | 9 000 | 44.38 | 20.90 | 8.01 | 53.16 | 32.18 |
| Mareta | 15 000 | 69.82 | 35.97 | 32.24 | 95.51 | 70.53 |
| Calafate | 40 000 | 176.68 | 86.08 | 61.60 | 286.62 | 238.79 |

### Hourly gain with losses

| Route by ID | Target per person (cr/h) | Result (cr/h) | Assumptions |
|---|---:|---:|---|
| New · 0 → 7 → 10 | 12 000–18 000 | 14 144.14 | Lockpick from H1, no C2 key or crowbar. Average cycle of 643 s. |
| Equipped · 18 → 21 → 0 → 7 → 10 → 22 → 12 | 25 000–35 000 | 27 261.36 | Crowbar already acquired. Average cycle of 682.30 s. |
| Equipped · 25 → 28 → 29 | 25 000–35 000 | 31 383.93 | Cycle of 955 s. Does not deduct lockpick renewal. |
| Equipped · 33 → 32 | 25 000–35 000 | 33 033.57 | 183.59 s of total travel, cycle of 1 284 s. Code at the container, six separate cargo cells and one drill charge of 1 000 per attempt. |
| Team of three · 25 → 28 → 32 → (36) → 33 and 30 → 34 → 27 → 29 → 26 | 30 000–45 000 | **30 311.22** | Alternates the routes, buys one drill per visit and enters the bank when available. 15% loss per carrier. |
| Police · Patrol and Alarm Response | 12 000–20 000 | **14 101.88** | One patrol followed by two alerts, average wait of 240 s per alert. Includes salary for active duty. |
| Civilian · Bank Parcel and Pharmacy Run | 8 000–12 000 | **8 105.76** | Equally likely choice, 10% of interruptions before the last delivery. |

**Repeating a single site** falls short of the team's target. The [N4 trial](../Tests/heist_economy_four.cpp) includes the charge at 1 000 and the lockpicks. The costs are 1 100 at the police station and 2 200 at the bank. The estimate is only 8 093 and 9 769 cr/h per person. It applies `(0,85 × média − custo) × 3 600 / (3 × ciclo em segundos)` with cycles of 2 157 and 2 863 s.

**[assumed] Savings per level.** Walking at 5 m/s, flat distance multiplied by 1.25, 20 s extra per site, 2 s sale, purchase with 5 s at the counter and full loss of the cargo in 15% of the saving attempts. The bank adds up the 12 locks in series and the 90 s of drilling with no jamming. Walking with gold, preparing passes, driving, competition and waiting for players within the 80 m can change the results. The simulators share the game's draw, but keep coordinates, travel assumptions and part of the dimensions in standalone C++.

<a id="recalibração-por-perfil"></a>
### Recalibration by profile

**All three averages meet the targets.** The team is 311.22 cr/h above the minimum and the civilian 105.76. The police margin is 2 101.88. These are simulation results. The server payment and the players' times require validation in a match.

[heist_economy_roles.cpp](../Tests/heist_economy_roles.cpp) posts each purchase, loss and payment to two accounts over the same routes and draws. Each of the 14 scenarios measures 10 000 consecutive hours after one hour of warm-up. Each tenth is the average of the 1 000 extreme hours after the change. Net values in cr/h per person.

| Profile | Before | After | Change | Worst 10% | Best 10% |
|---|---:|---:|---:|---:|---:|
| Team of three | 26 812.62 | 30 311.22 | +3 498.60 | 17 820.43 | 41 229.18 |
| Police | 4 260.38 | 14 101.88 | +9 841.50 | 11 384.55 | 16 322.30 |
| Civilian | 4 802.35 | 8 105.76 | +3 303.41 | 5 817.60 | 10 158.30 |

**[assumed] Common conditions.** Each profile runs separately, on foot at 5 m/s, with a 25% ground detour and crossing the bridges at their ends. No competition for the cargo or restock blocks at 80 m. The cost counts in the hour of the purchase and the income in the hour of the payment. Losing loot or failing a mission prevents the credit, with no second debit.

- **Team.** The drill drops from 6 000 to 3 000. The tools go at the end of the visit, so the team pays for the whole drill even when charges are left over. In 34 986 purchases, the saving per person and hour is `34 986 × 3 000 / (3 × 10 000)`. Purchases drop from 8 688.21 to 5 189.61 cr/h. 31 710.68 from sales and 3 790.15 from missions stay the same. The three players have balance for the material, start from different entries and wait for the last one at the market. The first route takes three crowbars and three lockpicks, plus twelve if there is a bank. The second takes one crowbar and four lockpicks. In the 8 747 banks, they enter through the front, solve the cipher in 10 s and open safes during the 90 s of drilling, with 5 s per resumption and up to two jams. Each one takes a bar. There are 30 s until a new visit to the same city. The Smash and Run and Captain's Safe rewards are split once and are kept in losses on the way to the wharf. Each carrier sells their own cargo. The average per three does not imply transfer between players.
- **Police.** Rewards and incidents yield 4 260.38 cr/h. The salary adds 19 683 payments of 5 000 in 10 000 hours. The counter starts at zero after the warm-up, accumulates full periods of 1 800 s and keeps the remainder between hours. Only the excess of each motionless wait above 300 s suspends the count. The wait varies uniformly between 120 and 360 s. There are 5–15 s of reaction and 20–80 s of suspect presence. If the police officer arrives before the exit, there is a 50% chance of an arrest. Of the 74 677 responses, 21 968 arrive in time. 37 338 patrols, 7 508 arrests and 29 192 single closures before the alarm expires also count.
- **Civilian.** Pharmacy Run rises from 500 to 1 050. With 60 062 completed deliveries, the increase is `60 062 × 550 / 10 000`. Bank Parcel stays at 300 per delivery, paid once in 59 975 completions. Each acceptance and interaction takes 5 s. The pharmacy requires passing through the hospital and two houses. The bank suspends collection for 105 s per heist, with 2 010 waits. Each of the 13 045 interruptions costs 30 s and a new random entry.

**Limit of the police model.** The trial assumes valid movement between waits and a continuous visit. [PoliceShift.h](../Source/Shadyport/Gameplay/Heists/PoliceShift.h) requires a horizontal movement of at least 2 m to start or renew the activity window. If the police officer stays still between calls, the trial may overestimate the salary. The code check confirms the call in `TradeStep` and the contract values. The simulation does not run the server.

**Sensitivity.** With 30% losses per carrier the team drops to **24 675.58**. At 4 m/s, team and civilian drop to **26 269.40** and **6 591.24**. With an average wait of 480 s per alert, the police receive **10 304.25**, of which 7 451.50 is salary. These four scenarios are below the targets. In a city without crimes, doing only Stakeout yields 19 879.12. Only Bank Parcel yields 8 627.76 and only Pharmacy Run yields 9 004.91. Travel times, losses and alert frequency should be measured before changing prices again.

### Reproducing without Unreal

In Developer PowerShell x64 with MSVC, from the root. Keep the assertions active. The seeds for N1 to N4 are 1220, 1221, 1222 and 1254. The comparison by profile uses 1283–1289. Each program must end with `PASS`. For the profiles, `PASS` confirms the accounting and the rules. Check `before` and `after` to know whether each average is on target.

```powershell
$raiz = (Get-Location).Path
$destino = New-Item -ItemType Directory -Path "output/loot-bahia/sim-$([guid]::NewGuid())"
$antesTemp, $antesTmp = $env:TEMP, $env:TMP
Push-Location $destino.FullName
try {
    $env:TEMP = $env:TMP = $destino.FullName
    foreach ($sufixo in '', '_two', '_three', '_four', '_roles') {
        $nome = "heist_economy$sufixo"
        cl /nologo /std:c++20 /EHsc /utf-8 /O2 "$raiz/Tests/$nome.cpp"
        if ($LASTEXITCODE) { throw "Falhou a compilação de $nome" }
        & ".\$nome.exe" | Tee-Object -FilePath "$nome.log"
        if ($LASTEXITCODE) { throw "Falhou o ensaio $nome" }
    }
} finally {
    $env:TEMP, $env:TMP = $antesTemp, $antesTmp
    Pop-Location
}
```

<a id="comércio-anterior"></a>
## Previous trade

The sections up to “Planned economy” preserve the reference of the previous trade. The two counters with automatic delivery, the 60 s deadline and the old commands do not describe the current heists. For trials in the engine, use the [commands in Development](Heists.md#ensaios-de-referência).

**Project reference.** [Loot and sale](#saque-e-venda) · [Prices and capacity](#catálogo) · [Art and captures](#arte-e-capturas) · [Persistence and trials](#persistência-e-ensaios)

## Approved rules

The loot from a heist only yields credits when you sell it. Equipment is bought at the Tide House and stays linked to the player, even if they die. Only loot can pass from hand to hand. Backpacks increase capacity and are not customisation options. There is no equipment scattered around the map.

The visit starts with the equipment from your vault. A new player has two pockets and zero credits. The three professions share the purchases of the local profile. Open the map with **M** to see the four trading points. Green marks the shop, coral marks the two heists and gold marks the sale.

## The first backpack

1. Enter Bahia as a thief. The silk and the watch yield 1 400 credits in two visits. You can also build up balance with arrests or deliveries.
2. Stay on foot for two seconds on the marked strip of the loading wharf or next to the side counter. The host stays in the city and the client returns to the base.
3. On the next visit find the **Tide House** opposite the West garage. Approach the green counter and use **E**. Choose the Bica and confirm the purchase. The balance drops 1 200 credits and the two slots become four. The backpack goes with the character.
4. Check the cargo with **B**. You can use consumable items. In the shop, the **arrows** and the mouse wheel go through the pieces, **Tab** and **Shift+Tab** change category and **Enter** confirms. **Backspace** stores an item in the reserve or unequips the piece. **Esc** closes. You can also click on the item and the action.

<a id="saque-e-venda"></a>
## Loot and sale

| Source | Cargo | Slots | Sale at the wharf |
| --- | --- | ---: | ---: |
| Fabric Shop | Silk | 1 | 450 cr |
| Jewelry Store | Watch | 2 | 950 cr |

Use **E** at the counter of a robbable shop with the thief profile. The server only grants the goods if they fit. The heist marks the player as wanted and depletes the counter for 60 seconds for the whole city. A watch and silk together take three slots and are worth 1 400 credits. The Bica can carry both and one Conserva.

With no bag in hand, **G** drops the goods. If the player goes down on foot, the goods can stay in a box for two minutes. Another thief can use **E** to pick up what fits. An arrest seizes the loot. **Home** abandons the visit without a deposit. None of these actions removes the purchases. The yellow bag still uses the bank's own rules, including the trunk. There are no items scattered around the map and no crafting recipes.

<a id="catálogo"></a>
## Catalogue

| Backpack | Total slots | Purchase |
| --- | ---: | ---: |
| Common (`Bica`) | 4 | 1 200 cr |
| Uncommon (`Vazante`) | 5 | 5 000 cr |
| Rare (`Giro`) | 6 | 9 000 cr |
| Epic (`Mareta`) | 8 | 15 000 cr |
| Legendary (`Calafate`) | 5 | 40 000 cr |

Identical consumables stack and each stack takes the space of one unit, both in the grid and in the cargo: 5 plates, 5 boxes of pills, 3 medic kits (Posto), 3 repair kits (Estiva) and 10 doses of cocaine. The syringe and the remaining items do not stack. You can carry up to 10 units of each consumable.

Since 19 December 2026, the five levels are the same bag, the [Duffel bag](../Assets/Equipment/Backpacks/Duffel/README.md), and are told apart by the rarity colour. The prices, the slots and the identifiers are the same as always. The old models left the game.

The first stack of Estivas takes only one slot in the Legendary. If the cargo exceeds the capacity of the new combination, the swap is blocked. Store items at the counter or sell the loot. A purchased piece can be equipped again without a new payment. Withdrawing a unit from the reserve takes priority over acquiring another.

The values of 5 000, 15 000 and 40 000, Bica, Giro, the shop heists and the remaining prices are initial values to test in Shadyport. The table used by the server is in [ShadyportTradeRules.h](../Source/Shadyport/Gameplay/ShadyportTradeRules.h).

| Category | Items and prices in credits |
| --- | --- |
| Vests | Kevlar uncommon 7 500 · rare 10 000 · epic 15 000 · legendary 40 000 |
| Utilities | Escuta 2 700 · Norteiro 12 000 · Estiva 750 |
| Consumables | Fonte 50 · Conserva 125 · Posto 350 · Meia-noite 180 · Plate 180 |

<a id="proteção-dos-coletes"></a>
### Vest protection

All vests give up to 100 protection points, separate from health. The rarity determines how many applications you need to complete to fill an empty vest. The same plate works on every model and each stack of up to five takes one cargo slot.

| Rarity | Vest | Plates | Cost to fill |
| --- | --- | ---: | ---: |
| Uncommon | Kevlar | 4 | 720 |
| Rare | Kevlar | 3 | 540 |
| Epic | Kevlar | 2 | 360 |
| Legendary | Kevlar | 1 | 180 |

At the Tide House, equip the vest and buy plates in **Consumables**. Open the inventory with **B** and assign a plate to the quick bar. One tap on that number's key starts the application at once, without clicking. The same goes for the other consumables. The syringe is used when knocked, by holding Interact, even if it is only in the inventory. The application takes two seconds, even on the move or with the Mareta full. If you have little space, you can buy and apply one at a time.

Each application completes the next segment. The rare Kevlar goes through 33, 67 and 100 points. If you have 60 points, the next plate takes you to 67. Damage consumes the protection first and the excess comes off health. If the application is interrupted or the vest is already full, you keep the plate. When you respawn or change vest, you start again with no protection.

The price of 180 credits is an initial test value. The [Bastilha](../Assets/Equipment/Bastilha/HANDOFF.md) is the approved model for the **Armor plate** item. All rarities use the same item, icon and model.

The Capsule HUD shows the protection above health, with the same width. Each vest divides the bar into the number of segments indicated in the table. The cyan fill advances for two seconds. The protection only takes effect when the server confirms the application. Damage is deducted immediately and the lost area shows a red fracture for 0.6 seconds.

The equipment stays linked to the player. Single-use items leave the cargo when the use ends successfully. The Estiva requires you to stand still with your feet on the ground. Assign the kit to slot 3 or 4 of the quick bar, close the inventory and press that slot's key next to the car. If you start walking or move more than 1.8 m from the bodywork, the repair is interrupted and you keep the kit. Damage taken interrupts the application. To put on vests below epic, stand still. When putting on epic or legendary Kevlar you can walk next to the counter. The general regeneration rules of the game stay the same. Coffee gives 8% more running speed for 15 seconds. The Norteiro points to the loading wharf and the Estiva repairs a damaged, stationary car, before the return to the garage.

**Limits of this phase.** The five backpacks use the approved meshes. Buying and carrying the remaining items works. Private groups and the Escuta voice are still missing. The Kevlar uses only a 2D illustration. The old rule of a floating Vazante as loot was removed. Facho and Volta remain off sale.

<a id="arte-e-capturas"></a>
## Art and captures

The current rules and prices are on this page. The studies keep the evolution of the ideas, including hypotheses since discarded.

| Revision | Decision | Materials |
| --- | --- | --- |
| [01 · Collection](Identity/Equipment.md) | Visual identity approved for the 20 pieces. | [Overview](../Assets/Equipment/Collection.png) |
| [02 · Use](Identity/Equipment-02.md) | Revision of the effects and the finish of the Dobra. | [See the bandage](../Assets/Equipment/Revision-02/index.html#penso) |
| [03 · Backpacks](Identity/Equipment-03.md) | Five backpacks approved. The shop has 18 items. Facho and Volta stay in reserve. | [Gallery](../Assets/Equipment/Revision-03/index.html#mareta) · [CSV inventory](../Assets/Equipment/Revision-03/inventory.csv) · [Original kit](../Assets/Equipment/Revision-03/kit.zip) |

**In the game** · [Map](Economy/Map.png) · [Tide House facade](Economy/Facade.png) · [Shop](Economy/Shop.png) · [Cargo](Economy/Cargo.png) · [Receipt](Economy/Receipt.png)

**Old backpacks, removed on 19 December 2026** · [Bica](Economy/Bica.png) · [Vazante](Economy/Ebb.png) · [Giro](Economy/Spin.png) · [Mareta](Economy/Ripple.png) · [Calafate](Economy/Caulker.png)

The [player guide](Economy/Guide.md) and the [delivery archive](History/Economy-2026-12-12.zip) record the version of 12 December 2026. The [Unreal importer](../Tools/import_equipment.py) reads the revision 03 kit stored in this project.

## Open question

How many successful extractions should each upgrade require? The first Bica costs the equivalent of one bank bag. To assess the jump to the Vazante, it is worth measuring how many visits it takes to gather 5 000 credits after paying for the consumables, also counting the visits in which the loot was lost. The current prices stay until we review those results.

<a id="persistência-e-ensaios"></a>
## Persistence and trials

Each visit reads the local vault profile once. The server validates the counter, the profile, the prices, the capacity, the application of the items and the time spent at the wharf. The base saves the statement received through the owner's channel and refuses to replace a file that changed in another window. The format accepts the original vault with four fields. Purchases add ownership, backpack, vest, cargo and reserve. The initial account depends on the local file. A public economy still requires authentication and storage outside the player's PC.

Historical record of the tests in Unreal 5.9 DebugGame. The commands below are archived. They use disposable profiles, controlled positioning and game commands. The fall is induced on the test server.

```powershell
Tests/check.ps1
python -B Tests/economy_solo.py --capture output/economia/solo
python -B Tests/economy.py --port 18842 --capture output/economia/rede
python -B Tests/backpacks.py --port 18843 --capture output/economia/modelos
python -B Tests/open_bay.py --port 18844
python -B Tests/plates_network.py --port 18845
```

The plate trial uses three machines: server, thief and a second player who watches. It buys and applies plates at the four Kevlar levels, switches camera with **Z** in the middle of each gesture and interrupts the application with damage to health, damage to protection and elimination. It confirms on both screens the Bastilha in the hand, the entry into the vest, the Capsule bar and that the plate is kept. With `--capture output/<pasta>` it saves both views. `Tests/plate_interrupt.py --consumables` repeats the interruption solo and `Tests/PlatePose.ps1` checks the poses. The two blue strips face outwards. The owner sees the tape with X stitching.

<a id="economia-prevista"></a>
## Planned economy

**Specification of 19 December 2026, pending integration.** The following values apply to the [new journey](OpenBay.md#percurso-previsto). The initial prices and the balance hypotheses follow the [journey plan](Future/Prompt-Lobby-Shop-BlackMarket.md#pontos-assumidos).

### The first purchase

A new profile receives **10 000 credits once** and an empty red pouch. You start with no weapons, utilities or consumables. Talk to Ksum Nole at Southgate to receive the free Tartan Mulligan and open the legal shop. A green PX9-S and a stack of ammunition of the right calibre leave you with **8 300 credits**. Confirm the space before buying. If the balance or the space is insufficient, you keep the money and the cargo.

Without a house, you only have what you carry. On the world map, confirm the purchase of the house for **100 000 credits**. The price is only charged once. You then have 60 storage cells in two grids of 30 and access to the black market through the computer. You can send purchases to storage or take them with you.

### Selling in the new journey

In Bahia there are no shops to buy from. As a criminal, use **E** at the fabric shop or the jewellery store. The server only hands over what fits. The first crime makes you wanted. The mask by itself does not raise the alert.

| Source | Cargo | Slots | Sale at the wharf |
| --- | --- | ---: | ---: |
| Fabric Shop | Silk | 1 | 450 cr |
| Jewelry Store | Watch | 2 | 950 cr |

Stay two seconds on foot in the sales area of the wharf. One silk and one watch yield 1 400 credits. Even empty-handed, you leave through the wharf and choose the destination on the world map. The other source of income is [police duty](OpenBay.md#serviço-policial).

#### Container draw

This proposal for a generic draw does not apply to the 37 heist sites. Each one uses the table for its level.

When it creates a scenery container, the server makes up to 16 attempts. These provisional values from `ShadyportFieldGrid::LootRarity` apply to each attempt. The frequency observed in the items picked up also depends on the space.

| Rarity | Cases in 10 000 | Probability |
| --- | ---: | ---: |
| Green | 7 500 | 75% |
| Blue | 1 900 | 19% |
| Purple | 550 | 5.5% |
| Red | 45 | 0.45% |
| Gold | 5 | 0.05% |

Once the rarity is chosen, all the types of that colour that fit have the same probability. If none fits, the attempt ends without an item. The draw includes the catalogue items from Bica to Syringe, silk, watch and the red pouch, the only red piece. Weapons, ammunition, utilities and the purple and gold pouches are left out.

### Catalogue of the two shops

The legal shop sells green and blue weapons, backpacks and vests. The black market sells the purple, red and gold ones. Grey becomes green, including in data received with rarity zero. The change does not alter the damage.

| Weapon · credits | Green | Blue | Purple | Red | Gold |
| --- | ---: | ---: | ---: | ---: | ---: |
| PX9-S | 1 500 | 3 000 | 6 000 | 12 000 | 24 000 |
| Desert Hawk | 2 000 | 4 000 | 8 000 | 16 000 | 32 000 |
| MX7, VX-9 | 3 500 | 7 000 | 14 000 | 28 000 | 56 000 |
| R-880, GR-12 | 4 000 | 8 000 | 16 000 | 32 000 | 64 000 |
| MK4-A, KA-47 | — | — | 18 000 | 36 000 | 72 000 |
| AWX | — | — | — | 50 000 | 100 000 |

The table reserves prices for the Desert Hawk. The shop can only offer it when it exists in `Shipyard::Designs`.

| Item · credits | Legal shop | Black market |
| --- | ---: | ---: |
| Ammunition, full stack | 200 | — |
| Fonte / Conserva / Escuta | 50 / 125 / 2 700 | — |
| Armor plate | 180 | 126 |
| Medic kit (Posto) | 350 | 245 |
| Repair kit (Estiva, blue) | 750 | 525 |
| Cocaine / syringe / Norteiro | — | 180 / 25 000 / 12 000 |
| Grenade or other utility, per unit | — | 1 500 |
| Gold pouch | — | 25 000 |

The 30% discount on the four items common to both shops is calculated on the [legal price](../Source/Shadyport/Gameplay/ShadyportTradeRules.h). The calculation in whole credits discards the fraction. The black market has a fixed catalogue.

| Rarity | Backpack · identifier and price | Vest and price |
| --- | --- | --- |
| Green | Bica 1 200 · Vazante 5 000 | Kevlar 7 500 |
| Blue | Giro 9 000 | Kevlar 10 000 |
| Purple | Mareta 15 000 | Kevlar 15 000 |
| Gold | Calafate 40 000 | Kevlar 40 000 |

The backpacks use the [Duffel bag](../Assets/Equipment/Backpacks/Duffel/README.md). The Bica identifier of the backpack is independent of the free car.

### Protected pouch

The equipped pouch and its contents stay with you even in case of death or arrest. The server checks the slots, the basics and the points when moving, merging stacks or changing pouch. A refused swap leaves everything in place.

| Pouch | Total slots | Maximum basics | Points | Example beyond the basics |
| --- | ---: | ---: | ---: | --- |
| Purple, out of the loot | 2 | 2 | 0 | Nothing |
| Initial red | 4 | 2 | 2 | Two blues or one purple |
| Gold | 6 | 2 | 4 | Four blues, two purples, one purple and two blues or one gold |

- **Green** takes one of the two basics slots. It accepts plates, pills, Fonte, Conserva and ammunition of any calibre. Free points do not allow a third basic.
- **Blue** costs one point per medic or repair kit. Each kit takes one cell in the pouch and two in the backpack.
- **Purple** costs two points per stack of cocaine. **Red** would cost three, but there are no red consumables yet. **Gold** costs four for the syringe.
- Each stack counts once. Up to five plates or boxes of pills, three kits of the same type or ten doses of cocaine fit per stack. Money, silk, other loot, weapons, utilities, Escuta and Norteiro are left out.

Use consumables from the quick bar, reload or use the syringe when knocked directly from the pouch. Reloading spends ammunition of the right calibre in every mode, including the TestZone.

<a id="fim-da-visita"></a>
### End of the visit

| Situation | Result |
| --- | --- |
| Wharf | You sell the loot and take the rest of the cargo to the world map. |
| Death | You lose the cargo and the equipment, even what you bought. Others can pick up the items in the box only once. Being knocked does not cause a loss yet. |
| Leaving or closing the game in Bahia | The losses of death apply. You return to the house or, without a house, to the lobby. |
| Arrest | You keep the pouch, the legal consumables that fit and the green or blue backpack and vest. Without a backpack, you only have the pockets for those consumables. The police seize weapons of any colour, ammunition outside the pouch, utilities, loot and items exclusive to the black market. |
| Connection failure with the game open | You recover the state from entry. |

The account balance, the house, the storage and the equipped pouch with its contents are protected. Banknotes picked up in the city stay at risk until the sale.

### New profile and trials

The versioned local profile stores balance, reputation, unpaid duty time, house ownership, arrival seen, inventory, equipment, shortcuts, pouch and storage with quantities, rarities and positions. The file replacement is atomic. The old profile is discarded without migration. A damaged file gives rise to a new profile. Settings, keys, crosshair and guild are preserved.

Before travelling, the Bahia visit mark is saved. The server decides the result and the client saves it and clears the mark. Finding it at the next launch means the visit was abandoned. The TestZone and the Alpha-Tester rooms do not save to the profile.

In Development, test one purchase without balance and another without space, confirm the balance after a sale and restart after buying into storage. With two clients, check the death box, the protection of the pouch and the absence of duplicates after restarting. Also compare arrest, closing the game and loss of connection. These are verification criteria, with no implicit approval.
