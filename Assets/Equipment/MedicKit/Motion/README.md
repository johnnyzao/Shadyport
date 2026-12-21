# MedicKit · 01 Costelas

The chosen proposal uses five seconds at 60 Hz. The gesture is in three blocks of 301 poses with the final frame included, for idle, run and sprint. Reading by normalised phase makes it possible to extend the same gesture to 5.5 seconds.

## Reproduce

In the project root, with Node.js, Playwright and Google Chrome installed, run `node Tools/Atelier/BakeMedicKit.cjs --check`. Without `--check`, the command writes `Assets/Characters/Motion/MedicKit.bin`, which the [converter](../../../Characters/Motion/README.md) passes to the game. The script uses the local resources of `.runtime/previews/gesto-11/`, including the same Thief as the preview, without opening Unreal or consulting external services.

The file `medkit.js` is the module of the approved preview. The recorder evaluates only the models and the pose functions in Chrome. It always uses `sample(0, mode, t)`. The editable reference animation from Clay is in `MedicKit.usda` and the table of designed poses in `clay.json`. The preview solves the contacts on the skin after blending with the cycles of `gasp.json`, extracted from `LocomotionGASP.bin` for the Thief. The reference pose of the study skeleton is in `reference.json`. The GLB in `props/` is the exact version of the case used in the study.

The PSTB format is described at the beginning of `BakeMedicKit.cjs`. The axes go from Three.js to Unreal by (X, Z, Y), in centimetres. The X reflection of the case and of the lid is in the imported geometry. The lid rotates on the local hinge (0, −9.5, 2.5) cm. The wrapper follows the compress with the same pivot. The rotations of spine, neck and head are local deltas applied on the right. All the other recorded rotations are absolute locals.

The recorder recomposes bones and props with the single-precision values and checks times and visibility. This check measures the fidelity of the file to the proposal. The anatomy, the contacts in motion and the transitions in Unreal require trials of their own.
