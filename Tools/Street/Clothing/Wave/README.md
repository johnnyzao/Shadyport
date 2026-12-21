# Wave · Wardrobe face accessory

![Approved concept](concept.png)

The Wave takes the place of the fabric mask and can be combined with the jacket. The game only shows the option when it finds the local mesh. The simplified relief and the proof materials were approved in the Wardrobe. The piece is not equipped in a match.

## Local reconstruction

The public repository includes the recipe, the concept, the integration and the tests. It does not include the body, derived meshes or licensed packages. Consult [Street](../../../../Assets/Characters/Models/Street/README.md) and the [clothing fit](../HANDOFF.md). Use Blender 4.5 on the PATH, Python 3.13 with NumPy, SciPy and trimesh 5.2.0. SK_Street_M.fbx is needed in Assets/Characters/Models/Street/fbx/.

In the root, run the following command to generate the piece in a new folder in output/, reopen the FBX file and check the static contacts.

```powershell
python Tools/Street/Clothing/Wave/build.py
```

To install, confirm that you already have the Street bodies, the original mask, the jacket and M_StreetFit in Unreal 5.9. With the project compiled in Development, the option --install repeats the construction and saves only the local Wave resources in /Game/Shadyport/People/Street/Clothing/Wave. It replaces the meshes of the same name and reuses existing materials. Follow the project's editing coordination.

```powershell
python Tools/Street/Clothing/Wave/build.py --install
python Tools/RunTest.py -n 1 -- Tests/StreetWardrobe.ps1
```

Confirm ONDA PASS True in ue.log and check the [Wave captures](../../../../Skills/shadyport-wardrobe/references/proof.md). The test of the previous set can also pass without the Wave installed. In the approved reference there were 47 steps in the Wardrobe. The Blender reconstruction has 10 028 triangles and passed 40 male combinations without intersection with the body in the bind pose. The measurement excludes separate hair and animation.
