# Future · First person

**Removed from the game on 18 December 2026, by decision of the player.** Designing weapons and models for two cameras was slowing production down. Shadyport is now played in third person only. This folder keeps the decisions we made about first person, so that they can be recovered if the idea comes back. The [study of the Reflex 02 on the Breaker](Reflex02/README.md) includes Unreal captures and the prototype archived on 20 December 2026.

The complete code is in commit `113ac6f` (the last one before the removal). To recover it, start from that commit and from the files listed in [Where the code was](#onde-estava-o-código).

## What stays in the game

- On foot, the camera is always in third person, over the shoulder, with the framing approved on 17 December (195 cm behind, 62 cm to the side, 12 cm above).
- The right button brings the camera in over the shoulder (90 cm behind, 64 cm to the side, 4 cm above) and the field of view goes from 94° to 85°.
- **Aim mode** (Hold/Toggle), **Shoulder** (Right/Left) and the **N** key to switch shoulder remain.
- Vehicles keep the exterior view.
- The original crosshair remains: the dot, also when aiming over the shoulder.

## Archived decisions

### Settings → Perspective (13 December 2026)

Three choices, saved in `GameUserSettings.ini`, Shadyport section, key `PerspectiveMode` (0 Automatic, 1 First, 2 Third). An old profile with `AutoFirstPerson=False` was read as Third.

- **Automatic (default).** Third person when not aiming. The right button entered first person through the model's sight and, on release, returned to third. The left button, on its own, fired without changing the view or the field of view.
- **First.** Always in first person and, when aiming, the model's sight.
- **Third.** Always in third person, moving in over the shoulder when aiming (this is the one that stays).

### Z key · switch view

- **Z** by default, rebindable in **Keys** (`Perspective` action). It switched directly between the two fixed views and saved the choice. You returned to Automatic in Settings.
- In Automatic, the switch was temporary and was cancelled when the aim changed state.
- Asking for the other view halfway through a switch reversed the path from the point it had reached.

### Transition between views

- **150 ms** to enter first person, **100 ms** to return to third, smooth interpolation (smoothstep). The mouse stayed active during the switch.
- Measured in Unreal 5.9: entering 200/167/158 ms and returning 133/117/108 ms at 30/60/120 FPS.
- The field of view interpolated between the third person one and the first person one with the transition weight.
- The aim kept the same target point when entering and leaving first person, also over the left shoulder (measured drift of 0.02 cm).

### Aiming through the model (ADS)

- When aiming in first person, the camera framed the sight of the model itself. The weapon recentred below the target point.
- Field of view when aiming, over a base of 84°: Vaga 62°, Brasa 67°, Salina 60°, Falésia 45° (wide circle), Duna 63°, Norte 65°, Basalto 66°.
- The sight attachments Lighthouse Keeper and Astrolabe brought the view in further.
- The Falésia kept the opaque lens in the original mesh. The magnification did not simulate a transparent optical lens.
- No visual kick in the camera in a stable position: the kick went to the set of hands and model and to the cursor gap (8.5% of the base).

### HUD crosshair in first person (15 December 2026)

- When aiming through the weapon's sight: a square dot of 4 px, outline up to 7 px at 1920 × 1080, `#F8FAFF` with outline `#162237` at 85%.
- In **Settings → Crosshair**, the **When aiming** section chose the small dot (with its own size and colour) or the same crosshair as always. The **Preview aiming** button showed that view.
- The HUD drew the model's reticle (`Shipyard::Lens`) on top, with the opacity of the aim.
- The fields `bAimCross`, `AimSize` and `AimColor` remain in the shared crosshair code, so that the `FUGA…`/`Shadyport…` codes already shared stay valid. They no longer have any effect in the game.

### Camera arms

- An arms mesh of its own, visible only to the owner, with the weapon in the right hand.
- After the reload, the support hand closed over the visible weapon: palm under the handguard, fingers around the far side, thumb along the near side.
- Support hand grips, in `X, Yaw, Roll, Y, Z, A, B, Swing`: Breaker `33.3, 20, 10, 0, 10.9, 3.6, 3.55, 30`; Duna `31, 20, 10, 0, 5.52, 3.01, 1.98, 30`. The other weapons left the support hand free. It was tuned with `-SupportGrip="…"`.
- Handling profiles per model (`ReadyDrop, ReadyRoll, RunDrop, RunPitch, SlideRoll, ReloadDip, RecoilPitch`, in units and degrees):

  | Model | Values |
  | --- | --- |
  | Vaga | 0, 0, 4, 8, 11, 2, 4 |
  | Brasa | 0.7, 1.8, 2.5, 11, 7, 1.4, 3.2 |
  | Salina | 0.5, -1.3, 5.2, 6, 14, 3.1, 5.4 |
  | Falésia | 0.3, -1.8, 5.7, 5, 15, 2.8, 5.1 |
  | Duna | 0.1, 1.1, 4.2, 8, 12, 2.3, 4.4 |
  | Norte | 0.8, 2.4, 2.9, 10, 9, 1.5, 3 |
  | Basalto | 0.9, -2.1, 6.1, 5, 16, 3.4, 5.2 |

- The reload and the consumables had a camera version of their own, in a first person layer (`SetFirstPersonPrimitiveType`), besides the version on the body that the others see.
- The player's own body was hidden in first person and the head folded away so as not to enter the lens.
- The muzzle, for the firing effects, came from the weapon of the arms in first person.

### Network

- With each shot the client sent the third person weight (0–255), the aim zoom and the shoulder side. The server reconstructed the origin of the shot: at the eye in first person, at the lens over the shoulder in third. Now the origin is always the third person lens.

### Camera and shoulder side

- Over the left shoulder, the weapon moved to the left hand. On entering first person from that side, the reticle stayed over the same point.
- Entering a vehicle cancelled the aim, even halfway through the transition, and leaving restored the perspective chosen on foot.

## Trials that existed

- `Tests/Walkthrough.ps1 -Scenario PerspectiveTest -Render` in the Bay: switching on the move, view centre, pulling back next to a wall, reversal while aiming, driver exit and weapon hand on both shoulders.
- `Tests/Walkthrough.ps1 -Scenario Settings`: selection of the three modes and saving.
- Acceptance criteria: mouse orientation when crossing silhouettes, entry through the sight on the seven models, Toggle with two taps in Automatic, entering the car halfway through the switch, measuring at 30, 60 and 120 FPS.
- Debugging the arms: `-ArmsProbe`, `-ArmsTurn`, `-SupportGrip`.

<a id="onde-estava-o-código"></a>
## Where the code was

In commit `113ac6f`:

- `Source/Shadyport/Visuals/Characters/ShadyportViewArms.h/.cpp` and `ShadyportViewHandling.h` (deleted).
- `Source/Shadyport/Core/ShadyportPerspective.*` (`FState`, third person weight) and `ShadyportSettings.*` (`EPerspectiveMode`, `FPerspectiveOptions::WantsFirstPerson/ToggleView`).
- `Source/Shadyport/Core/ShadyportKeys.*` (`Perspective` action, Z key).
- `Source/Shadyport/Gameplay/ShadyportCharacter.cpp`, `Gameplay/Equipment/ShadyportCombat.cpp` (`SetPerspectiveVisibility`, field of view), `Visuals/Characters/ShadyportRig.cpp` (arms, hand pose, camera reload), `ShadyportConsumeRig.cpp`, `ShadyportReloadView.cpp`, `ShadyportBodyMesh.cpp`, `ShadyportAccessories.cpp`.
- `Source/Shadyport/UI/ShadyportHUD.cpp`, `ShadyportCrosshairPage.cpp`, `ShadyportSettingsPanel.cpp`.
- Documents: [Camera.md](../../Identity/Camera.md) and [Crosshair.md](../../Identity/Crosshair.md) in the same commit. The [FPS revision of Dock 07](../../Shipyard-FPS.md) is historical.

## If first person comes back

Start with the weapons: each model needs a usable sight seen from behind, grips for both hands and the first person layer. Then recover the camera, the Settings and the trials, and revise the camera rule in the two `AGENTS.md` files.

## Trials removed or adapted

- `Walkthrough.ps1 -Scenario HandlingTest` (camera arms of the seven models, five states each) was deleted.
- `Walkthrough.ps1 -Scenario PerspectiveTest` became `ShoulderTest`: it lost the **Z** switch, entry through the sight in first person and the 150/100 ms measurements, and kept crouching, the wall, firing, both shoulders, the car, looking back and `-FleetBootCheck`.
- In the `Settings` scenario, the perspective choice and the **Z** key were replaced by the shoulder and the **N** key.
- The consumption trial no longer switches views and the aim pose trial no longer measures first person.
