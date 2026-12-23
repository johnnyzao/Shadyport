# Broken display glass

`M_BrokenGlass`, the material of the panes that `ShadyportGlass.cpp` cuts into pieces at the point of the blow. Used by the glass display (11), the jewelry counter (12) and the pharmacy cabinet (17). Made in code, without images and without paid operations. Look not yet seen in the game.

- One mesh per broken pane. The whole fall runs in the vertex shader, with no physics, particles or work per frame.
- The speeds, the spin and the landing time of each shard travel in six UV channels. `import_glass.py` lists them. Change the two files together.
- `BrokeAt` is the world time of the break and `Crack` the radius of the first blow, in cm.
- The sounds are in [Glass](../../../Shared/Audio/Glass/README.md).
- No shadow and no collision. Hidden beyond 30 m.

```powershell
powershell -File Assets/Environments/Interiors/BrokenGlass/import.ps1 material
python Tests/smash.py
```
