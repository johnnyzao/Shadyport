# Medkit

The gesture in the game is **Shoulder** (`Shadyport.Medkit 2`, `Content/Shadyport/Motion/ShoulderKit.bin`), with the [PlateKit sound bank](../../Shared/Audio/PlateKit/README.md) and the [reference weapon transition](../../../Docs/Rules/Animation.md#transição-obrigatória-entre-a-arma-e-a-animação). The rest of this page describes the previous study.

## 01 Ribs

Alternative B applies the upper body over the locomotion and attaches the case to the left hand and the compress to the right. The hinge follows the box. The wrapper follows the compress until the bite. The replicated consumption clock gives the phase in both durations. The presentation code leaves the hands free during firing and hides the parts when the gesture is interrupted.

## Compare in the TestZone

At the root, with the Development editor compiled, open the TestZone and use the script in PowerShell.

```powershell
.\Tools\Shadyport.ps1 Live -TestZone
.\Tools\Atelier\Medkit.ps1 B
.\Tools\Atelier\Medkit.ps1 A
```

Without an argument, the script toggles between A and B. With several Live windows, use `-Port` to restrict the switch to one of them. The console variable is `Shadyport.Medkit`, local to each client. To compare the same version over the network, enable it on the observer too.

## Trials

```powershell
node Tools/Atelier/BakeMedicKit.cjs --check
python Tools/RunTest.py -n 1 -- Tests/medkit.py output/medickit-parado --skin
python Tools/RunTest.py -n 1 -- Tests/medkit.py output/medickit-corrida --speed 560 --skin
python Tools/RunTest.py -n 1 -- Tests/medkit.py output/medickit-sprint --speed 850 --heavy --skin
```

Use a new folder per run. The trial forces the clock in the TestZone to capture the pose, check the presence of the four parts and their removal, and measure the skin with `--skin`. It does not exercise the inventory, the server healing or the replication.

## Synchronisation to review

The original Recorte09 files start the opening at 0.220 s. The lid starts to rotate at 0.730 s in the normal heal and at 0.803 s in the long one. The first treatment sound comes before the gauze is taken out. A dedicated sound for the tear is missing and the first press on the ribs happens in silence at 2.610 or 2.871 s. The final fit coincides with the closing sound.

The sources and the reproduction procedures are in [Motion](Motion/README.md) and [Props](Props/README.md).
