"""Recorte e cartões de raridade do colete, com o gerador aprovado das armas (variação Sombra).

Reprodutível: python Assets/Equipamento/Pouch/Icones2D/gerar_cartoes.py

conceito.png -> recortes/colete.png e recortes/quadrado/colete_q{256,128,64}.png (o inventário pinta a caixa)
              -> cartoes/sombra/colete_{incomum,rara,epica,lendaria}_q{256,128,64}.png (Menu de Administrador)
"""
import sys
from pathlib import Path
from PIL import Image

AQUI = Path(__file__).resolve().parent
sys.path.insert(0, str(AQUI.parents[1] / 'Armas/Icones2D'))
import gerar_cartoes as armas

sys.path.pop(0)
RARIDADES = ('incomum', 'rara', 'epica', 'lendaria')


def centrar(obj, W, H, *_):
    # As armas sobem para deixar lugar à contagem. O colete não tem contagem: fica ao centro.
    s = min(W * .86 / obj.width, H * .86 / obj.height)
    w, h = round(obj.width * s), round(obj.height * s)
    return obj.resize((w, h), Image.LANCZOS), (W - w) // 2, (H - h) // 2


armas.colocar = centrar


def quadrado(obj, tam):
    tela = Image.new('RGBA', (tam, tam), (0, 0, 0, 0))
    s = tam * .92 / max(obj.size)
    peca = obj.resize((round(obj.width * s), round(obj.height * s)), Image.LANCZOS)
    tela.alpha_composite(peca, ((tam - peca.width) // 2, (tam - peca.height) // 2))
    return tela


def main():
    recorte = armas.recortar(str(AQUI / 'conceito.png'))
    obj = armas.preparar_arma(recorte, 0)
    cartoes, quadrados = AQUI / 'cartoes/sombra', AQUI / 'recortes/quadrado'
    cartoes.mkdir(parents=True, exist_ok=True)
    quadrados.mkdir(parents=True, exist_ok=True)
    recorte.save(AQUI / 'recortes/colete.png', optimize=True)
    for t in armas.QUADRADO:
        quadrado(obj, t).save(quadrados / f'colete_q{t}.png', optimize=True)
    v = next(v for v in armas.VARIANTES if v['id'] == 'sombra')
    for r in armas.RARIDADES:
        if r['id'] not in RARIDADES:
            continue
        cartao = armas.moldura(armas.compor(*armas.MESTRE_Q, obj, r, v, True, False), r, v, False)
        for t in armas.QUADRADO:
            armas.reduzir(cartao, (t, t)).convert('RGB').save(cartoes / f"colete_{r['id']}_q{t}.png", optimize=True)


if __name__ == '__main__':
    main()
