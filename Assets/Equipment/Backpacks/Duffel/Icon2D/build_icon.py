"""Cuts out the bag drawing with the approved weapon generator: concept.png -> T_Duffel_Icon2D.png (inventory)
and T_Duffel_<rarity>.png, the card for each tier for the shop and the Administrator Menu (0 Common, 1 Uncommon, 2 Rare,
3 Epic, 5 Legendary), in the Shadow variation and centred like the pouch. 256 px."""
import sys
from pathlib import Path

from PIL import Image

AQUI = Path(__file__).resolve().parent
sys.path.insert(0, str(AQUI.parents[2] / 'Weapons/Icons2D'))
import build_weapon_cards as armas



def centrar(obj, W, H, *_):
    s = min(W * .86 / obj.width, H * .86 / obj.height)
    w, h = round(obj.width * s), round(obj.height * s)
    return obj.resize((w, h), Image.LANCZOS), (W - w) // 2, (H - h) // 2


armas.colocar = centrar
obj = armas.preparar_arma(armas.recortar(str(AQUI / 'concept.png')), 0)
v = next(v for v in armas.VARIANTES if v['id'] == 'sombra')
for i, r in enumerate(armas.RARIDADES):
    if r['id'] == 'covert':   # no tier uses Covert
        continue
    carta = armas.moldura(armas.compor(*armas.MESTRE_Q, obj, r, v, True, False), r, v, False)
    armas.reduzir(carta, (256, 256)).convert('RGB').save(AQUI / f'T_Duffel_{i}.png', optimize=True)
s = 256 * .96 / max(obj.size)
obj = obj.resize((round(obj.width * s), round(obj.height * s)), Image.LANCZOS)
tela = Image.new('RGBA', (256, 256), (0, 0, 0, 0))
tela.alpha_composite(obj, ((256 - obj.width) // 2, (256 - obj.height) // 2))
tela.save(AQUI / 'T_Duffel_Icon2D.png', optimize=True)
