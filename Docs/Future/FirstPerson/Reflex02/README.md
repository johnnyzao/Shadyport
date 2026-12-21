# Reflex 02 on the Breaker

**Archived on 20 December 2026.** The player chose the second of the five optics to try in Unreal and decided to keep the camera over the shoulder. The Reflex stays as a reference for a possible return of first person. The game no longer has this mode or the study's F10 shortcut.

## Comparison in the TestZone

| Usual camera | Reflex on the right | Reflex on the left |
| --- | --- | --- |
| [![Shoulder](Shoulder.png)](Shoulder.png) | [![Right](ReflexRight.png)](ReflexRight.png) | [![Left](ReflexLeft.png)](ReflexLeft.png) |

The aim was to try the move from third person to an open 1× sight without exposing the grips and the hands up close. In the prototype, F10 switched the views. The right button kept the player's aiming behaviour. Entry lasted 280 ms and exit 210 ms, with reversal halfway through the movement.

The transparent window and the rear of the Breaker formed a 2D composition over the scenery in real time. The local body disappeared at 48% of the path and the red dot appeared after 80%. The camera kept the origin of the view over the shoulder, the FOV of 94° to 85° and the original line of fire. The lens did not magnify the scenery.

The test in Development checked entry, exit and holding the aim on both shoulders. The visual continuity of the move from the body to the composition was left unresolved. A future experiment must check the movement, the recoil, the walls and the grips with the weapon in 3D.

## Material for resuming

The [technical archive](Prototype.zip) contains the transparent texture, the experimental module and a patch with the changes for integration and for the shoulder test with the `-Reflex02Test` option. The patch refers to the working tree of the experiment. Review the integration points before reusing it. Nothing depends on this archive during a match.
