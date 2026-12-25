# Shadyport · Third-person camera

**Identity approved · 13 December 2026 · first person removed on 18 December 2026**

On foot and in vehicles, Shadyport is played only in third person. The over-the-shoulder view gives peripheral vision to follow the street and teammates. Aiming with the right button moves the camera in over the shoulder. First person, with its own settings, key and arms, was removed on 18 December 2026 to simplify the design of the weapons and the models. The decisions are archived in [Future · First person](../Future/FirstPerson/README.md).

## Camera in the car

In the Bay, move the mouse without pressing any button to look around the car. You can rotate the view 360° and adjust the height without changing the direction of the vehicle. The camera uses the mouse sensitivity set in the controls.

Since 19 December 2026, the view starts behind the car. Only the mouse changes the orientation and the pitch, even in bends and drifts. The rule applies to the driver and the passengers.

When you leave the car, the character turns to where you were looking and the view keeps its pitch, even during a drift.

## How it plays

In **Aim mode**, **Hold** keeps the aim active while you press the right button. It is the default mode. With **Toggle**, one press turns the aim on and the next turns it off. The left button, on its own, fires with the current view and field of view.

In **Shoulder**, you choose which side the third-person camera is on:

- **Right (default).** The camera stays fixed over the right shoulder.
- **Left.** The camera stays fixed over the left shoulder.

The camera does not switch shoulder automatically next to walls or corners. **N**, by default (reassignable in **Keys**), switches shoulder outside admin mode, also in the middle of a fight and with the aim active. The switch takes **180 ms** and lasts until the end of the match without changing the saved choice. When switching shoulder, the crosshair stays over distant targets. Next to a wall, the view does not rotate towards the obstacle. The server receives the camera side with each shot.

In third person, the character holds the weapon on the camera side. Over the right shoulder, they fire with the right hand. Over the left shoulder, the whole body moves to the mirrored pose and the weapon goes to the left hand, with the stock on the left shoulder and the barrel next to the crosshair. The weapons are not mirrored: the model is the same, held by a left-hander. The change follows the 180 ms of the camera. Walking sideways still reads to the right side. The consumables and the bag keep the right-hand poses. The other players see the same side.

In the car, the driver and the passengers use the exterior view. Entering cancels the aim, even halfway through moving in, and exiting returns the over-the-shoulder view.

**Since 17 December 2026**, the official third-person camera follows an open-street framing, chosen in study 2b and approved by the player. Without aiming, it is 195 cm behind the eyes, 62 cm to the shoulder side and 12 cm above, and the character appears from the head to the shins in the third on the camera side. When aiming over the shoulder, the camera is 90 cm behind, 64 cm to the side and 4 cm above. The experiment with 32 cm was rejected on 20 December 2026. Since 22 December 2026, the shot leaves from this camera along the crosshair. An obstacle less than 3.5 m from the weapon, between it and the aim point, stops the shot there. The scenery is resolved the same way with or without an opponent. On side walls the red cross indicates the horizontal position of the block at the height of the crosshair. The dot stays visible. The visual trail is a single straight segment from the muzzle to the impact. If the cover hides the muzzle, it starts on the real line of the shot, at the same depth. It plays no part in the damage calculation. When crouched, a car or a low wall less than 3.5 m away that covers the weapon stops the shot, and the red cross marks the real impact. In the TestZone, `Shadyport.TestLowShot` compares the trajectory with and without an opponent, with and without a panel in the background, and measures the damage in both directions. Next to walls, the camera still shortens as before. The field of view is official and the same for everyone: 94° without aiming and 85° when aiming over the shoulder. There is no option in Settings and no key to change it, and the value saved by old versions is ignored. The study captures are in `output/` (local, 17 December 2026, version 3) and are repeated with `Tests/Walkthrough.ps1 -Scenario CameraStudy -DebugGame -Render -CaptureDirectory <pasta>`.

**Since 16 December 2026.** When crouching in third person, the camera goes down from 172 to 151 cm from the ground, with a transition of about 150 ms. When aiming over the shoulder, it goes down from 164 to 143 cm. These are the same 21 cm that the weapon goes down, so the view keeps its height above it. This way, whoever takes cover behind a car sees and fires less over it. The shot follows the height of the camera.

<a id="luneta-da-AWX"></a>
## AWX scope

**Since 19 December 2026**, at the player's request, the AWX is the only exception to the over-the-shoulder view. When aiming, the camera first moves in over the shoulder and, at 90% of the approach, passes to the character's head and shows the scope. The lens follows the height of the weapon, so, standing or crouched, the tracer leaves from the muzzle, below the lens. The scope opens at 30°. The mouse wheel zooms the image in by steps to 18° and 10° and zooms it out to 30°. The transition is smooth. At both limits, the wheel remains reserved for the scope. Leaving the scope or changing weapon restores the 30°. The mouse slows down in the same proportion and is multiplied by **Scope sensitivity**, in **Settings → Controls**. It ranges from 0.10 to 12.50 in steps of 0.05 and defaults to 1.00. At 10° the maximum gives about 1.02 times the unscoped turn rate. ADS retains its separate 3.00 maximum. The normal mouse sensitivity does not change. The aim mode (**Hold** or **Toggle**) is the same as for the other weapons. Releasing the aim, reloading or switching weapon returns the over-the-shoulder view. There are no arms or weapon in first person.

