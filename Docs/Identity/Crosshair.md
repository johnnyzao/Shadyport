# Shadyport · Crosshair

**Default chosen by the player · 15 December 2026**

Shadyport starts with the original dot: 8 px at 1920 × 1080, with an outline up to 13 px, in `#F8FAFF` with a `#162237` outline at 85% opacity. It follows the window size and stays the same when aiming over the shoulder. Each player can swap it for one of their own in **Settings → Crosshair**, and **Restore original** brings it back.

The small 4 px dot shown when aiming down the weapon's sight left with first person on 18 December 2026 ([archive](../Future/FirstPerson/README.md)). The codes still store those fields, so that codes already shared stay valid, but the game ignores them. New features do not change this default or the choice saved by the player.

In the AWX scope, the scope's own reticle (thin lines, marks and a red dot) replaces the player's crosshair while they aim. The ally warning still appears, if it is on. The saved choice does not change.

## What can be changed

The tab follows the logic of the editor that Counter-Strike 2 received in autumn 2026: measurements in whole pixels that scale with the resolution, static or dynamic shapes, a separate colour for the outline and the crosshair dot included in the code.

- **Shape.** Dot, Cross, Quadrant, Circle or Square.
- **Movement.** **Static** never moves. **When firing** opens with each shot. **Dynamic** also opens with the movement spread that the server applies to the equipped weapon, projected with the current field of view. When standing still or aiming on the ground, that spread is zero. Crouched or walking slowly it is very small, and in the air it is wide. The opening on firing is only visual: in Shadyport, firing while standing still does not deflect the shot.
- **Measurements.** Length or radius up to 40 px, thickness up to 12 px and gap. The cross accepts a negative gap. The dot is measured as a percentage of the original dot.
- **Details.** Center dot, T shape and an outline that is full, only on the top and left (**Half**) or absent.
- **Ally warning.** Off by default. It swaps the crosshair for an orange X when the shot would hit an ally. It uses the alliances of the map marks, so in the Bay it only applies between police officers.
- **Colour.** Two colours with opacity: crosshair and outline. The picker has a saturation and brightness plane, hue, opacity, twelve swatches and a hexadecimal code typed on the keyboard.

The preview shows the crosshair at its real size, with four backgrounds, 3× magnification and a continuous loop of running, stopping and burst fire. A click on it fires.

## While driving

**Settings → Graphics → HUD and camera → Crosshair while driving**, on by default since 23 December 2026 at the player's request. It keeps the player's crosshair on screen at the wheel of a car or motorcycle, whatever is in their hands. The car's speed does not open a dynamic crosshair. Passengers have no crosshair. It is a preference of the game, not part of the crosshair code.

## Saving and sharing

There are six preset crosshairs and six player slots. Clicking an empty slot saves the current crosshair and clicking an occupied one uses it. **Delete** frees the selected slot.

**Copy code** puts a 40-character code starting with `Shadyport` on the clipboard. Whoever receives it copies it, or copies the whole message, and chooses **Paste code**. The code includes everything the tab defines and has an error check, so a truncated or altered code is refused without changing the crosshair. **Undo** restores the crosshair from before an import, a preset or **Restore original**. Counter-Strike codes do not work in Shadyport.

The choice is stored in the local profile, in `GameUserSettings.ini`, and does not go over the network.

## Where it is

- [ShadyportCrosshair](../../Source/Shadyport/Core/ShadyportCrosshair.h): model, code, saving and geometry shared by the game and the preview.
- [ShadyportCrosshairPage](../../Source/Shadyport/UI/ShadyportCrosshairPage.h): the tab, the colour picker, the mouse and the keyboard.
- [ShadyportHUD](../../Source/Shadyport/UI/ShadyportHUD.cpp): drawing in the match, spread and ally warning.

To add a parameter to the code, increase `CodeVersion` and keep reading the previous version, so as not to invalidate the crosshairs already shared.

## Repeating the trials

The tab trial runs in the menu with `-ShadyportCrosshairProbe=<caminho>` and its own `-UserDir`. It checks 500 random codes, the default, the mouse, the keyboard, the colour picker, the slots and saving, and logs `SHADYPORT_CROSSHAIR … PASS`. It does not touch the clipboard. In the match, `Tests/HUD.ps1` opens the tab with the mouse. The trial command `crosshair <código ou número da predefinida>` changes the crosshair, `sight on/off` aims and `run on/off` runs.
