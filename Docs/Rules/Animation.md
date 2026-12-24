## Mandatory anatomy of the animations

- No pose, key or intermediate frame may exceed the human joint range. Angles are measured from the reference pose:

  | Joint | Range |
  | --- | --- |
  | Hip | flexion from -20° to 120°, abduction from -25° to 45°, rotation of ±40° |
  | Knee | 0° to 150° |
  | Ankle | flexion from -20° to 50°, lateral tilt of ±20° |
  | Shoulder | extension up to 60°. The clavicle follows the elevation and protraction of the arm (scapulohumeral rhythm) |
  | Elbow | 0° to 145° |
  | Wrist | flexion from -70° to 75°, deviation of ±25°, pronation-supination of ±95° |
  | Neck | tilt from -60° to 50°, rotation of ±75°, lateral tilt of ±40° |
  | Spine | tilt from -35° to 70°, rotation of ±40°, lateral tilt of ±35° |

- The twist of the arm and thigh is shared among the twist bones. The forearm and the shin never rotate on themselves beyond the limit. The feet and toes do not twist to compensate for the leg.
- No part of the body enters another part of the same body, another character or the floor. Validate collisions on the visible mesh, with the proportions of that body and not only those of the driving skeleton, including the hands, fingers, feet and the grips between two characters. The tolerance is 1.2 cm, which corresponds to skin contact.
- In a contact between two characters, only one chases the other. The other keeps a target of its own, so that the limbs do not pull each other in a circle.
- Check every action, frame by frame, before showing a preview or integrating into Unreal. The reference is the checker of the knockdown study (`anatomia.js` in `output/knock-anim-1217/preview/`, also in `Caido-Estudo01.zip`). To explore or demonstrate joint ranges, *blending*, IK or transitions interactively before integration, it is recommended to use the `interactive-explainer` skill with limit overlays in `Debug` mode.

<a id="transição-obrigatória-entre-a-arma-e-a-animação"></a>
### Mandatory transition between the weapon and the animation

The **Palma** (plate, 2.0 s) and the **Ombro** (medic kit, 5.0 and 5.5 s) are the reference approved by the user on 20 December 2026 for the interaction with the weapon. All new or redone animations that occupy the hands follow this transition, on the way in and on the way out.

1. **Stow.** The weapon goes down to the holster in the hand, with the weapon swap gesture sped up (0.28 s, 1.45×). If the clip has slack at the start, like the cocaine, stow at the normal pace (0.40 s) and go without a pause from the holster to the object. The object only appears after the hand is empty.
2. **Gesture.** The hands work with the weapon out of sight. It never stays suspended, nor disappears or reappears in the hand.
3. **Draw.** Once the object is put away, the hands separate and the right one goes to the holster. The draw starts 0.2 s before the end of the use and finishes in the normal carry. The hands do not rush to meet on the weapon. If the end of the clip becomes hurried, slow it down and take the time from the central part of the gesture.

- The transition fits within the duration of the use and does not change the replicated clock. The owner and the observer see the same thing.
- The passages between the transition and the gesture blend the pose in 0.14 s, without jumps.
- A shot that interrupts the gesture returns the weapon to the hand immediately, without a draw. If the use continues after the shot, the weapon goes back to the holster (0.28 s) before the hands resume the gesture.
- The car repair, the cocaine, the vests and the Painkillers already follow the transition. Drink, food, syringe and revive are going to be redone and will adopt it then.
- Exception approved by the user on 22 December 2026: ADREX and ORVEX never put the weapon away. It stays in the up carry while the free hand drinks and the teeth pull the cap, mirrored on the left shoulder (`ShadyportDrink.cpp`, solver in `ShadyportDrinkSolver.inl`). An accepted shot cancels the drink and keeps the item, as it does for plates, medic kits, pills, cocaine and repair kits. Taking a grenade or changing weapon also cancels it and keeps the item (see [one action at a time](Game.md#one-hand-action)).
- Opening locked loot follows the same transition (`ShadyportUnlock.cpp`, approved on 23 December 2026 as "Duas mãos"). There the arm also takes the weapon round the side, so that it does not cross the furniture. Closer than 48 cm to the front (50 crouched) the body first steps back up to 14 cm, one foot after the other, and comes forward again after the draw. The step takes at most 0.14 s of the wait. The approved stow and draw did not change for the other actions.
- Exception approved by the user on 23 December 2026 as "Cotovelo": breaking the glass of a display never puts the weapon away (`ShadyportSmash.cpp`). The free elbow strikes, the other hand keeps the weapon raised, and the robbery gesture follows at once. The blow is counted from the end of the wait, so it lands in the same instant as the glass breaks. A shot, a reload or a throw takes the arms back.
- The sound of the gesture includes the stow and the draw and follows these times.
- In the code, add the item to `HasBeats` in `ShadyportConsume.cpp`. `GestureBeat` gives the phase of the weapon and `HandProgress` the time of the clip. In other gestures, reuse the same principle and the clock of Gesto10.
- Film with `Tests/plate_gesture.py` (`--kit` for the kit, `--gesture repair`, `cocaine`, `vest` or `pills`) and compare the way in and the way out with the reference, frame by frame, standing still and running, from the front and over the shoulder. A preview without the weapon, such as the browser one, does not validate this transition.

### Validation of new or changed animations

- Apply this rule to all animations. Use **GASPALS** as the technical reference for combining gestures with locomotion over the GASP mocap. Separate the layers by body region, preserve the stride and resolve the grips and contacts in the final pose. Use the [A/B carry](../../Docs/Identity/Gesture11.md) as the test reference. Variant B is still under evaluation and is not the default.
- In the TestZone, compare with the approved version under the same conditions. Check the visible mesh frame by frame, including entries, exits and blends. Use `Tests/amplitudes.py` and `Tests/skin.py` when compatible and measure the missing joints and contacts with a specific test. Keep the 1.2 cm limit. Confirm that each expected model appears in the capture and that the hands keep their grips.
- For each action, cover both shoulders and the applicable states, including rest, movement, sprint and aim. Test the compatible weapons, accessories, backpacks, utilities and bodies. Record the combinations checked, the absences and the failures.
- For networked actions, confirm in the TestZone with two clients that the player and the observer see the correct animation and transitions. Measure FPS and frame times A/B with rendering active, after warm-up, on the same machine, resolution, route and load. Record the conditions, repetitions and variation. Do not declare global approval from one sample or from a solo-only test.
