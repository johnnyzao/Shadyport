# Premium store · Implementation and validation

[Commercial specification](../PremiumShop.md) · [Architecture and operations](Architecture.md)

**Approved MVP** — phases 0 to 2 in Unreal Development, with simulated money only and without contracting hosting. The browser preview serves to choose the interface. Completing each phase requires evidence in the integrated version of the project.

## Tide · development version

Proposal 1 was chosen. Open the store from the menu or with F6. In the local base, K → Economy gives access to the test operations. A new profile receives 850 SC. To test the complete flow, choose Solstice for 1 200 SC, top up the missing 350 SC, confirm the purchase separately and equip the finish. The top-up alone does not deliver the skin. The Bahia money stays intact.

The [local](../../Source/Shadyport/Commerce/ShadyportLocalCommerce.cpp) provider stores the data in `Saved/CommerceSimulation`. The reset in K requires repeating the action within four seconds. The [sets](../../Source/Shadyport/Commerce/ShadyportSCOutfits.cpp) are kept separate by profession. The [viewer](../../Source/Shadyport/UI/ShadyportSCView.cpp) applies colour to the material of the existing model. The trial option uses the private TestZone and Esc returns to the store.

**Current coverage.** Six weapon finishes, SC packs, history, favourites, sets and simulations of the pass, Club, founder and a gift to a test recipient. No charges or real renewal. Ownership is local. There is no account recovery after reinstallation, synchronisation with other players or visual transfer in looting. The other 22 items of the pilot catalogue, the art production of the rewards and the network and performance validation are missing. The phases below still describe the complete goal.

**Reproducing in the root** with the Development module up to date and isolated profiles in `output/commerce-*`.

```powershell
python Tests/languages.py
python Tools/RunTest.py -n 1 -- Tests/commerce.py
python Tools/RunTest.py -n 1 -- Tests/commerce.py --render --size 1366x768
python Tools/RunTest.py -n 1 -- Tests/commerce.py --render --size 1920x1080
```

The visual test invokes widget actions and sends keys to the controller. The confirmation is called directly, so the test does not measure how long the button is held.

## 0 · Technical base

Inventory the real state of the root and the access points available in the menu, base, lobby and house. Identify the stable IDs of each cosmetic and the compatible equipment. Define the service contract with errors, pending state and recovery before the first page. Record a performance reference and a controlled copy of the test profile. Keep the [Bahia economy](../Economy.md) and [trade rules](../../Source/Shadyport/Gameplay/ShadyportTradeRules.h) out of the scope of changes.

**Exit.** Separate identifiers, dependencies and simulation profile. Define the combinations of models, vehicles and professions to validate and inventory what is missing.

## 1 · Wallet and local simulation

The following paths are relative to `Source/Shadyport/`. They are proposed names for the implementation and can be consolidated when responsibilities are shared.

| New component | Responsibility |
|---|---|
| Commerce/ShadyportCommerceTypes.h, ShadyportCommerceProvider.h | IDs, contracts and responses |
| Commerce/ShadyportCommerceSubsystem, ShadyportLocalCommerce | Coordination and simulated provider |
| Commerce/ShadyportWallet, ShadyportTransactions | Lots, orders, receipts and refunds |
| Commerce/ShadyportCatalog, ShadyportEntitlements | Offers and entitlements |
| Commerce/ShadyportCommerceSave | Isolated and versioned test profile |

Integrate the Economy section in [ShadyportAdminMenu.cpp](../../Source/Shadyport/UI/ShadyportAdminMenu.cpp) and [its header](../../Source/Shadyport/UI/ShadyportAdminMenu.h). Allow adding, setting and clearing test SC, unlocking one cosmetic or all of them, simulating pass and Club, purchase, refund, failure and pending state, viewing transactions and resetting the test account. The reset does not touch the game inventory. Review [module dependencies](../../Source/Shadyport/Shadyport.Build.cs) only if necessary.

