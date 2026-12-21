# Premium store · Architecture and operations

[Commercial specification](../PremiumShop.md) · [Phases and validation](Delivery.md)

## Responsibilities and environments

The Unreal Engine 5.9 client presents the store, collects intents and shows the confirmed response. A C++ commerce subsystem consumes the same contract through a simulated local provider or over HTTPS and JSON. The Shadyport account is created automatically after the backend validates the Steam identity. Separating the account ID from the external identities allows other platforms to be linked in the future.

The modular commerce service in ASP.NET Core and C# manages the catalogue, wallet, entitlements, support and the Steam integration. PostgreSQL stores the history. The private Next.js and TypeScript panel uses the administrative API. The match servers check the right to use each look and the compatible profile, without receiving charging permissions.

| Environment | Authority | Payments | K commerce tools |
|---|---|---|---|
| Local | Isolated simulated profile | Simulation | Available |
| Tests | Test backend and database | Steam sandbox | Only for authorised accounts |
| Production | Backend and managed PostgreSQL | Commercial platform | No issuing permissions |

Separate data, network origins, identities, orders and credentials. Never migrate test balance or ownership. A Development build or a local key does not authorise financial operations. Platform secrets stay on the server. If commerce is unavailable, suspend new purchases, distinguish no response from a zero balance and preserve the match. Use the default look when the authorisation is undetermined.

## Data and invariants

| Domain | Planned tables |
|---|---|
| Accounts and identities | `accounts`, `platform_identities` |
| Accounting | `wallets`, `wallet_entries`, `credit_lots` |
| Products and publication | `products`, `product_prices`, `catalog_releases`, `promotions` |
| Payments | `orders`, `payments`, `refunds` |
| Collection | `entitlements`, `loadouts`, `favorites`, `gifts` |
| Progression | `seasons`, `season_progress`, `reward_claims`, `memberships` |
| Operations | `support_tickets`, `risk_events`, `admin_audit_log` |

- Store whole SC and money in the minimum units of the currency, with the currency code. Store the catalogue version, price, discounts and distribution per component in the order.
- The balance can be reconciled with the entries. For each debit, keep the lots used. Never delete entries to correct the balance. Post compensating entries linked to the original.
- Guarantee uniqueness per platform, environment and payment identifier, per order delivery, per account/season/level/track reward and per monthly account/period benefit. Prevent duplicate active ownership.
- Serialise concurrent wallet spending. A mutation repeated with the same key and content returns the previous result. The same key with different content is a conflict. Associate keys with the account, operation and environment.
- Separate the cosmetic licence from the functional instance. The temporary appearance from loot or a trial never creates a permanent entitlement.

## Service contract v1

The authenticated session identifies the account. In write operations, the client sends identifiers, offer version and idempotency key. The server calculates price and eligibility. The response includes the operation ID, state, reason when applicable, version and confirmed balance when known. On a price conflict, return a new offer for explicit confirmation.

| Operation | Result and condition |
|---|---|
| GET /v1/catalog | Published catalogue, filtered by installed version, market and period |
| GET /v1/wallet | Confirmed balance, composition and share eligible for gifts |
| GET /v1/collection | Active entitlements, selection and compatibility |
| POST /v1/orders | Create an external payment order for the authorised product or shortfall |
| GET /v1/orders/{id} | Retrieve the state of one's own order and its receipt |
| POST /v1/purchases | Buy with SC according to the price version |
| POST /v1/gifts | Revalidate the recipient and deliver a gift only once |
| POST /v1/refunds | Validate the original operation, policy, deadline and origin of the lots |
| GET /v1/transactions | Paginated account history |
| PUT /v1/loadouts/{id} | Validate owner, profile, items, favourites and limits |
| GET /v1/seasons/current | Tracks, levels, progress and eligible rewards |
| POST /v1/rewards/claim | Single grant, also in end-of-season processing |
| GET /v1/membership | Membership, period and renewal type |
| POST /v1/support/tickets | Create a ticket linked to the operations of one's own account |

### Real money → SC or commercial product

