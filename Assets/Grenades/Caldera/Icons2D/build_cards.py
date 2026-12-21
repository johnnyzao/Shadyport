"""Generate Caldeira cutouts and neutral Sombra cards from the supplied concepts."""
from importlib.util import module_from_spec, spec_from_file_location
from pathlib import Path

HERE = Path(__file__).resolve().parent
PROJECT = HERE.parents[3]
pipeline_path = PROJECT / "Assets/Equipment/Ammo/Icons2D/build_cards.py"
spec = spec_from_file_location("sombra", pipeline_path)
sombra = module_from_spec(spec)
spec.loader.exec_module(sombra)

for item in ("mist", "tremor", "glare", "kelp"):
    cutout = sombra.recortar(HERE / "concepts" / f"{item}.png")
    obj = sombra.preparar_objeto(cutout)
    card = sombra.compor_sombra(obj)
    for size in sombra.TAMANHOS:
        for folder, image in (
            ("cutouts/square", sombra.quadrado_transparente(obj, size)),
            ("cards/shadow", card.resize((size, size), sombra.Image.Resampling.LANCZOS).convert("RGB")),
        ):
            target = HERE / folder / f"{item}_q{size}.png"
            target.parent.mkdir(parents=True, exist_ok=True)
            image.save(target)
    cutout.save(HERE / "cutouts" / f"{item}.png")
    print(item, cutout.size)
