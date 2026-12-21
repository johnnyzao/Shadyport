# Source motion

Approved clips, exactly as the `Tools/Atelier/Bake*` exporters write them. They are built on `Tools/Atelier/StudyRig.json`, the study rig. The game does **not** read this folder.

The game reads `Content/Shadyport/Motion`, which holds the same clips converted to `SK_Driver`, the skeleton with Raven's proportions. After changing a clip here, convert again:

```powershell
$env:SHADYPORT_GESTURE11_REF = "$PWD/output/driver.json"
& 'E:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' "$PWD/Shadyport.uproject" -run=pythonscript "-script=$PWD/Tools/Atelier/Gesture11Ref.py" -NullRHI -unattended -NoLiveCoding -multiprocess
python -B Tools/Atelier/RetargetDriver.py --new output/driver.json
```

The converter fixes the pelvis height, the pace of the steps, the hand contacts, the pill toss and the cash. Do not edit the results by hand. `output/driver.json` comes from a licensed pack and stays out of Git.