**Exit.** Granting 10 000 SC and spending 800 leaves 9 200. Repeating the order keeps the balance. Insufficient balance, failure and duplicates do not change ownership. Restarting keeps the test state. Resetting only deletes the selected simulated profile. Check the deadlines, the refund limit and the origin of the lots.

## 2 · Playable store and pilot content

1. **Navigation and purchases.** Integrate [menu](../../Source/Shadyport/UI/ShadyportMenu.h), [HUD](../../Source/Shadyport/UI/ShadyportHUD.cpp), [Drum](../../Source/Shadyport/UI/ShadyportDrumMenu.h) and [cards and navigation](../../Source/Shadyport/UI/ShadyportStore.h). Create in UI the pages ShadyportPremiumStore, ShadyportCreditPage, ShadyportPurchaseDialog and ShadyportPurchaseHistory.
2. **Inspection and trial.** Reuse [Studio](../../Source/Shadyport/UI/ShadyportStudio.h) and [Wardrobe](../../Source/Shadyport/UI/ShadyportGalleryUI.cpp). Create Commerce/ShadyportTrial for the private TestZone session. Keep selection, position and filters on return.
3. **Collection.** UI/ShadyportCollection, Commerce/ShadyportCosmetics and ShadyportLoadouts apply preferences, profiles, favourites, equipment and loot rules. No local selection can grant an entitlement.
4. **Simulated benefits.** UI/ShadyportSeasonPass, UI/ShadyportClub and Commerce/ShadyportRewards. Include ten trial levels, membership, founders, gifts between test profiles and history.
5. **Languages and registration.** Add the translations in [ShadyportPortuguese.inl](../../Source/Shadyport/Core/ShadyportPortuguese.inl). Check in K all the applicable new items, including spawning and equipping. Store the originals in Assets by family and distinguish temporary content from approved content.

| Pilot catalogue | Quantity |
|---|---:|
| Weapon skins | 6 |
| Clothing pieces | 6 |
| Full outfits | 2 |
| Vehicle skins | 3 |
| Backpack skins | 2 |
| Emotes | 3 |
| Profile accessories | 4 |
| Bundles | 2 |
| **Total** | **28** |

The six packs, pass, Club and Founder's Pack are additional offers. Functional validation can start with the installed resources. Do not close the art production with provisional references. Follow the project approvals for art, sound and animation.

**Exit.** Complete the purchase walkthrough and the collection, TestZone, network, language, regression and performance checks described below. The MVP ends here.

## 3 · Backend and administration

Start in a local environment. Plan Services/Commerce for the modular service, Services/Database/Migrations for PostgreSQL and Services/Admin for the web panel. Confirm the location before integrating.

Order of dependency — identities and migrations, wallet, catalogue, orders, entitlements, remote client, panel with permissions and auditing, campaigns, support, reconciliation, risk, reports and recovery. Apply the [commercial contract](Architecture.md).

**Exit.** Recover purchases on a clean installation. Reject arbitrary prices, requests between accounts and unauthorised operations. Test two sessions with balance for one purchase, partial resumption of compensations and isolated restoration of a backup. Demonstrate the emergency switches without interrupting Bahia.

## 4 · Steam integration in sandbox

