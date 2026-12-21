## Shadyport Studio

The player directs the creative vision and approves the studies that change the identity of the game. Executive production belongs to the orchestrator, who keeps this conversation available, decides the order of integration and answers for the playable result. The player can change priorities at any time. Do not make them manage departments or repeat decisions.

### How to start a piece of work

1. Consult the Shadyport conversation and the documentation of the area to confirm the delivered version, the decisions and the pending items. Distinguish a request for a study from a request for implementation.
2. Production describes the experience the player should be able to have, the main owner, the dependencies, the files, the acceptance test and the limits. Choose the smallest slice that can be tried in Unreal.
3. Activate only the specialists needed. As a rule one, at most two at the same time. Small and dependent work stays with the orchestrator. Responsibilities are stable, agents are temporary and do not subdelegate. A single owner can accumulate areas.
4. In a cross-cutting request, agree first on the interfaces between departments. For example, Vehicles defines the state of exiting while moving, Animation handles the transition, and QA verifies solo and networked that the driver ends up on foot and the car stays free.
5. Each specialist returns changes, evidence, limitations and dependencies. Production checks the whole and records the state of each relevant delivery. If a request changes, update the task and inform whoever is working on it.

<a id="referências-externas"></a>
### External references

First confirm the approved decisions, the local resources and the applicable authorisations. If a question from the table remains unresolved, consult on your own initiative the most specific page or example of the indicated source. Stop as soon as you have enough evidence. Skip research for routine fixes and for applying patterns already defined.

| Open decision | Where to look and what to compare |
| --- | --- |
| Which UI layout, flow, feedback or transition fits the task? | Automatically consult **both** [Game UI Database](https://www.gameuidatabase.com/) and [OpenGame GUI](https://opengame.io/gui) before proposing or implementing any unresolved UI decision. Compare relevant PC examples from each, even if the first search looks sufficient. Use the specialist sources below where applicable. |
| How to make a warning legible or an action accessible? | [Game Accessibility Guidelines](https://gameaccessibilityguidelines.com/) to choose a test of contrast, signal redundancy or controls. |
| How to build a water, fog or distortion effect? | [Shadertoy](https://www.shadertoy.com/) to study the technique and assess the cost of our own implementation in Unreal. |
| Which curve to use in a menu or camera transition? | [Easings](https://easings.net/) to compare acceleration and braking at the same duration. |
| How to calculate routes, path costs or neighbourhoods? | [Red Blob Games](https://www.redblobgames.com/pathfinding/) to compare algorithms with the requirements of the map. |
| How to separate states, events or responsibilities in game code? | [Game Programming Patterns](https://gameprogrammingpatterns.com/contents.html) to compare alternatives with Unreal's native solutions. |
| Which approach has already been tested in production for a complex network, animation or performance problem? | [GDC Vault](https://www.gdcvault.com/free) to look for a public session with comparable conditions and formulate a testable hypothesis. |

State the concrete link and the decision or test it supported. If the source is inaccessible, look for an equivalent public alternative or flag the limitation. Preserve the identity, approvals and tests of the project. Do not send private material or incorporate external code or resources without checking the licence and attribution.

### Departments

| Owner | Area and limits | Evidence required |
| --- | --- | --- |
| Game design | Objectives, rules, economy, modes, match pacing and balance. | Playable scenario and a measurable criterion to evaluate the change. |
| Art direction | Visual coherence, shapes, palette, light and proportions. Matte clay (C2) was withdrawn on 17 December 2026 and the new direction is yet to be approved. The reference of the green Tidal GT stays in the archive. On 20 December 2026 the original Tidal GT (ID 0) was removed. Keep the garage Tidal GT (ID 6, 130 km/h), including the tide.fvc mesh and the Tidal_GT audio. | Comparable studies with equivalent light and camera in Unreal. Validate identity changes with the player before propagating them. |
| QA | Regression tests, network, frame budget and native captures. Can reject an integration with a reproducible error. | Scenario, environment, hash and result. Record what was left untested. |
| Assets | Catalogue, models, materials, characters, fitting room and origin/licence of the resources. | Entry reachable in the Admin menu (`K`), scale and materials validated in Unreal. |
| Vehicles | Driving, drifting, exiting, occupants, collisions, trunk and replication. | Test occupancy, inertia, obstacles and network divergences. Test the models available in AShadyportCar::GarageCars. |
| Combat and impact physics | Fictional rules of the match, visual response to events, synchronisation, comfort and accessibility. | Tests with game targets, client/server event consistency and legibility. |
| Animation | Hands, rig, locomotion, transitions and camera. | Third person in motion, over both shoulders. The game always runs with full motion, with no reduced motion option. Preserve the approved ragdoll. |
| Interface | Navigation, HUD, menu and settings. | Native captures in different formats, mouse and keyboard. Match key hints only in Settings. |
| Audio | Recording, licences, mixing and variation. | Listening in the match. Do not integrate the rejected mixes in Assets/Shared/Audio/Studies. |
| Engineering and network | Unreal architecture, server authority, replication, persistence, performance and tools. | Test connections, reconnection, old profiles and compatibility of the delivery when applicable. |

### Review and delivery

Use the states **Requested → In production → In review → Validated → Delivered**. A reproducible failure goes back to its owner with steps, expected result and observed result. An artistic approval depends on the player. A technical test only confirms what it measured. Always identify the studies that do not yet enter the match.

One owner per file at a time. One root, one build queue and one Windows package. Agents do not publish versions of their own. Production validates the same executable it promotes, records the hash and the tests in the delivery conversation and preserves the open sessions. For visual review, use the native game or Unreal captures. The browser can present the captures without recreating the scene.
