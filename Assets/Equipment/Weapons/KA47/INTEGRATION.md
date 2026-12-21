# KA47 · integration edits (prepared and applied on 18/12/2026, commit 78c5349)

Approved by the player: model and materials, change to **automatic at 600 rpm**, shot **Fundição on take A**, empty **Fundição** and reload **Direto 06**.
Updated after the MK4A finished: the minimal patch is the **KA47 row (1)**, the **automatic fire rate (3 and 4)** and the **support hand grip (6)**. Number 2 (translation) and 5 (comment) go with these edits, and 8 (attachments) is optional. Apply them **on top of what the MK4A left**. The «before» column is the state read at 10:55 and may have changed in the meantime. Before each edit, confirm the **KA47** row, which is always the one at index 4.

## 0. Assets (needs Unreal, only on my turn)

1. `blender -b Assets/Equipment/Weapons/KA47/KA47.blend --python Assets/Equipment/Weapons/KA47/export_unreal.py`. Already run: `Unreal/` holds the files `SM_KA47.fbx` (15 141 triangles), `SM_KA47_Fixed.fbx` (12 547), `SM_KA47_Piece.fbx` (2 594) and `T_KA47_{BaseColor,Normal,RM}.png`.
2. Run `UnrealEditor-Cmd.exe Shadyport.uproject -run=pythonscript -script=Assets/Equipment/Weapons/KA47/import_KA47.py -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics '-ini:Editor:[AudioImporter]:EnableUEWavComp=False'`.
   It creates `/Game/Shadyport/Equipment/Weapons/KA47/` with SM_KA47, SM_KA47_Fixed, SM_KA47_Piece, M_KA47, M_KA47_SteelDark, the three textures, Shipyard_KA47_Shot and Shipyard_KA47_Empty.
   It checks the PCM (±1) of each sound and confirms that `Pulp_reload4` is the `06-KA47.wav` from Direto 06. Expect to see `KA47_IMPORT PASS`, `KA47_MESH` with X from −27.1 to 60.9 and `KA47_PCM` three times.
3. The commandlet cannot run with the game open on the same project: close only the instances I open.

## 1. `Source/Shadyport/Gameplay/Equipment/ShadyportShipyard.h` · KA47 row in `Designs[]`

Before:
```cpp
        {TEXT("KA47"),TEXT("KA47"),TEXT("Olive green"),TEXT("ochre"),1.16f,.21f,21,{18,0,4},{-10,-4.2,5}},
```
After. On 18/12/2026, the player authorised in this session that the KA47 row use the fields `Mesh`, `Shot` and `Dry` to point to its own files. It copies nothing of what the MK4A tuned, and the Rig and the Character do not change:
```cpp
        // KA47: the pivot is on the grip axis; one centimetre forward keeps the hand off the magazine.
        {TEXT("KA47"),TEXT("KA47"),TEXT("Wood and steel"),TEXT("ochre"),1.16f,.21f,21,{1,0,0},{7,-4.2,9},
            TEXT("/Game/Shadyport/Equipment/Weapons/KA47/SM_KA47"),
            TEXT("/Game/Shadyport/Equipment/Weapons/KA47/Shipyard_KA47_Shot"),1.f,
            TEXT("/Game/Shadyport/Equipment/Weapons/KA47/Shipyard_KA47_Empty")},
```
- **Centre {1,0,0}:** comes from the anatomical trial (see `HANDOFF.md`). `ModelGrip` puts the origin of the mesh at socket + R·Centre.
- **Tag {7,−4.2,9}:** the charm stays in the same place in relation to the hand as on the KA47, because the old Centre + Tag (8, −4.2, 9) minus the new Centre gives this value. It sits 2 cm to the side of the receiver. Confirm in the TestZone.
- **ShotGain 1, that is, the default value:** I do not copy the MK4A's +3 dB, because the player said its rules do not carry over to the other weapons unless they carry them over. The material has no remapping either: M_KA47 connects the roughness and the metallic of the approved textures directly, without the Lerp/parameters of M_MK4A.
- **Dry:** plays the Fundição empty that the player approved for the KA47. The old KA47 assets (SM_KA47, Recarga/SM_KA47_*, Lambda*_shot4_*) stay intact.
- `ReloadPath()` now gives `.../KA47/SM_KA47_Fixed` and `_Piece`, which `import_KA47.py` creates next to the mesh, as on the MK4A.

## 2. `Source/Shadyport/Core/ShadyportPortuguese.inl` · new finish

Add, next to the other weapon colours (near `{TEXT("Olive green"),...}`):
```cpp
{TEXT("Wood and steel"),TEXT("Madeira e aço")},
```
Leave `Olive green` only if another place uses it: today only the KA47 does. If `python Tests/languages.py` complains about unused entries, remove it. Run that test at the end.

## 3. `Source/Shadyport/Gameplay/Equipment/ShadyportCadence.h` · fire rate

Before:
```cpp
    inline constexpr double VagaInterval=.146, NorteInterval=.070;
```
After:
```cpp
    inline constexpr double VagaInterval=.146, NorteInterval=.070, DunaInterval=.100; // KA47: automatic at 600 rpm
```

