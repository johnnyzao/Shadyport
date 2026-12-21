# Thief · revision 02 under assessment

[Six views](thief-02.png) · [Heads](faces.png) · [PNGs in a ZIP](Thief-02.zip)

The base is [the sheet approved for correction](../adjust-7-0.43.png). The local FLUX.1-schnell Q3_K_S on CUDA generated regions of the sheet with masks. The composition keeps the original front face, verified by pixel comparison in the box (88,10)–(199,154). The guide uses the same profile mirrored for the opposite side and adjusts the copper and the hems. The back view uses the legs from the first pass, without embroidery. The finish uses only the sleeve areas from the last pass.

## Repeat in PowerShell 7 from this folder

Use the [local installation](../../LOCAL.md). In a copy without the output renders, run the montage scripts in separate processes so that the classes load once. The arguments of generate.ps1 give the seed, strength, steps and guide name. The script contains the prompt, Euler, CFG 1 and the masks for 1728 × 704.

```powershell
pwsh -File base.ps1
./generate.ps1 7 0.52 10 base
pwsh -File uniform.ps1
./generate.ps1 7 0.45 11 uniform
pwsh -File fabric.ps1
pwsh -File shoulders.ps1
./generate.ps1 19 0.62 9 shoulders
./finish.ps1
```

The remaining hypotheses were discarded because of letters on the sleeves (base 7, uniform 58), a lost strap (volume 23), text next to the feet (volume 41), incoherent details on the bag (base 23) or stains on the sleeves (fabric 11). The name gives the strength. Respective steps 10, 10, 9, 10, 9 and 7. Volume uses volume.ps1 and fabric uses fabric.ps1.

The bag is hidden from the front and in the front three-quarter. The rotation of the torsos improved, but the feet and the pelvis turn less. The collar, the seams, the knot and the sneakers still vary slightly. The side faces are approximations. Awaiting the player's assessment before 3D.
