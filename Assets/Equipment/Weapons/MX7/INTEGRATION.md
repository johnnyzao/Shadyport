# MX7 · exact edits for the integration (prepared on 18/12/2026, not applied)

> **Superseded on 19/12/2026.** The integration was done with the original HD mesh and other values. See «Integration in the game» in the [HANDOFF](HANDOFF.md).

Apply only when the orchestrator gives the turn (after the KA47). None of this was edited in `Source/` or `Content/`.

## 1. `Source/Shadyport/Gameplay/Equipment/ShadyportShipyard.h` (line 41)

Today:
```cpp
        {TEXT("MX7"),TEXT("MX7"),TEXT("Petrol blue"),TEXT("mint"),.72f,.13f,19,{5,0,1},{-6,-2.9,6}},
```
New, **option A: with the approved files** (the player has to authorise the use of `Mesh`/`Shot`/`Dry`):
```cpp
        // MX7: the pivot is the palm on the grip, so the model needs no centring offset.
        {TEXT("MX7"),TEXT("MX7"),TEXT("Petrol blue"),TEXT("mint"),.72f,.13f,19,{0,0,0},{-1,-2.9,7},
            TEXT("/Game/Shadyport/Equipment/Weapons/MX7/SM_MX7"),
            TEXT("/Game/Shadyport/Equipment/Weapons/MX7/Shipyard_MX7_Shot"),1.f,
            TEXT("/Game/Shadyport/Equipment/Weapons/MX7/Shipyard_MX7_Empty")},
```
- `ShotGain` stays 1.f (the MK4A tuning of 1.41 does not carry over here without the player's order).
- The «Petrol blue» finish stays (the new model is light alloy and black; changing the name requires a pt-PT entry and `Tests/languages.py`, only with approval).

**Option B: without `Mesh`/`Shot`/`Dry`:** only `Centre {0,0,0}` and `Tag {-1,-2.9,7}`; the new model then has to go in at the Shipyard path (`/Game/Shadyport/Shipyard/SM_MX7`), the shot is still Estalo and the empty stays silent.

## 2. Assets to import (option A)

| Source | `Content/` destination |
| --- | --- |
| `SM_MX7.fbx` + `Textures/` (connect `T_MX7_MetalRough.png` by hand: R=AO?, G=roughness, B=metal, see §2 of the HANDOFF) | `/Game/Shadyport/Equipment/Weapons/MX7/SM_MX7` |
| Reload parts (`SM_MX7_Parts.fbx`: body and magazine) with the suffixes that `ReloadPath()` uses — **confirm the suffixes with the MK4A/KA47 import** (`Tools/import_equipment.py`) | `/Game/Shadyport/Equipment/Weapons/MX7/SM_MX7<sufixo>` |
| `Audio/shot_bolt.wav` | `.../MX7/Shipyard_MX7_Shot` |
| `Audio/empty_direct.wav` | `.../MX7/Shipyard_MX7_Empty` |

Check the sample by sample match of the imported WAVs. Reload: Direto 06 `07-MX7.wav`, already in the game, no changes. Do not run the model through `export_shipyard.py`.

## 3. Reload (values from HANDOFF §3)

- `ShadyportReloadBake.cpp`, `Moving[5]`: `{-11.,-4.5,-19.,-8.,9.}` → `{-4.,6.,-17.,-6.,9.}` (only if the moving part still comes out by islands; with `Mesh` the reload uses the separate parts and this value may no longer count, confirm in the code at the time).
- `ShadyportReloadView.cpp`, `Pins[5]`: `{-4,2,8}` → `{1,2,9}`.
- `ShadyportReloadView.cpp`, MX7 support grip: `(.3,-3.6,-4.5)` → `(.3,-4.0,-4.5)`.
- No changes: `NortePull`, `NorteReturnFrom`, phases, `ShadyportViewHandling.h`, weapon draw.

## 4. Validation in Unreal (`Tools/Shadyport.ps1 Live -TestZone`)

The Admin menu (`K`) spawns the MX7; right hand on the grip; magazine comes out and goes back without going through the grip; little finger vs top of the magazine (≤1.2 cm); aim in 1st person (2.4 cm lower); suppressor near walls; burst at 70 ms with Ferrolho; empty on a new trigger pull with no ammunition; 3rd person on Lean and Slim.