1. Confirm identity, environment, availability, price and currency. Create a unique order in `Created`. For the Steam client, follow the [microtransactions guide](https://partner.steamgames.com/doc/features/microtransactions/implementation).
2. Start the operation through the API, store the reference and move to `AwaitingAuthorization`. Steam presents the authorisation. A confirmed refusal ends in `Cancelled`.
3. The client notice allows moving on to `Authorized` and `Finalizing`. Only the commerce service finalises the operation and confirms that account, product, amount and currency match the order.
4. Faced with an uncertain response, keep the operation pending. Use QueryTxn or GetReport to recover the state before a new attempt. A timeout by itself does not mean `Failed`. See [ISteamMicroTxn](https://partner.steamgames.com/doc/webapi/isteammicrotxn).
5. In `Paid`, deliver the lots and entitlements in a single local transaction with a receipt and the `Fulfilled` state. Recover paid but undelivered orders after a restart. A repeat returns the existing receipt.
6. Periodically reconcile settlement changes, refunds (`Refunded`) and disputes (`Disputed`). Store the read progress and deduplicate events. Trace derived benefits, including gifts and partial use.

### SC → cosmetic

Validate account, product, price, ownership, balance and restrictions. In a single PostgreSQL transaction, reserve the eligible lots, record the debit, grant entitlements, issue a receipt and update the wallet. A failure preserves the previous state. The interface queries the result before repeating. When the confirmation is cancelled early, no request is sent.

In a voluntary refund, validate the eligibility and carry out together the restoration of the original lots, revocation of the entitlement and update of the sets. When the external payment is reversed, first offset the traceable balance, review the eligible benefits and record the pending remainder. Avoid offsetting the same loss twice.

## Private panel and support

Require multi-factor authentication, session revocation, permissions checked on the server and a new identity confirmation for critical actions. Record actor, instant, reason, previous state, result and correlation ID. Allow auditable queries and corrections without direct editing of balances.

| Role | Scope |
|---|---|
| Owner | Global control, finances and permissions |
| Administrator | Commercial operations and accounts |
| Finance | Revenue, reconciliation and reports |
| Store Manager | Products, campaigns and scheduling |
| Support | Tickets and limited compensation |
| Moderator | Reports and behaviour sanctions, without amounts spent |
| Analyst | Aggregate statistics |
| Developer | Development and tests with no issuing in production |

**Players.** Search by name, SteamID or Shadyport ID. Limit the fields by role. Include creation, last access, state, balance by origin, purchases, collection, pass, membership, gifts, restrictions, tickets and interventions. Before a bulk operation show the affected accounts and the impact, require a reason and reinforced confirmation. Each account receives the compensation only once, even after a partial resumption.

**Catalogue.** Draft → Scheduled → Published → Withdrawn, with immediate suspension. Versions reference only known and installed assets. Validate EN/PT names, compatibility, prices, deadline, discounts, stacking, refunds and gifting. Keep historical versions and prices. Campaigns allow category, item, bundle, seasonal occasion, top-up bonus, code, welcome offer and community event. Show the estimated impact and limits before publishing. Refuse negative prices and accidental free items. Never fake discounts or scarcity.

**Support.** Give the player number, state, priority, history and response in the game. Before escalating missing credits, reconcile the order. Cover missing items, accidental purchases, refunds, Club, gifts, compromised account, suspension appeal and technical problems.

**Risk.** Do not deliver refused payments. Reassess suspicious gifts without automatically punishing the recipient. Faced with signs of a compromised account, restrict purchases and gifts. Assess repeated fraud and allow appeals. Restore benefits in false positives. Separate commercial, behavioural and competitive sanctions.

**Emergency.** Allow top-ups, SC purchases, gifts, automatic refunds, campaigns, products or the whole store to be switched off on the server. Keep the reconciliation of earlier charges and the continuity of matches.

## Reports and investment decisions

Dashboard with time filters, comparisons and Excel/CSV export subject to permissions. Separate revenue, VAT, commissions, adjustments, refunds, reconciled receipts, expenses, estimated operating result and SC consumption. Group by currency or convert with an identified rate and date. A manual renewal does not count towards automatic MRR.

Measure DAU, MAU, conversion, ARPU, ARPPU, D1/D7/D30 retention, cancellations, cost per player, purchases per product and balance issued by origin. The profitability simulator estimates the additional sales needed to recover the production of a collection, making costs, bonuses and free credits explicit. Review privacy, data retention, taxation, consumer rights and platform terms before production.
