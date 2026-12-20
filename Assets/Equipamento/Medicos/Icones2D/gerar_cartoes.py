"""Generate the medical cutouts and neutral Sombra cards from the approved concepts.

python Assets/Equipamento/Medicos/Icones2D/gerar_cartoes.py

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
pipeline_path = PROJECT / "Assets/Equipamento/Municoes/Icones2D/gerar_cartoes.py"
spec = spec_from_file_location("sombra", pipeline_path)
sombra = module_from_spec(spec)
spec.loader.exec_module(sombra)
Image = sombra.Image
# ShadyportTrade ids: Posto 17, Seringa 20, Pills 21.
FIELD = {"posto": 17, "seringa": 20, "pills": 21}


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


for item in ("posto", "pills", "seringa"):
    concept = HERE / "conceitos" / f"{item}.png"
    cutout = sombra.recortar(escurecer_chao(concept) if item == "posto" else concept)
    obj = sombra.preparar_objeto(cutout)
    card = sombra.compor_sombra(obj)
    for size in sombra.TAMANHOS:
        for folder, image in (
            ("recortes/quadrado", sombra.quadrado_transparente(obj, size)),
            ("cartoes/sombra", card.resize((size, size), Image.Resampling.LANCZOS).convert("RGB")),
        ):
            target = HERE / folder / f"{item}_q{size}.png"
            target.parent.mkdir(parents=True, exist_ok=True)
            image.save(target)
    (HERE / "recortes").mkdir(exist_ok=True)
    cutout.save(HERE / "recortes" / f"{item}.png")
    # The grid and the hotbar draw T_Field_<trade id> over their own slot background.
    sombra.quadrado_transparente(obj, 256).save(PROJECT / "Assets/Interface/Inventario" / f"T_Field_{FIELD[item]}.png")
    print(item, cutout.size)
