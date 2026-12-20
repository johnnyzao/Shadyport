"""Generate the medical cutouts and Sombra cards from the approved concepts.

python Assets/Equipment/Medical/Icons2D/build_cards.py

Reuses the ammunition pipeline (edge unmixing and the neutral Sombra card). The medkit concept was painted on a light
studio floor with a contact shadow: the light floor connected to the border becomes #18181B before the usual cutout.
"""
from importlib.util import module_from_spec, spec_from_file_location
from io import BytesIO
from pathlib import Path

import numpy as np
from scipy import ndimage

HERE = Path(__file__).resolve().parent
PROJECT = HERE.parents[3]
pipeline_path = PROJECT / "Assets/Equipment/Ammo/Icons2D/build_cards.py"
spec = spec_from_file_location("shadow", pipeline_path)
sombra = module_from_spec(spec)
spec.loader.exec_module(sombra)
Image = sombra.Image
# ShadyportTrade ids: MedicKit 17, Syringe 20, Pills 21.
FIELD = {"medickit": 17, "syringe": 20, "pills": 21}


def escurecer_chao(path):
    rgb = np.asarray(Image.open(path).convert("RGB")).astype(np.int16)
    grey = (rgb.max(-1) - rgb.min(-1)) < 26
    bright = rgb.max(-1) > 118
    floor, count = ndimage.label(grey & bright)
    border = set(np.unique(np.concatenate([floor[0], floor[-1], floor[:, 0], floor[:, -1]]))) - {0}
    mask = np.isin(floor, list(border))
    mask = ndimage.binary_opening(mask, iterations=1)
    out = rgb.copy()
    out[mask] = sombra.hexrgb("#18181B")
    buffer = BytesIO()
    Image.fromarray(out.astype(np.uint8)).save(buffer, "PNG")
    buffer.seek(0)
    return buffer


def tile(item, obj, size):
    image = sombra.quadrado_transparente(obj, size)
    if item == "medickit":
        # The ammo template rests on a baseline. Centre the short case in its slot.
        case = image.crop(image.getbbox())
        image = Image.new("RGBA", (size, size))
        image.paste(case, ((size - case.width) // 2, (size - case.height) // 2))
    return image


for item in ("medickit", "pills", "syringe"):
    concept = HERE / "concepts" / f"{item}.png"
    cutout = sombra.recortar(escurecer_chao(concept) if item == "medickit" else concept)
    obj = sombra.preparar_objeto(cutout)
    card = sombra.compor_sombra(obj)
    for size in sombra.TAMANHOS:
        for folder, image in (
            ("cutouts/square", tile(item, obj, size)),
            ("cards/shadow", card.resize((size, size), Image.Resampling.LANCZOS).convert("RGB")),
        ):
            target = HERE / folder / f"{item}_q{size}.png"
            target.parent.mkdir(parents=True, exist_ok=True)
            image.save(target)
    (HERE / "cutouts").mkdir(exist_ok=True)
    cutout.save(HERE / "cutouts" / f"{item}.png")
    # The grid and the hotbar draw T_Field_<trade id> over their own slot background.
    tile(item, obj, 256).save(PROJECT / "Assets/Interface/Inventario" / f"T_Field_{FIELD[item]}.png")
    print(item, cutout.size)

# Apply the unique Legendary treatment after updating the cutout.
import runpy
runpy.run_path(str(PROJECT / "Tools/build_supply_icons.py"))
