# Preparation sheet

Record only what applies. Take durations and events from the logic of the action. If a decision that changes the result is missing, make it explicit before fixing it.

- **Action and completion** — what the player does, what the observer should understand and at what instant the game applies the effect.
- **Conditions** — initial and final pose, supports, direction, speed, hands free or occupied, visible equipment and compatible states.
- **Geometry** — visible body, driving rig, scale, axes, pivots, thickness of the surfaces and travel of the moving parts. Confirm that the capture shows the expected models.
- **Time** — source of the clock, duration, replicated events, interruption and resume windows. Distinguish the moment of the effect from the visual recovery.
- **Invariants** — which bones, physical behaviour, states, synchronised sounds and controls must stay intact.

Describe each phase with one line. Include early entries and exits when they exist.

| Interval | Movement and support | Target and owner | Event or change of possession | How to detect failure |
|---|---|---|---|---|
| Start and end on the clock of the action | What moves and what stays fixed | Surface, coordinate space and driving limb | State before and after | Reproducible measurement or observation |

For cyclic actions, also check the passage from the last frame to the first. For a new action with no previous version, measure the execution against the defined events and contacts and test regressions in the adjacent states.