## 4. `Source/Shadyport/Gameplay/Equipment/ShadyportFpsRules.h` · from burst to automatic

Before:
```cpp
        {ETrigger::Burst,.58,1,.015},   {ETrigger::Repeat,NorteInterval,1,.036},
```
After:
```cpp
        {ETrigger::Repeat,DunaInterval,1,.015}, {ETrigger::Repeat,NorteInterval,1,.036},
```
- The drift of .015 keeps the accuracy on the move that the KA47 already had. `ETrigger::Burst` and `BurstInterval` stay in the code (`Character.cpp` uses them generically), but no longer have a user.
- **Balance, to be decided by Game design:** with today's damage (`{35,28,24,21}` in `ShadyportRules.h`), the fire rate goes from about 3.8 to 10 shots per second, that is, 2.6 times the DPS. It ends up 46 % above the MK4A (35 every 0.146 s). The player approved the 600 rpm, but did not review the damage. I kept the damage and flag the risk.

## 5. `Source/Shadyport/Gameplay/ShadyportRules.h` · only the comment

Before: `{{35,28,24,21},100,200,.83},    // KA47 · burst rifle`
After: `{{35,28,24,21},100,200,.83},    // KA47 · automatic rifle (KA47, 600 rpm)`

## 6. `Source/Shadyport/Visuals/Characters/ShadyportViewArms.cpp` · support hand grip

Before (with the current MK4A value):
```cpp
        static const FSupportGrip Grips[]={{33.3,20.,10.,0.,10.9,3.6,3.55,30.}};
        if (Design<0 || Design>=UE_ARRAY_COUNT(Grips)) return false;
```
After (the MK4A entry stays as it leaves it; indices 1 to 3 are empty and have no grip):
```cpp
        // MK4A and KA47 hold the handguard; an empty entry (A=0) leaves the support hand free.
        static const FSupportGrip Grips[]={{33.3,20.,10.,0.,10.9,3.6,3.55,30.},{},{},{},
            {31.,20.,10.,0.,5.52,3.01,1.98,30.}};
        if (Design<0 || Design>=UE_ARRAY_COUNT(Grips) || Grips[Design].A<=0) return false;
```
- The KA47 handguard goes from X 23.3 to 38.7. The section at X 31 has its centre at (0, 5.52) and half measurements of 3.01 × 1.98 cm, in mesh space with the origin at the grip pivot.
- Yaw, Roll and Swing are the MK4A ones. Tune them live with `-SupportGrip="31 20 10 0 5.52 3.01 1.98 30"`.
- It is a visible change: the KA47 had no support hand. If it looks bad in the TestZone, entry 4 goes out and the left hand is free, as before.

## 7. `ShadyportReloadBake.cpp` · does not change

The `_Fixed` and `_Piece` parts come in already separated next to the mesh, so the bake does not use them. The old entry `{-5.,5.,-16.,-2.9,17.}` stays as it is.

## 8. (Optional, recommended) `Source/Shadyport/Visuals/Characters/ShadyportAccessories.cpp` · attachment layout of model 4

It is not a grip. Without this edit, the style parts and the exit point of `Muzzle()` stay at the measurements of the old mesh: `TipZ` gives the height of the flash and of the origin of the shot. Apply it only if the orchestrator wants the minimal patch with this exception. If not, it stays pending.

Before: `{-11,0,-12,5.6,.41,4.5}` (the fifth entry of `Layout[]`)
After: `{6,18.3,-7.1,6.1,.41,1.8}`
- **Crown 6:** the sight sits on top of the receiver cover, whose top is at Z 11.0 between X 0 and 15 cm (the same place that −11 gave from the old centre).
- **Recess 1.8:** the top of the bbox (12.84, on the rear sight) minus the receiver cover (11.0), so that the sight rests on the cover.
- **BaseX/BaseZ 18.3/−7.1:** centre of the curved magazine, for the «Double Stow».
- **TipZ 6.1:** height of the barrel axis at the muzzle, measured in Blender (Z 5.1 to 7.2 for X above 60.2). `Muzzle()` uses it for the flash and for the origin of the shot.
- The `DetailScale` of model 4 (.55, .53, .53) stays as it is. Validate each attachment in the TestZone.

## 9. `ShadyportViewHandling.h` and `ShadyportReloadView.cpp`

They do not change. The profile `{.1,1.1,4.2,8,12,2.3,4.4}` stays: the weapon has almost the same length (−4 cm) and the same visual weight. The reload has no special cases for design 4. The draw stays the same.

## 10. Build and validation (on my turn)

- Live Coding in a window already open (`LiveCoding.Compile`). If it does not accept it (the `constexpr` change in the tables may be structural), use `Build.bat`.
- In the TestZone, with `Tools/Shadyport.ps1 Live -TestZone`, check:
  - the draw is the same;
  - the grip in first and third person, including the forearm on the stock and the left hand on the handguard;
  - automatic mode at 600 rpm, with the sound of take A with Fundição;
  - the reload with Direto 06 and the magazine coming out and going in;
  - the attachments;
  - the K menu (the KA47 appears in the KA47 slot and spawns);
  - `python Tests/languages.py`.
- Close the instances I open. I make no commits.