Validate authentication, automatic account, market, currency, payments, authorisation and reconciliation in the [Steam test environment](https://partner.steamgames.com/doc/features/microtransactions/implementation). Confirm support for the exact amount, monthly membership and distribution of the founder pack. The project does not assume that these contracts are already available.

**Exit.** Test refused authorisation, timeout, crash after charging, restart before delivering, repeated response, late settlement, refund and dispute. Check that the sandbox does not charge money or deliver entitlements in production.

## 5 · Progressive commercial opening

Internal Alpha with a fictitious wallet → closed Alpha with test accounts → Founder's Pack → packs and cosmetics → full season → Shady Club. Assess stability, demand and production capacity before each activation. Dynamic asset distribution, a creator programme, other platforms, advanced forecasting and intelligent support automation stay out of the MVP.

**Before charging**, confirm distribution and licences, identity, segregation, reconciliation, refunds and disputes, persistence after reinstallation, final catalogue, competitive fairness, MFA and permissions, backup recovery and remote suspension. Review terms, taxation, data and consumer protection. Require express authorisation to sell. No commit or test authorises a launch.

## Planning budget

| Component | Local | Online Alpha, USD/month | Initial production, USD/month |
|---|---:|---:|---:|
| Commerce service | 0 | 7–25 | 25–85 |
| PostgreSQL | 0 | 19–55 | 55–100 |
| Hosting plan | 0 | 25 | 25 |
| Panel | 0 | 0–7 | 7–25 |
| Additional storage and backups | 0 | 5–15 | 15–50 |
| Monitoring and email | 0 | 0–20 | 20–60 |
| **Total** | **0** | **56–147** | **147–345** |

Briefing estimates based on [Render](https://render.com/pricing). Review prices, taxes, exchange rate, traffic and availability before contracting. They exclude Bahia servers, team, art production, paid tools and accounting. The hosting ceiling authorised in the MVP is 0 €.

## Comparison of the five proposals

**Hypothesis.** On finding an item above the balance, the player understands the difference between topping up and buying, chooses knowing how much will be left and returns to the item without losing the selection. The hypothesis fails if they think the top-up already bought it, do not find the final cost or get lost on the way back.

In desktop Chrome compare Tide, Salt, Arsenal, Lookout and Mosaic at the same resolution, with the same item and balance. Switch with 1–5. Use ←/→ to go through the selection, Inspection to compare the finish with the original, Esc to go back and Reset to start again. Compare first the location of the price and the action, then the return to the selection and the access to the Collection.

Rehearse the 1 200 SC Solstice skin twice with 850 SC to start. First top up 350, then repeat with 500 after resetting. Cancel a short confirmation, complete it by holding for one second and check both transactions. The final balances should be 0 and 150 SC. The simulation uses 2D illustrations and in-memory data. The 3D trial and persistence belong to Unreal.

## Acceptance matrix

| Area | Evidence required before calling it integrated |
|---|---|
| Wallet and purchases | Exact balances, insufficient balance, cancellation, price change, partial failure, duplicates, restart and history |
| Collection | 20 sets per profession, limit, profile switch, favourites, restrictions and rotation without losing choices |
| Gifts | Limits of 72 hours and five per day, eligible balance, concurrent purchase by the recipient and gift without duplication |
| Refunds | Boundaries of seven days and three per year, restoration of the lots, active equipment, bundles and exceptions |
| Seasons and Club | Late purchase, end of season, repeated claim, 700 SC in rewards over the full track, renewal, expiry and cancellation |
| TestZone and network | Two clients, appearance of looted equipment, return without undue entitlement, isolated trial with no rewards |
| Interface | PC, mouse, keyboard, return and focus, EN and PT-PT, long texts, empty, unavailable, pending and recovery |
| Integrity | Bahia money, inventory, existing shops, crosshair and camera preserved. No SC in the match |
| Performance and animations | A/B after warm-up, equivalent conditions, FPS, frame times and memory. Apply the project's protocol for anatomy, grips, profiles, shoulders and network to new actions |
| Operations | Minimum permissions, auditing, reconciliation, resumable bulk operations, incidents and verified restoration |

Plan reusable tests in Tests/commerce_wallet.cpp, commerce_transactions.cpp, commerce_catalog.cpp, commerce_refunds.cpp, commerce_loadouts.cpp, commerce_rewards.cpp, Commerce.ps1 and commerce_multiplayer.py. Run [languages](../../Tests/languages.py) on changes to the game. Use Development, queues and limits from the root as in [AGENTS.md](../../AGENTS.md), with results per run in output/. Record coverage, failures and gaps. Browser tests do not approve the engine.
