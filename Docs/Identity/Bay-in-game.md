# The Bay in game · study 02

Historical record. The Baia map, the generator and the Art trial were removed on 20 December 2026. The current cities are in [Two city maps](../OpenBay.md#dois-mapas-de-cidade). The visual direction still serves as a reference.

> **Retired on 17 December 2026.** The player abandoned C2 · Matte clay as the direction of the game. This guide stays only as a historical record. Do not use it as a reference in new work. The new direction is still to be approved and starts with the inventory icons ([Icons](Icons.md)).

The world, the characters and the vehicles follow **C2 · Matte clay**. For the HUD, the approved reference is [**05 · Haze**](HUD.md). The interface leaves the scene in the foreground, with discreet typography and signals tied to what happens on screen.

[Interactive comparison](../../../.runtime/previews/fuga-identidade-02/index.html) · [Source study](Studies.md)

**Approved on 12 December 2026 — C2 · Matte clay.** The reference is the look of the game in motion. These illustrations are concepts. Performance and legibility in Unreal still have to be measured.

The [camera guide](Camera.md) defines the two perspectives on foot, the transition when aiming or firing and the exterior-only view in vehicles. The perspective switch is still to be implemented.

## Three finishes for the same street

| Study | What changes at game distance | What to observe |
| --- | --- | --- |
| [C1 · Faceted](../../../.runtime/previews/fuga-identidade-02/1.png) | Broad planes in hair, roofs and bodywork. Distant houses are reduced to two or three volumes. | The character may look stiff when running. Check the hands close to the camera. |
| [C2 · Matte clay](../../../.runtime/previews/fuga-identidade-02/2.png) | Rounded edges on the bag, the hands and the car. Occasional tile motifs, light walls and soft shadows. | The dark trunk has to stand out from the roof and the street. |
| [C3 · Ink and shadow](../../../.runtime/previews/fuga-identidade-02/3.png) | Two tones of light, dark lines on nearby silhouettes and more contrast on the ground. | Watch the noise of the thin lines in motion and the cost of producing the outlines. |

## Matte clay

Try the soft curves of C2 on the nearby pieces and simplify the background. The hand, the bag and the trunk opening justify more detail than a balcony on the other side of the bay. Keep the scale of the collisions and the proportions of the street. Use blue and white on the facades, mint and coral on the characters, and reserve bright yellow for the bag.

The [pass](../../../.runtime/previews/fuga-identidade-02/4.png) and the [driving](../../../.runtime/previews/fuga-identidade-02/5.png) explore C2. The framings show the throw and the wharf bend. In the game, the catch depends on the real trajectory, the delivery is still made on foot and the ramp has the width defined by the map. The images do not prescribe new rules.

## Application in Unreal

See the [in-game captures](../../../.runtime/previews/fuga-barro-mate/index.html). The characters use the existing skeletons and animations. The clothes and the faces sit on the bones. The Tidal GT keeps the positions of the wheels and the lid. The map keeps 279 solid volumes and groups the decorative scenery into hierarchical instance components, with visibility limits by distance.

To edit the geometry, use Blender in the background with `Tools/clay_meshes.py` and `Tools/tide.py`. The FBX files are in `Assets/Environments/Foz/Models/Clay` and `Assets/Vehicles/Models/Tide`. Run `Tools/import_clay.py` and then `Tools/import_tide.py` through Unreal's Python. The first supplies the M_Clay material. Change the street modules in [clay.py](../../Tools/clay.py) and the collision geometry in [bay.py](../../Tools/bay.py). Compile the editor and regenerate the map with `Tools/Shadyport.ps1 Map`. The `-SceneryOnly` argument of build_baia.py lets you skip the audio imports during visual iterations.

To validate, run `Tests/Walkthrough.ps1 -Scenario Art -Render -CaptureDirectory $pasta` with an existing temporary folder. The test camera follows a runner from each team and visits six places. The `-Executable` option selects the internal executable of the package. The Balcony option uses the normal player camera.

## How to check the weight in the engine

1. Repeat the route Exchange → Balcony → Market → wharf on the same machine and resolution. Use the current camera, with an initial field of view of 94° on foot and the follow camera of [ShadyportCar.cpp](../../Source/Shadyport/Gameplay/Vehicles/ShadyportCar.cpp) in the car. Compare images with the same framing.
2. In the [Bay generator](../../Tools/bay.py), 1 538 of the 1 817 volumes are decorative and without collision. Confirm that the surface tags, the solid volumes and the game points are preserved. Check the visibility limits of the instances and the legibility of the light lines on the avenue.
3. Measure CPU and GPU time, p95 and p99 of the frames and draw calls on alternating routes at 1080p. Avoid collecting times while other instances are using the graphics card. The current garage measurement does not represent the outdoor route.
4. Confirm whether a person can tell the teams apart, locate the bag and predict the catch while running. Repeat in greyscale and with the sound off. Compare the route with the possession and network tests of the same project.
