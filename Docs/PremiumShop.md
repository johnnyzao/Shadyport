# Shadyport · Premium store and Shady Credits

**Approved specification · v1.0** · [Architecture and operations](PremiumShop/Architecture.md) · [Implementation and tests](PremiumShop/Delivery.md)

The commercial plan and proposal 1, **Tide**, are approved. The initial implementation in Unreal uses simulated credits only. Opening sales requires its own validation.

## What the player buys

The Alpha starts free. The [Bahia game](Economy.md) money still pays for weapons, ammunition, protection, capacity, consumables and progression. Shady Credits (SC) pay for appearance and the pass. The currency is virtual and does not need a 3D mesh. The account keeps ownership of the cosmetics after death, arrest, reinstallation and removal from the catalogue.

There is no exchange between the economies, withdrawal of SC, resale, direct balance transfer or paid random boxes. Access to functional equipment, loot protection, faster progression, more space or any other competitive advantage is not sold. The price and rarity of the appearance never change the weapon.

Steam is the first platform. The move to a paid game is still under evaluation. According to the [Steam pricing rules](https://partner.steamgames.com/doc/store/pricing?language=english), anyone who already has the free licence of the main game keeps access. A separate [Steam Playtest](https://partner.steamgames.com/doc/features/playtest) is recommended for the free tests. Before selling, confirm AppID, account continuity and licences. Do not sell access to the Playtest or advertise the future game as an exclusive benefit without that confirmation.

## Wallet and prices

Reference of 100 SC per euro. The tier names are working names. The sale price in each currency depends on the platform. The store shows the reference money equivalent, the available balance, the final price confirmed by the platform and any leftover SC.

| Pack | Price | Base | Bonus | Delivery |
|---|---:|---:|---:|---:|
| Mini | 1.99 € | 200 | 0 | 200 SC |
| Small | 4.99 € | 500 | 0 | 500 SC |
| Medium | 9.99 € | 1 000 | 5% | 1 050 SC |
| Large | 19.99 € | 2 000 | 10% | 2 200 SC |
| Extra Large | 49.99 € | 5 000 | 15% | 5 750 SC |
| Ultimate | 99.99 € | 10 000 | 20% | 12 000 SC |

The exact top-up covers only the shortfall, with no bonus, if the currency and the platform allow it. Otherwise, present the smallest sufficient pack, the cost and the final balance. Purchased credits never expire.

| Item | Price in SC |
|---|---:|
| Sticker / charm | 100 / 200 |
| Simple / rare / epic / legendary weapon skin | 300 / 500 / 800 / 1 200 |
| Clothing piece / full outfit | 300–500 / 1 000 |
| Emote | 300 |
| Vehicle customisation | 800–1 500 |
| Themed bundle | 2 000 |
| Premium pass | 1 000 |

The permanent catalogue allows featured items, events and promotions. Prevent duplicates. In sets, show the components already owned and discount the respective proportional part. The server stores the split of the price per component and the rounding in whole SC. If the player already owns everything, open the Collection.

### Season, membership and founders

| Offer | Price | Content and commitment |
|---|---|---|
| Free pass | 0 SC | 12 rewards, including one skin and 100 SC |
| Premium pass | 1 000 SC | 50 additional rewards, including six skins and 600 additional SC |
| Shady Club | 9.99 € per month | 1 000 SC, one skin, one accessory, badge while active and seniority rewards. Pass separate |
| Founder's Pack | 19.99 € once per account | 1 500 SC, outfit, weapon skin, cosmetic number plate and badge. Availability limited to the commercial Alpha |

Each season lasts three months and has 50 shared levels. Playing advances both tracks. Buying late gives access to the premium rewards already earned. Grant each reward only once. The 700 SC total includes the 100 free ones. For the first version, automatically deliver at closing the rewards earned on eligible tracks. The pilot tests ten levels.

The Club starts with 30 days of manual membership if [automatic renewal](https://partner.steamgames.com/doc/store/pricing/subscriptions?l=english) is still to be validated. Clearly show the type and the end or renewal date before charging. Cancelling keeps the cosmetics and credits received. Require monthly production capacity before opening sales.

### Issuing and control

Record purchase, bonus, pass, Club, events, compensation and tests separately. The account sees the total and the composition. Initially only the directly paid base funds gifts. When gifting, show the eligible balance. The remaining lots allow personal purchases. Test lots only exist outside production.

Limit free rewards per account and event with a unique record. Measure issuing, consumption, accumulated balances, origin of SC payments, pass renewals and possible replacement of packs by the Club. If free issuing displaces purchases, adjust future campaigns while preserving existing balances.

## Experience on PC

Follow [Drum](Identity/Menu.md), [Container](Identity/Typography.md), [Salt & Cobalt](Identity/Salt-Cobalt-Palette.md) and [Haze](Identity/HUD.md). Shadyport title on its own. Reuse the approved menu sounds. English as the main language and optional European Portuguese, including failure messages. Guarantee mouse, keyboard, visible focus and return to the previous selection.

| Destination | Access |
|---|---|
| Main menu, lobby and house | Store, Collection, balance and + button |
| Wardrobe | Collection and contextual link to the store |
| Bahia | No store, advertising or SC on the HUD |
| Private trial TestZone | Return to the item with no commercial balance on the HUD |

While the lobby and the house await integration, use the menu and the available base. The Collection does not depend on buying a house.

**Navigation.** Featured, characters, weapons, vehicles, equipment, house, emotes, sets, pass, Shady Club and Shady Credits. Provide search, filters, price, description, compatibility and states for purchase, promotion, ownership, equipped, unavailable and incompatible.

### Reference walkthrough

1. Open the product, rotate, zoom in and compare with the equipped look. When applicable, try it in the private TestZone and return to the same product. Discard temporary state, with no loot, progression or ownership.
2. With 850 SC for a 1 200 SC skin, show the missing 350 SC. Offer 350 for 3.50 € when possible or 500 for 4.99 €, all the packs and cancellation.
3. Return to the item after topping up. The purchase is still to be confirmed. Show current balance, debit and final balance of 0 or 150 SC, depending on the route.
4. Hold the confirmation for one second. Releasing earlier cancels. If the price changes, renew the offer and ask for a new confirmation. A pending operation blocks accidental repeats.
5. After confirmation from the service, present receipt, balance, Equip now, View in the collection and Keep shopping. The animation never determines the delivery. On a connection failure, recover the order before allowing a repeat.
6. In the history, present ID, date and time, product or origin, amount, currency, change, final balance and state. For real money, include a reference to the platform receipt.

### Collection and competitive integrity

- Store up to 20 free sets per profession. Create, edit, duplicate, delete, name, mark favourites and allow optional random rotation before entering a game. Restore the last look of each profile.
- Common clothing, accessories, emotes and skins are shared when compatible. Reserve the police uniform and badge for the police, the heist mask for the thief and civilian professional uniforms for the civilian. The profile rules prevail.
- Appearance takes no inventory space. Owning a skin allows it to be used on the compatible equipment the player obtains. It does not grant the equipment.
- Apply the personal choice to the prepared equipment. A looted weapon keeps the appearance of its previous owner only during the match. On returning, use an owned appearance or the default. Apply the rule to other compatible equipment and vehicles.
- Reject cosmetics that affect collisions, hitboxes, functional dimensions, identification, equipment visibility, competitive camouflage, animations, relevant sounds, field of view, recoil or accuracy. Preserve the [camera](Identity/Camera.md) and the [crosshair](Identity/Crosshair.md).

### Refunds and gifts

**Voluntary refund.** Three per year, up to seven days after the eligible purchase. Remove the entitlement, undo the active selection and restore the SC by origin. Exclude delivered gifts, consumed benefits and passes with claimed rewards from the automatic route. Send exceptions to support. Distinguish this policy from cash refunds and preserve the applicable legal rights. Set the annual count and the handling of sets before opening sales.

**Gifts.** Give eligible cosmetics or sets, with an optional message, after 72 hours of verifiable friendship. Initial maximum of five per day. Check on the server the origin of the SC, the limits, the recipient's ownership and the eligibility at the moment of delivery. Block duplicates. If the length of the friendship cannot be proven, keep gifting unavailable. No direct gift of balance.

## Financial reading

To simulate sales in mainland Portugal, divide the price with VAT by 1.23 and multiply by 0.70. These are assumptions of 23% VAT and 30% commission. Confirm territory, contract and adjustments in the [platform report](https://partner.steamgames.com/doc/finance/taxfaq). Do not confuse the result with personal profit. Refunds, withholdings, production, infrastructure and taxes on profits still count.

| Price paid | 1.99 € | 4.99 € | 9.99 € | 19.99 € | 49.99 € | 99.99 € |
|---|---:|---:|---:|---:|---:|---:|
| After VAT and commission, estimate | 1.13 € | 2.84 € | 5.69 € | 11.38 € | 28.45 € | 56.90 € |

Simulation per 10 000 monthly players. The average spend refers to packs only. The Club is counted separately. A purchase in SC never counts again as a cash sale.

| Scenario | Buy packs | Average | Join the Club | Revenue | After VAT and commission |
|---|---:|---:|---:|---:|---:|
| Conservative | 2% | 10 € | 0.5% | 2 499.50 € | 1 422.48 € |
| Intermediate | 5% | 15 € | 2% | 9 498 € | 5 405.37 € |
| Optimistic | 8% | 20 € | 4% | 19 996 € | 11 379.84 € |

Treat the rates as assumptions until real data exists. For fixed spending decisions, start from the conservative scenario. See the [costs and opening criteria](PremiumShop/Delivery.md).
