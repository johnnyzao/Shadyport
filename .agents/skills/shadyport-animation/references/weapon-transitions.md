# Weapon transitions

Consult the times, exceptions and tests in the [transition rule](../../../../Docs/Rules/Animation.md#transição-obrigatória-entre-a-arma-e-a-animação). Apply the entry and exit protocol without importing the central movement of another gesture.

Plot on the same clock the occupancy of each hand, the visibility and attachment of the weapon and the object, the phase of the gesture, the game effect and the applicable sound events.

- For consumables, check in the current code how `HasBeats`, `GestureBeat`, `HandProgress` and `ShotCancels` relate. Distinguish a shot that cancels the use from one that allows it to be resumed.
- Inspect the last instant with the weapon in the hand, the first with the object, the release, the move to the holster and the return to the carry. Look for a frame of double occupancy, suspension, disappearance or jump.
- Interrupt before, during and after the contact. Confirm the immediate return of the weapon on the shot, the new stow if there is a resume and the single application of the effect when due. Compare owner and observer in the same event.