With the scope, the server calculates the shot from the same lens, the point the player sees from. The rule is in `ShadyportPerspective::Scoped` and applies to the camera and to the shot. `Tests/Walkthrough.ps1 -Scenario ViewTest -Render` confirms the position, the magnification and the exit, and saves `CragScope.png` and `CragScopeShot.png`.

## Controls in Unreal

In noclip, hold the jump key (Space by default) to climb. In admin mode, noclip takes priority when the two actions share a key (N by default). Bind a separate shoulder key to use it in admin mode. The choices apply to the Bay and the TestZone. **Switch shoulder** (N) and the aim (right button) are reassigned in **Keys**. The mouse stays active while the aim moves in and during the shoulder switch.

## Acceptance criteria

1. In the Bay, keep the mouse orientation when crossing a silhouette with the reticle, when firing and when entering and leaving the aim. The sideways displacement of the camera produces natural parallax in nearby objects. Repeat next to a wall, without going through the facade or seeing the inside of the character.
2. In the Bay or in the TestZone, check that the left button on its own fires with the normal field of view and that the right button moves the camera in over the shoulder (85°) and returns it on release.
3. Try **Toggle** with two presses and **Hold** with the button pressed.
4. Enter the car without aiming and halfway through moving in. Check driver and passengers, including exiting while moving and the return to the over-the-shoulder view. Confirm that the view keeps the orientation and the pitch with the mouse still, at rest and in motion, until the mouse moves again.
5. Confirm that the camera starts over the right shoulder and stays on that side next to a wall, without switching automatically. Switch shoulder with **N** on foot, running and with the aim active, and confirm that **Right** and **Left** in **Settings** fix the chosen side. Confirm that the weapon moves to the hand on the camera side, still, walking and running, and that another client sees the same hand.

## Trials in Unreal 5.9

**Rear wall ends · 25 December 2026.** A clear diagonal alone cannot tell how far the player has moved past a corner. For a rear wall, sweep the width between the eyes and shoulder with an extra 70 cm on each end. Measure lateral clearance along the wall and release depth progressively over that distance. Check the shoulder, return path and diagonal before accepting the lens. The server uses the same geometry without a frame history.

In the rendered shoulder test, strafe out and back past each end of a rear wall 40 cm away, in 1 cm steps. Check both shoulders with and without aim. Keep lateral and vertical drift within 0.5 cm, recover full framing in the open and limit relative camera travel to 5 cm per step. The first passing run measured 3.63 cm without aim and 1.38 cm with aim.

**Indoor clearance · 24 December 2026.** The player rejected the first adjustment because the camera jumped into the head and disrupted shooting. On foot, check the shoulder offset, then extend backwards along the aim ray and check the diagonal to the player. Use both simple collision and visible geometry on camera-blocking meshes. A rear wall can shorten camera distance without shifting the ray. If a door frame leaves less than 55 cm behind the player, try an inner position on the same side when it improves clearance. Keep the body visible at short distances. Only the AWX scope hides it during normal play on foot. Client and server share the placement function.

**Wall angles · 24 December 2026.** The 55 cm threshold now starts a gradual inward correction based on the depth gained. When the eye-to-lens sweep hits a wall on the shoulder side, reduce the starting offset by the squared lateral component of the wall normal and sweep towards the original lens. This keeps full offset against a rear wall and avoids a nearly parallel sweep along a side wall. Reserve the inner door-frame correction for a clear diagonal. If the lens is still close to the head and near the centre line, raise it within the available space. Keep the chosen side and the view rotation. The scope follows its own placement rule.

The rendered shoulder test checks the centre beam in the TestZone terrace flat at a downward pitch of 35° on both shoulders (at least 12 cm vertical clearance). It also checks body visibility, measures aim displacement at nine rear wall distances on both sides with and without aim, and verifies clearance and recovery at a door frame. At a wall 40 cm behind the eye, sweep 0° to 90° in half-degree steps on both shoulders with and without aim. Check for wall penetration, changes of side or rotation, lens steps over 5 cm and less than 20 cm of perpendicular clearance from the eye when depth is below 55 cm. At 85°, 87°, 89° and 90°, move away from the wall and back between 70 and 94 cm in 2.5 mm steps. Require at most 1.5 cm of lens movement per step. This geometric test does not measure individual hair meshes.

`Tests/Walkthrough.ps1 -Scenario ShoulderTest` checks, in the Bay, the descent when crouching, the pull-in next to a wall, firing without zoom, the aim moving in over both shoulders with the aimed point kept, the weapon hand on each shoulder, the driver and the passenger, exiting while moving and the **Toggle** mode. Run it with `-Render`: without rendering, the character's pose is not calculated. With `-CarCamera` it tests only the car camera. The aim pose trial (`-ShadyportAimPoseTest`) accepts `-AimLeft` to repeat the checks over the left shoulder. The trial `Tests/Walkthrough.ps1 -Scenario Settings` confirms the shoulder choice, the aim mode, the saving of the preferences and the reassignment of the shoulder switch key.

## Stride adjustment of 20 December 2026

**Replaced on 21 December 2026.** The exit through the shoulder was removed. The shot uses the weapon line, with fixed height and offset. The following text stays as a record.

The approval in the TestZone covers the behaviour described above. The window opened at 18h07 did not yet contain the following adjustment. In the version compiled at 18h20, the exit point follows the descent of the hittable limit of the shoulder, with a 1 mm margin. The return test and the collisions remain. In the A/D test next to the pillar, the 175 samples kept the point hittable, including 19 with height correction. The automatic validation does not replace the player's approval of this adjustment.
