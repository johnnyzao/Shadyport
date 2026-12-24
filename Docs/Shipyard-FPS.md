# Dock 07 · FPS revision

> **Archive · 18 December 2026.** First person was removed from the game. The sections on ADS, arms and the first person view remain as history; the decisions are in [Future · First person](Future/FirstPerson/README.md). Weapon accuracy and spread still apply in third person.

FPS direction and integration pass to Fernando Pessoa. Animation and audio worked in parallel. The decision on sound identity and competitive balance belongs to the player.

## Accuracy in first person

The trajectory follows the aim when idle and in ADS, even during bursts. Crouched and walking slowly add a very small random spread, and running adds more. The R-880 and the GR-12 fire a ring of eight pellets with an empty centre. The visual kick in a stable position is 8.5% of the base before the aim adjustment. The camera no longer receives the kick in that position.

**Shift** keeps running without aiming. **Left Alt** allows walking slowly without aiming. The right button slows the movement and **Shift** with the sight open reduces the speed further. The Bay uses the same speed limits on the player and the server. The Dock measures the displacement after checking the limits of the room.

## Playing the comparison

Choose **Practice range** in the menu. Choose **2** for the PX9-S and press **F7**. The exercise starts with full charges, at the starting point, with the plates fixed. It shows the entry of the model, the aim, leaving the aim, a one-second press and the reload. It also works on the other six. Esc interrupts the exercise.

To repeat it without name and without sound, use **H** and **B**, then **1, F7** and **3, F7**. The initial positions and the commanded time are the same. On the MK4-A the central plate comes back up while the action repeats. On the R-880, in the starting position, three trajectories find plates. Each one can miss independently. Only one hit counts per action, even with three plates. H also hides the name in the pause panel. One person can choose the model for another to recognise.

- **WASD**, **Shift** and the mouse control movement, running and view. Use **Left Ctrl** to crouch, even while running. The left button activates the model. Hold the right one to bring the view closer.
- **R** starts the reload. **Esc → Restart series** clears the results and puts the plates back. **M** changes the movement of the targets. The field of view is fixed at 94° for all players.
- **Tab** opens the pause. **1 to 7** select the seven models. The **wheel** cycles through the models. **K** opens the attachments of the active model. **J** switches between no charm, Lighthouse and Tide.
- **F6** prepares the seven models with a partial charge, empty, without reserve or full, in this order from startup. It resets the position and the score. It is an explicit practice preparation.
- **F8** switches between the synthesised reference and the two study mixes on the MK4-A and R-880. **L** plays an isolated action. **F9** changes the acoustic treatment. **F10** changes the local listening perspective to a simulated distant source. **F7** repeats the exercise with the current choice. B turns the sound back on if it is off.

## Provisional game sheets

The only categories the previous implementation distinguished in a match were the compact PX9-S and the six designs of the main slot. The classification below is a gameplay proposal for Dock 07. The class names describe the trial. The photograph supplied identifies the PX9-S, model 02.

| Model | Fictional class | Click and press | Pace at the Dock | Visual recovery | Charge + reserve | Partial and empty reload | ADS over 84° | Sound signature under review |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 01 MK4-A | Continuous rifle | One event, hold to repeat | 146 ms, plate returns in 420 ms | 170 ms | 12 + 36 | 1.15 s or 1.43 s | 62°, open ring | Defined attack and medium body, A/B |
| 02 PX9-S | Semi-automatic compact | One event, requires release | 50 ms, plate returns in 720 ms | 150 ms | 8 + 24 | 0.92 s or 1.15 s | 67°, open ring | Dry snap, synthesis |
| 03 R-880 | Spread shotgun | One immediate action with eight trajectories in a ring, none in the centre | 720 ms, plates return in 1.25 s | 190 ms, wider arc | 4 + 12 | 0.55 s per unit, plus 0.15 s on the first when empty | 60°, open ring | Hollow body in the reference, A/B |
| 04 AWX | Precision rifle | One action per press | 820 ms, plate returns in 1.55 s | 270 ms | 5 + 15 | 1.49 s or 1.80 s | 45°, wide circle | Deep attack with rebound, synthesis |
| 05 KA-47 | Burst carbine | Series of up to three events per press, even on release | 103 ms between events, recovery of 580 ms after the last | 210 ms per kick | 9 + 27 | 1.33 s or 1.56 s | 63°, open ring | Dense body and textured tail, synthesis |
| 06 MX7 | Light automatic | One event, hold to repeat | 88 ms, plate returns in 320 ms | 130 ms | 16 + 48 | 0.81 s or 1.00 s | 65°, open ring | Short vibration, synthesis |
| 07 GR-12 | Triple pulse | Immediate click with eight trajectories in a ring, requires release | 930 ms, plate returns in 1.83 s | 250 ms | 3 + 9 | 0.73 s per unit, plus 0.21 s on the first when empty | 66°, open ring | Deep thump and warm tail, synthesis |

