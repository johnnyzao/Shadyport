# Shadyport shared materials

Search by use or name with `rg -i "asphalt|tarmac" Assets/Shared/Materials/README.md`. Open the folder from the link or look up the paths and hashes in the [JSON catalogue](catalog.json). Before creating a texture, test the closest base at game scale. First try an instance with an adjustment of colour, roughness, scale or mask. If a surface is missing, record the gap and add the new family with origin, licence, scale, recipe, channels and hashes. Preserve the previous versions.

## Dock 07

Sets approved for reuse on 20 December 2026. The scale is the projection width in the scene, in metres. The configuration of each map in Unreal still requires validation.

| Material and folder | Use and search | Scale (m) | Origin |
|---|---|---:|---|
| [Tarmac](Dock07/road/) | asphalt road floor | 3 | [Poly Haven · asphalt_02](https://polyhaven.com/a/asphalt_02) · CC0 |
| [Cobbled pavement](Dock07/sidewalk/) | sidewalk paving stone | 2 | [Poly Haven · cobblestone_floor_04](https://polyhaven.com/a/cobblestone_floor_04) · CC0 |
| [Granite of the kerbs and balconies](Dock07/stone/) | light stone kerb balcony | 0.8 | Procedural · sources.py + VTD |
| [Render](Dock07/wall/) | facade wall stucco | 3 | [Poly Haven · plastered_wall](https://polyhaven.com/a/plastered_wall) · CC0 |
| [Light mouldings and sills](Dock07/ivory/) | light stone masonry window moulding | 1.5 | [Poly Haven · plastered_wall](https://polyhaven.com/a/plastered_wall) · CC0 |
| [Window frames and painted skirting](Dock07/navy/) | window blue metal frame | 1 | VTD · painted steel |
| [Window glass](Dock07/glass/) | window pane opaque | 1.6 | Procedural · sources.py + VTD |
| [Gate](Dock07/gate/) | garage sheet metal | 2 | VTD · painted steel |
| [Street lamp, railings and pipes](Dock07/lamp/) | post guard rail pipe iron | 1 | VTD · painted steel |
| [Steel of the fittings](Dock07/steel/) | handle clamp metal stainless | 1 | Procedural · sources.py + VTD |
| [Yellow paint of the bollards](Dock07/paint/) | bollard post yellow | 1 | VTD · painted steel |
| [Yellow line](Dock07/stripe/) | road marking stripe road | 1 | Procedural · sources.py + VTD |
| [White markings](Dock07/white/) | road marking stripe road | 1 | Procedural · sources.py + VTD |
| [Awning canvas](Dock07/ochre/) | fabric awning orange | 0.55 | Procedural · sources.py + VTD |
| [Rubber](Dock07/rubber/) | tyre seal | 1 | Procedural · sources.py + VTD |
| [Diffuser](Dock07/light/) | light fixture lamp | 1 | Procedural · sources.py + VTD |

## How to reuse

- All the Dock 07 maps are 1024 × 1024. Use `basecolor` in sRGB and the data in linear mode. For Unreal use `dx` directly. For Blender and glTF use the OpenGL `normal`. Do not invert the green of `dx` again.
- In `orm`, R is occlusion, G roughness and B metallic. The separate channels `roughness` and `metallic` are alternatives. Avoid importing duplicates.
- The render and the sills use the same base with different parameters. The tarmac blends two projections to disguise the repeated crack. The glass is opaque and receives a gradient. The five proposals vary parameters of the scene. See the nodes and values in [render.py](Dock07/Sources/render.py).

## Provenance

The maps are standalone. The recipes in each folder and the [sources](Dock07/Sources/) document the study of 20 December 2026. The original scripts assume the working structure of Dock 07, including the Blender scene for the renders. Run them only in a working copy. For the procedural bases use [sources.py](Dock07/Sources/sources.py) with NumPy, Pillow and SciPy. To compose, put the recipe, the corresponding sources and the flat plane in the working directory of [VibeTextureDesigner 0.1.0](https://github.com/ViniCortez/VibeTextureDesigner/tree/cd2ed2f5855dc8ad30f9e803f1d6fb8758ac8a28) (MIT). The three Poly Haven scans are CC0 1.0, with URLs and source files in the JSON files of Fontes. The remaining materials were prepared in the project.

See [material rules](../../../Docs/Rules/Assets.md#texturas-pbr-com-vibetexturedesigner).
