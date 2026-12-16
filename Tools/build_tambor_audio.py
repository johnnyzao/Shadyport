"""Monta os sons da entrada Tambor e dos menus a partir das gravações CC0 do projeto.

Cada ficheiro começa no instante do gesto que acompanha. AShadyportIntro dispara-os
pelo relógio da animação. Com --previa junta tudo num WAV, ao ritmo do jogo.
"""
from pathlib import Path
import sys
import warnings

import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, fftconvolve, resample_poly, sosfilt

warnings.simplefilter("ignore")
RAIZ = Path(__file__).resolve().parents[1]
LAMBDA = RAIZ / "Assets/Armas/Estaleiro/Audio/Lambda"
CAMPO = RAIZ / "Assets/Armas/Estaleiro/Audio/EstudosFPS/Sources/Prepared SFX Library"
SAIDA = RAIZ / "Assets/Interface/Menu/Tambor/Audio"
R = 48000
rng = np.random.default_rng(1572)

# Os mesmos tempos de Source/Shadyport/UI/ShadyportIntro.cpp, a contar do último encaixe.
TIRO, ENTRE, VOO = .4, .1, .13
SAI, CAI = 1.22, 2.02
LETRAS = [-2.3746, -1.79, -1.1757, -.5705, .0182, .6031, 1.1749, 1.7941, 2.3626]
ORDEM = [0, 1, 2, 3, 4, 5, 7, 8]