### Charges and interruptions

Each model keeps its charge, reserve and wait time in the local session. The reload transfers only what is missing and what the reserve allows. The animation and the bar start on R, the handling track comes in at 24% of each cycle and the charge changes at the end. Repeating R during the cycle is ignored. A full charge and an empty reserve prevent it from starting. On changing model, opening the pause or starting to aim, the unfinished part is cancelled. The units already transferred stay in the model. On the R-880 and the GR-12 the click also interrupts the cycle if a unit is already available and the recovery has ended. When empty, use R. The pause stops the practice clock.

Each weapon has its own magazine and spends bullets from the backpack (19/12/2026). The server removes them at the end of the reload, starting with the smallest stack.

| Type | Weapons | Magazine | Stack in the backpack |
| --- | --- | --- | --- |
| Rifle | KA-47, MK4-A | 30 | 120 |
| SMG | MX7, VX-9 | 32 | 144 |
| Pistol | PX9-S (semi-automatic, 50 ms) | 12 | 60 |
| Pistol | Desert Hawk (shot by shot, 225 ms) | 7 | 60 |
| Shotgun | GR-12 (semi-automatic, 250 ms) | 12 | 24 |
| Shotgun | R-880 (pump) | 6 | 24 |
| Sniper | AWX (bolt between shots, 1.5 s) | 5 | 15 |

The bullets of each weapon stay in it when you stow, swap or drop it. A swap halfway cancels the reload without spending anything. Each life starts with the legendary KA-47 and PX9-S, loaded, and at least one stack for each equipped weapon. In the TestZone, the equipment counter (**F3**) has the **Ammo** section. In the Bay there is no ammunition yet in the loot or in the shop. On going down, the player drops what they have. On selling at the wharf, they keep it. Bots and modes without a backpack do not spend reserve. The tables are in `ShadyportFps::Magazines` and in `ShadyportFieldGrid.cpp`. The test is `Tests/field_inventory.py --reload` and `--shop`.

Each shot drops the empty casing of the weapon's calibre, with the colours of the ammunition icons. They are simple cylinders, drawn on each screen from `RemotePulse`, with no new data on the network. There are at most 48 at the same time, less than 30 m from the camera, and they disappear after 3.5 seconds. The look is in `ShadyportCasings.cpp` and the exit point in `ShadyportAccessories::Port`, which uses the `Layout` of each model. The test is `Tests/field_inventory.py --casings`.

Each shot on fixed scenery leaves a hole with the round of that calibre stuck in it (22/12/2026). Every shotgun pellet leaves its own. There are at most 96, for 25 seconds, drawn on each screen from `Impact` and `RemotePulse` with no new data on the network. The code is `ShadyportBulletMarks.cpp` and the sources are in [Bullet marks](../Assets/Effects/BulletMarks/README.md).

The Bay keeps the two replicated slots, the one for the main weapon and the one for the pistol. The server validates the pace, the contacts and the reload. The trajectories of one action arrive together at the observer, with one sound event. The same actor counts once per action. The Dock starts the spread pattern on each press. In the Bay the index comes from the charge used in the shared slot. The reload times and reserves above are those of the Dock.

### Handling and attachments · revision B

