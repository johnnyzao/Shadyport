# Thief · six views for review

The player chose the left-hand face of [local-pair-23](../local-pair-23.png) and the clothing of the [profile](../rotation-7-profile-chosen.png) and the [rear three-quarter](../rotation-7-back-chosen.png), with the narrow stripe of [local-trio-41](../local-trio-41.png). The scarf is at rest. The directions of the profiles say where the nose points in the image.

## Reproduction

Use PowerShell 7 in the folder of this file and the [local installation](../LOCAL.md). The guide, pose, final and ajuste PNGs without a number are conditioning montages, not renders. The scripts of the same name rebuild the montages from the PNGs in the parent folder. They also use local-rosto-23 for angles of the head and local-seis-58 for the profile facing right. The front face is placed directly in the guide and protected during diffusion by a mask. FLUX reconstructs the remaining angles by approximation.

FLUX.1-schnell Q3_K_S, CUDA, Euler, CFG 1, 1728 × 704. The name of each render contains the montage, the seed and the strength. The prompt is in flux.ps1. The commands preserve existing renders.

```powershell
./flux.ps1 23 0.52 9 guide
./flux.ps1 41 0.41 11 guide
./flux.ps1 58 0.48 10 pose
./flux.ps1 7 0.43 11 pose
./flux.ps1 7 0.43 11 final
./flux.ps1 31 0.45 10 final
./flux.ps1 7 0.43 11 ajuste
```

## Triage

- guide 23 and 41 leave the hands in the pockets, an extra side pouch and stains on the background.
- pose 58 alters the scarf and the hair colour. Pose 7 adds a hood.
- final 31 leaves a reflection on the front and turns the head in the back view. Final 7 comes close on the face and the bomber jacket, but omits the strap in the profiles and the knot at the nape.
- [Adjustment 7](adjust-7-0.43.png) is the selection for review. It shows the protected face, the narrow stripe, the strap in the profiles and the knot from behind. The hair is redder away from the front, the emblems vary and embroidery appears on the legs in view 5. The bag came out small. The torso turns little in views 2 and 6 and the arms stay close to the body.

To extract the six PNGs again without resizing, run `./split.ps1 adjust-7-0.43.png`. The [ZIP](Thief-six-views.zip) includes the sheet and the six crops. Wait for the player's approval before 3D.

[Revision 02 with a larger bag, copper hair and corrected hems](revision-02/README.md) under assessment.