def ler(ficheiro, inicio=0., dura=None):
    r, x = wavfile.read(ficheiro)
    x = x.astype(float) / (np.iinfo(x.dtype).max if x.dtype.kind == "i" else 1)
    x = x.mean(1) if x.ndim > 1 else x
    x = x[int(inicio * r):int((inicio + dura) * r) if dura else None]
    if r != R:
        x = resample_poly(x, R, r) if R % r else resample_poly(x, R // r, 1)
    return x / np.abs(x).max()


def som(nome):
    return ler(LAMBDA / f"{nome}.wav")


def tom(x, razao):
    """Acima de 1 sobe o tom e encurta."""
    return np.interp(np.arange(0, len(x) - 1, razao), np.arange(len(x)), x)


def filtro(x, tipo, corte):
    return sosfilt(butter(2, corte, tipo, fs=R, output="sos"), x, axis=0)


def cauda(x, queda):
    return x * np.exp(-np.arange(len(x)) / R / queda)


def grave(hz, dura, desce=1.6):
    t = np.arange(int(dura * R)) / R
    fase = np.cumsum(hz * (1 + desce * np.exp(-t * 26))) / R
    return np.sin(2 * np.pi * fase) * np.exp(-t * 4 / dura) * np.minimum(1, t * 400)


class Faixa:
    def __init__(self, dura):
        self.x = np.zeros((int(dura * R), 2))

    def por(self, x, quando, ganho, lado=0.):
        a = int(quando * R)
        n = min(len(x), len(self.x) - a)
        if n <= 0:
            return self
        if x.ndim == 1:
            g = (lado + 1) * np.pi / 4
            x = np.column_stack([x * np.cos(g), x * np.sin(g)]) * 2 ** .5
        self.x[a:a + n] += x[:n] * ganho
        return self

    def sala(self, quanto, queda, agudos=5200):
        t = np.arange(int(queda * 3 * R)) / R
        ir = rng.standard_normal((len(t), 2)) * np.exp(-t / queda * 2.3)[:, None]
        ir[:int(.012 * R)] = 0
        ir = filtro(filtro(ir, "low", agudos), "high", 140)
        ir /= np.sqrt((ir ** 2).sum(0))
        self.x += quanto * np.column_stack([fftconvolve(self.x[:, c], ir[:, c])[:len(self.x)] for c in (0, 1)])
        return self

    def fim(self, pico, fecho=.12):
        n = int(fecho * R)
        self.x[-n:] *= np.linspace(1, 0, n)[:, None] ** 2
        x = np.tanh(self.x / np.abs(self.x).max() * 1.35)
        return x / np.abs(x).max() * pico


def abertura():
    f = Faixa(4.2)
    t = np.arange(int(4.2 * R)) / R
    ar = filtro(rng.standard_normal((len(t), 2)), "low", 150)
    ar /= np.abs(ar).max()
    f.por(ar * (np.minimum(1, t / .5) * np.exp(-t / 1.7))[:, None], 0, .34)
    f.por(np.sin(2 * np.pi * 43 * t) * np.minimum(1, t / .6) * np.exp(-t / 1.5), 0, .2)
    f.por(tom(som("Impactos/blade"), .55), 0, .4)
    f.por(tom(som("Foley/clank1"), .5), .26, .85)
    f.por(tom(som("Samples/metal"), .4), .26, .5)
    f.por(grave(46, .8), .26, .8)
    return f.sala(.5, 1.3).fim(.28)


def bala(v):
    f = Faixa(.6)
    f.por(tom(som("Foley/lightclunk1"), [.82, .86, .79, .9][v]), 0, .8)
    f.por(tom(som(["Foley/clink2", "Foley/clink3"][v % 2]), [.72, .78, .75, .7][v]), .004, .34)
    f.por(grave(88, .13, .7), 0, .55)
    f.por(tom(som("Samples/tin"), 1.25 + .06 * v), .07, .3)
    return f.sala(.1, .3).fim(.22)


def giro():
    f = Faixa(.62)
    dente, quando, passo = cauda(tom(som("Foley/typewriter"), .8), .02), 0., .06
    while quando < TIRO - .02:
        f.por(dente, quando, .28 + .6 * quando / TIRO, .35 * np.sin(quando * 40))
        quando += passo
        passo = max(.011, passo * .84)
    sopro = tom(som("Samples/boom"), .9)[:int(TIRO * R)][::-1]
    sopro *= np.linspace(0, 1, len(sopro)) ** 2
    f.por(filtro(sopro, "high", 120), 0, .8)
    return f.sala(.08, .2).fim(.3)


def tiro(i):
    ultimo = i == 7
    f = Faixa(2. if ultimo else .95)
    origem, inicio = [("Model 12/K_17P", .88), ("Nova/O_17P", .67), ("Mossberg/N_26P", .76), ("Model 12/K_22P", .82),
                      ("Nova/O_21P", .41), ("Mossberg/N_26P", 4.55), ("Model 12/K_17P", 7.03), ("Mossberg/N_26P", 7.92)][i]
    real = ler(CAMPO / f"{origem}.wav", inicio - .02, 1.4)
    real = real[max(0, int(np.argmax(np.abs(real) > .35)) - 48):]
    lado = LETRAS[ORDEM[i]] / 2.3746 * .65
    f.por(cauda(real, .5 if ultimo else .045), 0, 1., lado * .5)
    f.por(cauda(som(f"Samples/{['bang2', 'bang4', 'bang6', 'bang7', 'bang9', 'bang10', 'bang4', 'bang2'][i]}"), .06), 0, .5, lado * .5)
    f.por(grave(58, .5 if ultimo else .12), 0, .8)
    # A letra bate 0,13 s depois do tiro.
    sobe = 2 ** ([0, 2, 3, 5, 7, 8, 10, 12][i] / 12)
    f.por(tom(som("Samples/plate"), .62 * sobe), VOO, .6, lado)
    f.por(tom(som("Foley/clank1"), .9), VOO, .3, lado)
    f.por(grave(74, .16), VOO, .5)
    return f.sala(.34 if ultimo else .07, 1.1 if ultimo else .25).fim(.88 if ultimo else .78)


def notas():
    f = Faixa(3.)
    folhas = [som(f"Impactos/{n}") for n in ("paper", "flick", "cut", "book")]
    for _ in range(46):
        quando = rng.beta(1.15, 2.4) * 2.6
        folha = filtro(tom(folhas[rng.integers(4)], rng.uniform(.8, 1.5)), "high", 500)
        f.por(folha * np.hanning(len(folha)) ** .3, quando, rng.uniform(.12, .42) * np.exp(-quando / 1.6), rng.uniform(-.9, .9))
    return f.sala(.14, .5, 8000).fim(.3)


def moeda():
    """Sai do tambor a rodar e cala-se quando passa a ser a letra O."""
    dura = CAI - SAI
    f = Faixa(dura + .3)
    f.por(tom(som("Samples/coin"), .9), 0, .7, -.1)
    t = np.arange(int(dura * R)) / R
    anel = sum(g * np.sin(2 * np.pi * hz * t) for hz, g in ((2350, .5), (3910, .3), (6120, .16)))
    giros = .5 + .5 * np.sin(2 * np.pi * (5 * t + 9 * t ** 2))
    f.por(anel * giros * np.minimum(1, t * 8) * (1 - t / dura) ** .6, 0, .17, .15)
    sopro = som("Samples/boom")[:int(.55 * R)][::-1]
    f.por(filtro(sopro * np.linspace(0, 1, len(sopro)) ** 3, "high", 90), dura - .55, .6)
    return f.sala(.22, .6, 9000).fim(.46)


def remate():
    f = Faixa(4.2)
    f.por(som("Samples/boom"), 0, .9)
    f.por(tom(som("Samples/bass"), .6), 0, .7)
    f.por(grave(38, 2.2, 2.2), 0, 1.15)
    f.por(tom(som("Foley/clank1"), .55), 0, .4)
    f.por(tom(som("Samples/coin"), .75), .03, .42, .2)
    t = np.arange(int(3.4 * R)) / R
    for hz, g, lado in ((146.8, .13, -.4), (220., .1, .4), (293.7, .08, -.2), (440., .05, .3), (587.3, .03, 0)):
        f.por(np.sin(2 * np.pi * hz * t + .6 * np.sin(2 * np.pi * hz * 2 * t) * np.exp(-t * 3)) * np.minimum(1, t * 60) * np.exp(-t / .95), 0, g, lado)
    return f.sala(.5, 1.9).fim(.88, .6)


# Sons dos menus. São curtos e baixos, porque se ouvem muitas vezes seguidas.
def vira(v):
    """O tambor avança uma câmara."""
    f = Faixa(.24)
    f.por(cauda(tom(som("Foley/typewriter"), [.82, .9, .86, .95][v]), .018), 0, .55)
    f.por(cauda(tom(som("Foley/lightclunk1"), [1.18, 1.26, 1.12, 1.22][v]), .05), .016, .8)
    f.por(grave(120, .07, .5), .016, .4)
    return f.sala(.05, .15).fim(.2, .05)


def aba(v):
    """Três dentes seguidos e o encaixe, para mudar de secção."""
    f = Faixa(.42)
    dente = cauda(tom(som("Foley/typewriter"), .88 + .06 * v), .016)
    for i, quando in enumerate((0, .032, .07)):
        f.por(dente, quando, .4 + .12 * i, -.3 + .3 * i)
    f.por(cauda(tom(som("Foley/lightclunk1"), .96), .09), .115, .85)
    f.por(cauda(tom(som("Foley/clink2"), .9), .08), .12, .16)
    f.por(grave(96, .1, .6), .115, .5)
    return f.sala(.08, .25).fim(.23, .08)


def valor(v):
    """Um dente do mecanismo, para arrastar ou ampliar."""
    f = Faixa(.09)
    f.por(cauda(tom(som("Foley/typewriter"), [1.25, 1.34, 1.2][v]), .01), 0, 1.)
    return f.fim(.3, .03)


def liga(v):
    """Patilha de segurança."""
    f = Faixa(.3)
    f.por(cauda(tom(som("Foley/lightclunk1"), 1.45 + .1 * v), .025), 0, .6)
    f.por(cauda(tom(som("Foley/clink3"), 1.05 + .06 * v), .07), .045, .38)
    f.por(cauda(tom(som("Foley/lightclunk1"), 1.05), .06), .045, .75)
    return f.sala(.06, .2).fim(.22, .06)


def volta():
    """O tambor recua e fecha."""
    f = Faixa(.42)
    dente = cauda(tom(som("Foley/typewriter"), .74), .02)
    f.por(dente, 0, .5, .25)
    f.por(dente, .05, .4, -.1)
    f.por(cauda(tom(som("Foley/lightclunk1"), .72), .1), .095, .9)
    f.por(grave(72, .14, .6), .095, .6)
    return f.sala(.1, .3).fim(.22, .1)


def destino():
    """A moeda cai sobre o destino e o tambor roda à volta dela."""
    f = Faixa(1.)
    f.por(tom(som("Samples/coin"), .95), .02, .5)
    f.por(grave(64, .22, 1.2), 0, .7)
    sopro = som("Samples/boom")[:int(.3 * R)]
    f.por(filtro(sopro, "high", 160) * np.hanning(len(sopro)), 0, .3)
    dente, quando, passo = cauda(tom(som("Foley/typewriter"), .8), .02), .05, .035
    while quando < .62:
        f.por(dente, quando, .34 * (1 - quando / .8), .4 * np.sin(quando * 30))
        quando += passo
        passo *= 1.22
    return f.sala(.2, .6, 8000).fim(.26, .2)


def dispara(v):
    """Confirmar: tiro curto, cápsula e notas."""
    f = Faixa(1.5)
    origem, inicio = [("Nova/O_17P", .67), ("Mossberg/N_26P", .76)][v]
    real = ler(CAMPO / f"{origem}.wav", inicio - .02, 1.)
    real = real[max(0, int(np.argmax(np.abs(real) > .35)) - 48):]
    f.por(cauda(tom(som("Foley/lightclunk1"), 1.3), .02), 0, .3)
    f.por(cauda(real, .1), .012, 1.)
    f.por(cauda(som("Samples/bang6"), .07), .012, .45)
    f.por(grave(52, .4), .012, .95)
    f.por(tom(som("Samples/tin"), 1.15 + .08 * v), .3, .16, .5)
    f.por(tom(som("Samples/tin"), 1.4), .43, .08, .6)
    papel = filtro(tom(som("Impactos/flick"), .9), "high", 600)
    for quando, lado in ((.12, -.3), (.2, .4), (.31, 0.)):
        f.por(papel, quando, .14, lado)
    return f.sala(.26, .8).fim(.5, .4)


def main():
    SAIDA.mkdir(parents=True, exist_ok=True)
    sons = {"Tambor_Abre": abertura(), "Tambor_Giro": giro(), "Tambor_Notas": notas(), "Tambor_Moeda": moeda(), "Tambor_Remate": remate()}
    sons |= {f"Tambor_Bala{v + 1}": bala(v) for v in range(4)}
    sons |= {f"Tambor_Tiro{i + 1}": tiro(i) for i in range(8)}
    sons |= {f"Tambor_Vira{v + 1}": vira(v) for v in range(4)} | {f"Tambor_Aba{v + 1}": aba(v) for v in range(2)}
    sons |= {f"Tambor_Valor{v + 1}": valor(v) for v in range(3)} | {f"Tambor_Liga{v + 1}": liga(v) for v in range(2)}
    sons |= {f"Tambor_Dispara{v + 1}": dispara(v) for v in range(2)} | {"Tambor_Volta": volta(), "Tambor_Destino": destino()}
    for nome, x in sons.items():
        wavfile.write(SAIDA / f"{nome}.wav", R, np.round(x * 32767).astype(np.int16))
        print(f"{nome:15s} {len(x) / R:.2f} s  pico {np.abs(x).max():.2f}")
    if "--previa" in sys.argv:
        f = Faixa(8)
        f.por(sons["Tambor_Abre"], .12, 1)
        entra = [.38 + .1 * i for i in range(8)]
        for i, e in enumerate(entra):
            f.por(tom(sons[f"Tambor_Bala{i % 4 + 1}"][:, 0], 1 + .035 * i), e + .13, 1)
        fogo = entra[-1] + .16
        f.por(sons["Tambor_Giro"], fogo, 1)
        for i in range(8):
            f.por(sons[f"Tambor_Tiro{i + 1}"], fogo + TIRO + ENTRE * i, 1)
        f.por(sons["Tambor_Notas"], fogo + TIRO + VOO, 1)
        f.por(sons["Tambor_Moeda"], fogo + SAI, 1)
        f.por(sons["Tambor_Remate"], fogo + CAI, 1)
        x = f.x / np.abs(f.x).max() * .9
        wavfile.write(sys.argv[sys.argv.index("--previa") + 1], R, np.round(x * 32767).astype(np.int16))


if __name__ == "__main__":
    main()