The seven models use the movement profiles in `ShadyportViewHandling.h`, combined with the animations of the existing skeleton. Running and returning to the aim use gradual transitions. There are no new third person clips. The [approved collection](Shipyard/Accessories/index.html#bruma-baixa) is integrated into Dock 07, the Gallery and the Bay.

### Equipping the nine attachments

At Dock 07 choose a model with **1–7**. Use **K** or open **Tab** and click **Attachments**. Select one part per line with the mouse or with the arrows and **Enter**. Each choice is saved in the local profile for that model. **Original** clears a line. **Backspace** resets all three. **Esc** or **K** returns to practice. The models start with the approved look, without the optional parts.

| Family | Common | Epic | Legendary |
|---|---|---|---|
| Sight | Buoy | Lighthouse Keeper | Astrolabe |
| Magazine | Dockside Wrap | Double Stow | Sunset |
| Muzzle | Seashell | Backwash | Low Mist |

The Lighthouse Keeper and the Astrolabe bring the view in further in the game. The Low Mist lowers the volume of the local and remote action. The epic and legendary magazines change only the look. The capacity of each weapon is the maximum. The swap never grants a free charge.

The selection is saved in GameUserSettings, in the Shadyport.Shipyard section. The character communicates it to the server when it enters the game. Each player sees the other's attachments. The server applies the limits of the catalogue. The approved files are in [Models](../Assets/Weapons/Shipyard/Models/Accessories), [Art](../Assets/Weapons/Shipyard/Art/Accessories) and [Content](../Content/Shadyport/Shipyard/Accessories). The importer is [import_shipyard_accessories.py](../Tools/import_shipyard_accessories.py). The gallery documents the design and the local decisions of the study, without writing to the game profile.

The specific checks are in `Tests/Gallery.ps1 -DebugGame -Range -Accessories -FixedStep -Fps 60` and `Tests/Walkthrough.ps1 -DebugGame -Render -Pair -Scenario ViewTest -Accessories -RemoteMotion -CaptureDirectory output/estaleiro-rede`.

To repeat the tests from the root with the updated DebugGame module, use `Tests/Gallery.ps1 -DebugGame -Range -FixedStep -Fps 30` and `Tests/Walkthrough.ps1 -DebugGame -Scenario HandlingTest -Render -NoCapture`. The first also checks the R-880 with the centre unavailable. The second repositions the player and prepares the empty state, sending the remaining commands through the game keys.

### Audio

[Provenance, licences and generation of the studies](../Assets/Weapons/Shipyard/Audio/StudiesFPS/README.md). The two mixes can be selected only for the two models of the trial. The other references are the seven synthesised compositions that already existed. The Dock's distant perspective is a local simulation. In the Bay, the local player hears their own action and the remote event plays the sound only on the other clients.


## History before revision B · captures and results

### Comparing the native captures

The [previous PX9-S](../.artifacts/fps07-original-1280/model-2.png) and the [current PX9-S](../.artifacts/fps07-60/model-2-rest.png) were captured at 1280 × 800 at Dock 07. The previous version had moving plates. The new one uses fixed plates. The files show the difference in hands and framing, without claiming to compare the score.

In the check without sound or name, compare the [MK4-A](../.artifacts/fps07-60/blind-1.png) with the [R-880](../.artifacts/fps07-60/blind-3.png). The left button acts for one commanded second from the initial position. Compare what happens to plates 02, 03 and 04. The MK4-A emits seven events and the R-880 one. The result of three plates knocked down can be the same on both, because on the MK4-A the same plate comes back up. That is why events, plates and times are now counted separately.

| Model | Normal view | Aim | Action | Reload | Run | Other player |
| --- | --- | --- | --- | --- | --- | --- |
| 1 · MK4-A | [Idle](../.artifacts/fps07-60/model-1-rest.png) | [ADS](../.artifacts/fps07-60/model-1-ads.png) | [Kick](../.artifacts/fps07-60/model-1-action.png) | [Partial](../.artifacts/fps07-60/model-1-reload.png) | [Stride](../.artifacts/fps07-60/model-1-run.png) | [Bay](../.artifacts/fps07-pair/Remote-1.png) |
| 2 · PX9-S | [Idle](../.artifacts/fps07-60/model-2-rest.png) | [ADS](../.artifacts/fps07-60/model-2-ads.png) | [Kick](../.artifacts/fps07-60/model-2-action.png) | [Partial](../.artifacts/fps07-60/model-2-reload.png) | [Stride](../.artifacts/fps07-60/model-2-run.png) | [Bay](../.artifacts/fps07-pair/Remote-2.png) |
| 3 · R-880 | [Idle](../.artifacts/fps07-60/model-3-rest.png) | [ADS](../.artifacts/fps07-60/model-3-ads.png) | [Kick](../.artifacts/fps07-60/model-3-action.png) | [Partial](../.artifacts/fps07-60/model-3-reload.png) | [Stride](../.artifacts/fps07-60/model-3-run.png) | [Bay](../.artifacts/fps07-pair/Remote-3.png) |
| 4 · AWX | [Idle](../.artifacts/fps07-60/model-4-rest.png) | [ADS](../.artifacts/fps07-60/model-4-ads.png) | [Kick](../.artifacts/fps07-60/model-4-action.png) | [Partial](../.artifacts/fps07-60/model-4-reload.png) | [Stride](../.artifacts/fps07-60/model-4-run.png) | [Bay](../.artifacts/fps07-pair/Remote-4.png) |
| 5 · KA-47 | [Idle](../.artifacts/fps07-60/model-5-rest.png) | [ADS](../.artifacts/fps07-60/model-5-ads.png) | [Kick](../.artifacts/fps07-60/model-5-action.png) | [Partial](../.artifacts/fps07-60/model-5-reload.png) | [Stride](../.artifacts/fps07-60/model-5-run.png) | [Bay](../.artifacts/fps07-pair/Remote-5.png) |
| 6 · MX7 | [Idle](../.artifacts/fps07-60/model-6-rest.png) | [ADS](../.artifacts/fps07-60/model-6-ads.png) | [Kick](../.artifacts/fps07-60/model-6-action.png) | [Partial](../.artifacts/fps07-60/model-6-reload.png) | [Stride](../.artifacts/fps07-60/model-6-run.png) | [Bay](../.artifacts/fps07-pair/Remote-6.png) |
| 7 · GR-12 | [Idle](../.artifacts/fps07-60/model-7-rest.png) | [ADS](../.artifacts/fps07-60/model-7-ads.png) | [Kick](../.artifacts/fps07-60/model-7-action.png) | [Partial](../.artifacts/fps07-60/model-7-reload.png) | [Stride](../.artifacts/fps07-60/model-7-run.png) | [Bay](../.artifacts/fps07-pair/Remote-7.png) |

### Excerpts from the Unreal mixer

Each excerpt starts with the selection of the model, followed by an isolated action, continuous press, reload and swap to the PX9-S. The synthesised reference keeps the same treatment in both environments. The environment differences apply to A and B. The full sound is in [range.wav](../.artifacts/fps07-live/range.wav) and the first part with the seven models in [models.wav](../.artifacts/fps07-live/models.wav).

| Model | Environment | Reference | Study A | Study B |
| --- | --- | --- | --- | --- |
| MK4-A | Interior | [Synthesis](../.artifacts/fps07-live/MK4-A-Ref-In.wav) | [A](../.artifacts/fps07-live/MK4-A-A-In.wav) | [B](../.artifacts/fps07-live/MK4-A-B-In.wav) |
| MK4-A | Exterior | [Synthesis](../.artifacts/fps07-live/MK4-A-Ref-Out.wav) | [A](../.artifacts/fps07-live/MK4-A-A-Out.wav) | [B](../.artifacts/fps07-live/MK4-A-B-Out.wav) |
| R-880 | Interior | [Synthesis](../.artifacts/fps07-live/R-880-Ref-In.wav) | [A](../.artifacts/fps07-live/R-880-A-In.wav) | [B](../.artifacts/fps07-live/R-880-B-In.wav) |
| R-880 | Exterior | [Synthesis](../.artifacts/fps07-live/R-880-Ref-Out.wav) | [A](../.artifacts/fps07-live/R-880-A-Out.wav) | [B](../.artifacts/fps07-live/R-880-B-Out.wav) |

### Scope of the tests

At the Dock, the trial uses the controller events and checks the assembly on the skeleton, the identity of the mesh, the consumption per action, the state halfway through and at the end of the reload, the conservation of the sum and the cancellations. It exercises the full charge, the empty reserve and the repetition of R. It checks the return time of the aim, the projection of the central plate to one pixel from the centre and the clearance of the model's box. It also checks the visual kick, the creation of tracers and the switching between Lighthouse, Tide and no charm.

The networked ViewTest checks replicated selection, partial magazines unchanged and the remote mesh attached to the hand socket. The other player's charge is only inspected on the server. The `-RemoteMotion` option adds twelve samples of the PX9-S in third person on the client. The host plays without audio and the client records the Bay mix with `-WithAudio`. The approval of contact, materials, textures and sound belongs to the player.

### How to repeat

From the root in PowerShell, use the options below for the DebugGame module. The audio check requires Python with NumPy and pyloudnorm. The remote comparison also uses SciPy. The trial with recording already runs the measurement. The Python command lets you repeat it afterwards. The tests write the Dock's images and sound to the given folder. To compare the limits, repeat the practice command with different folders and change `-Fps`, `-Width`, `-Height` and `-RangeFov`.

```powershell
$destino = New-Item -ItemType Directory -Force -Path output/revisao-doca
.\Tests\check.ps1
.\Tests\Gallery.ps1 -DebugGame -Range -WithAudio -CaptureDirectory $destino.FullName -Fps 60 -Width 1280 -Height 800 -RangeFov 84
python -B Tests/measure_range.py $destino.FullName
.\Tests\Gallery.ps1 -DebugGame
.\Tests\Walkthrough.ps1 -DebugGame -Scenario ViewTest -Render -CaptureDirectory $destino.FullName
.\Tests\Walkthrough.ps1 -DebugGame -Scenario ViewTest -Pair -Render -CaptureDirectory $destino.FullName
.\Tests\Walkthrough.ps1 -DebugGame -Scenario ViewTest -Pair -RemoteMotion -Render -WithAudio -LagMs 60 -CaptureDirectory $destino.FullName
.\Tests\Walkthrough.ps1 -DebugGame -Scenario Duel -Pair
.\Tools\Shadyport.ps1 Live -Range -RangeModel 2
```

## Technical validation matrix

**P** means passed, **F** failed and **T** to test. The class is a game hypothesis. Each result is valid for the test described above. The artistic approval of the seven models in motion and of the sound proposals is pending. The designs keep their previous approval.

| Model | Class | Click | Hold | Hands¹ | Partial | Empty | Interruption | ADS | Recoil | Audio² | Tracers | Attachments | Network³ |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| MK4-A | Continuous rifle | P · 1 | P · repeats | P | P | P | P | P | P | P · A/B | P | P | P |
| PX9-S | Compact | P · 1 | P · 1 | P | P | P | P | P | P | P · ref. | P | P | P |
| R-880 | Spread shotgun | P · 1 | P · 1 | P | P | P | P | P | P | P · A/B | P | P | P |
| AWX | Precision | P · 1 | P · 1 | P | P | P | P | P | P | P · ref. | P | P | P |
| KA-47 | Burst | P · 3 | P · 3 | P | P | P | P | P | P | P · ref. | P | P | P |
| MX7 | Light automatic | P · 1 | P · repeats | P | P | P | P | P | P | P · ref. | P | P | P |
| GR-12 | Charge | P · 0 | P · 1 | P | P | P | P | P | P | P · ref. | P | P | P |

1. Hands covers the connection to the skeleton and sampled poses. **T** for the continuity of every frame, including possible finger intersections, and for the remote transitions of the other six models. On the PX9-S, samples of the action and of three reload phases were reviewed on the client. The independent review flagged the closeness of the PX9-S support hand as a point of aesthetic attention. The old image showed the model resting on blocks. The new set uses articulated hands on the same skeleton as the Bay.
2. Audio covers loading, triggering and capture in the engine. **T** for proposals with recordings on the five models that keep the synthesised reference and for simultaneous listening on two Bay clients. On the PX9-S the mix of the client observing the host was heard. The A/B trial uses swap, isolated action, continuous press, reload and exit. The first selection of the MK4-A may start directly on the isolated action because it was already equipped.
3. Network covers selection, remote socket and conservation of the charge in two processes. On the PX9-S it also includes remote movement and audio. **T** for a full session with latency and losses, for trials with seven reserves in a match and for blind human recognition. The seven reserves are only implemented in practice.

## Diagnosis and decision

The previous practice treated the seven models with the same event per click, kept a score and had no reload state. The images of the models changed, but the previous check could pass without ever comparing the responses to a continuous press. R reset the score. The glove was made of separate volumes, the right button changed the field of view and the drawing on screen, and the seven WAVs came from the synthesis generator.

In the Bay, `bCompact` distinguishes two game slots. `Charge` belongs to the equipped main weapon. `SpareCharge` belongs to the PX9-S. They are magazines replicated to their respective owner. `SyncMagazines` stores the bullets in the item itself (`Loaded`) and `TakeFieldAmmo` removes them from the backpack at the end of the cycle. The presentation uses the same catalogue, socket, skeleton and base animations.

The centre of the camera stays stable in practice. The kick and the return are applied to the set of hands and model and to the cursor gap. The aim brings the model closer and recentres it below the plate, with a digital marker. The AWX still has the opaque lens in the original mesh. The magnification does not simulate a transparent optical lens. The Dock reuses the contact work of the physics team, including the samples of four materials outside the lanes. The original finishes and textures were kept.

## Results of 12 December

The DebugGame build 7707 of ShadyportEditor has SHA-256 `2A6E3720E2E72A0ED844ED6E1CA5EB17C3C07393A2C47A4BD85002EE32CB260A`. [check.ps1](../.artifacts/fps07-check.log), the [Gallery, step 74](../.artifacts/fps07-gallery2.log), the [solo ViewTest, step 12](../.artifacts/fps07-solo.log), the [ViewTest in two processes, steps 8 and 8](../.artifacts/fps07-testPair.log) and the [Duel, steps 6 and 8](../.artifacts/fps07-duel.log) passed. The Gallery first failed at step 49 because Unreal's Multiprocess mode suppresses the writing of configuration. The trial passed after isolating the temporary profile and allowing it to be written in that process.

### Game pace

| Test | Window and initial field of view | Sampled frames | Average on the game clock | MK4-A and R-880 press | Events | Plates knocked down |
| --- | --- | --- | --- | --- | --- | --- |
| [Limit 30](../.artifacts/fps07-30/range-test.log) | 1152 × 720, 94° | 1348 | 23.01 FPS | 1.006 and 1.013 s | 7 and 1 | 2 and 3 |
| [Limit 60 with audio](../.artifacts/fps07-60/range-test.log) | 1280 × 800, 84° | 6476 | 57.31 FPS | 1.008 and 1.002 s | 7 and 1 | 3 and 3 |
| [Limit 120](../.artifacts/fps07-120/range-test.log) | 960 × 600, 104° | 2020 | 33.93 FPS | 1.293 and 1.022 s | 7 and 1 | 3 and 3 |
| [Simulation 30](../.artifacts/fps07-fixed30/range-test.log) | 960 × 540, 84° | 1742 | 30 Hz | 1.000 and 1.000 s | 7 and 1 | 3 and 3 |
| [Simulation 60](../.artifacts/fps07-fixed60/range-test.log) | 960 × 540, 84° | 3407 | 60 Hz | 1.000 and 1.000 s | 7 and 1 | 3 and 3 |
| [Simulation 120](../.artifacts/fps07-fixed120/range-test.log) | 960 × 540, 84° | 6804 | 120 Hz | 1.000 and 1.000 s | 7 and 1 | 3 and 3 |

The three limits use the number of frames divided by the sum of the game intervals without pause. There were other builds and instances in parallel. The 120 FPS check had a drop during the MK4-A press. The one-second command has an internal limit, but the release was read 293 ms later. At 30 FPS the central plate rearmed in time for two hits. The resolutions, the audio and the machine load varied. These numbers do not measure the maximum capacity of the graphics card.

To isolate the rate of fire, the second series uses the engine's fixed step without audio, with everything else constant. The three tests passed step 109. In all of them, on the first frame from 70 ms onwards the MK4-A knocked down only the central plate and the R-880 also knocked down the two neighbouring ones. The captures of [aim, reload, idle and run in 16:9](../.artifacts/fps07-fixed120/review.jpg) follow the order of the seven models.

```powershell
foreach ($hz in 30,60,120) {
    $pasta = New-Item -ItemType Directory -Force -Path "output/doca-fixa-$hz"
    .\Tests\Gallery.ps1 -DebugGame -Range -CaptureDirectory $pasta.FullName -FixedStep -Fps $hz -Width 960 -Height 540 -RangeFov 84
}
```

### Mix and listening

The [final check with audio](../.artifacts/fps07-live/range-test.log) passed step 168 with the joint module 7193, SHA-256 `CFA89C999EDD2525AA7FEAE0A427B080FFFEA34C0E65B57F795363271D1166C3`. The limit was 60 FPS at 1280 × 800 and 84°. 57.22 FPS were measured on the game clock over 6463 frames. The MK4-A emitted seven events in 1.004 s. The R-880 emitted one in 1.000 s. The game window open on the PX9-S loaded module 7707 and the same audio resources. Both versions ran the FPS check.

| LUFS of the isolated action | Reference | A | B | A/B difference |
| --- | --- | --- | --- | --- |
| MK4-A interior | −31.37 | −31.90 | −31.91 | 0.01 LU |
| MK4-A exterior | −31.37 | −31.90 | −31.86 | 0.04 LU |
| R-880 interior | −31.92 | −31.91 | −31.90 | 0.01 LU |
| R-880 exterior | −31.92 | −31.92 | −31.90 | 0.02 LU |

The [mixer CSV](../.artifacts/fps07-live/mix.csv) records LUFS over 1.25 s aligned to the attack, LUFS of the full sequence and sample peak. The largest difference from the reference in the isolated action was 0.54 LU. The difference between the full sequences A and B reaches 1.00 LU. The highest peak of the twelve excerpts was −8.93 dBFS. The output recorded two buffer underrun warnings in the mixer, one in the first part and another during the exterior R-880 B. The twelve excerpts are at least five seconds long. An earlier recording with cuts was excluded and prompted the duration test.

I listened to the twelve excerpts captured by the engine in a mono reduction at 16 kHz. The reference sounds short and uniform. On the MK4-A, A leaves a more present tail between events, B separates each attack better. On the R-880, A has more resonance right after the attack, B leaves more room for the reload clasp. The last swaps to the PX9-S return to the synthesised signal. This listening does not assess the stereo image, the positioning between players or the response of your headphones. The choice of direction remains open.

### Shortcut and network

The optional shortcut `Tools/Shortcuts/Shadyport Campo de Treino.lnk` runs `Tools/Shadyport.ps1 Live -Range` with UE 5.9. With Dock 07 DebugGame running, the shortcut gives focus to the existing session and states the module the process loaded. A new session starts with the MK4-A or with the requested model. The root manifest may change during a build of another workstream.

The [repetition in two processes with a configured latency of 60 ms](../.artifacts/fps07-lag.log) passed step 8 on both sides, with 13 and 4 charges in the seven swaps. The PktLag parameter was confirmed on the server. Round-trip time was not measured. The [remote view](../.artifacts/fps07-lag/review.jpg) and the [aim trial at 74°](../.artifacts/fps07-shortcut/review.jpg) use module 8414, SHA-256 `9961230A81AF75852BB09BDED91C43CBD9012A9A12E58E0523F02BA2DB31A845`. The check at 74° passed step 109. The network test does not inject packet loss.

The final repetition of the Dock at 30 Hz and 960 × 540 passed step 109. The engine log and the initial hash of the check confirm module 8417, SHA-256 5E5AD380DF981FC71D08B372054CE0DF85BB0BB0B8DC91FDCE1852DAC984E6E6. The test only certifies the launcher's hash when the loaded module matches the one expected before startup. The player's window stayed on module 7707.

### PX9-S moving on the client · 12 December

The DebugGame module 8854, SHA-256 `7F5F3975117D14B5847ED797026571B8BF378082CE8F569556A0DAECE241E623`, passed steps 8 on the host and 20 on the client [without additional latency](../.artifacts/fps07-motion8854-zero/motion.log) and [with a PktLag of 60 ms](../.artifacts/fps07-motion8854/motion.log). The seven selections kept 13 and 4 charges. Only then did the PX9-S transitions begin.

In the [twelve samples](../.artifacts/fps07-motion8854/review.jpg), walking at 560 and running at 860 units per second use the same cycle. The host entered and left the close view. The client kept the idle pose during that transition and the action. The reload advanced over three samples and returned to idle. The support hand looks detached while running. The side perspective and the occlusions do not allow intersections between samples to be ruled out.

The client received one event from the other player per trial. The comparison with the PX9-S reference found one dominant occurrence [without additional latency](../.artifacts/fps07-motion8854-zero/RemoteMix.wav) and [with 60 ms configured](../.artifacts/fps07-motion8854/RemoteMix.wav), with peaks of −26.25 and −26.02 dBFS. The test rejected silence and an overlaid copy offset by one second. The analysis ignores peaks less than 100 ms from the maximum and may not distinguish very close duplications.

The position of the sound in the recording exceeded by 214 and 247 ms the time elapsed until the event was observed on the client. The recording and game clocks are distinct. It remains to isolate the effect of the engine queues and to measure the synchronisation at the physical output. No induced losses, no spatial assessment and no measurement of round-trip time.
