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
ROOT = Path(__file__).resolve().parents[1]
LAMBDA = ROOT / "Assets/Weapons/Shipyard/Audio/Lambda"
FIELD = ROOT / "Assets/Weapons/Shipyard/Audio/StudiesFPS/Sources/Prepared SFX Library"
EXIT = ROOT / "Assets/Interface/Menu/Drum/Audio"
R = 48000
rng = np.random.default_rng(1572)

# Os mesmos tempos de Source/Shadyport/UI/ShadyportIntro.cpp, a contar do último encaixe.
SHOT, BETWEEN, FLIGHT = .4, .1, .13
EXITS, FALLS = 1.22, 2.02
LETTERS = [-2.3746, -1.79, -1.1757, -.5705, .0182, .6031, 1.1749, 1.7941, 2.3626]
ORDER = [0, 1, 2, 3, 4, 5, 7, 8]


def load_wave(file, start=0., hard=None):
    r, x = wavfile.read(file)
    x = x.astype(float) / (np.iinfo(x.dtype).max if x.dtype.kind == "i" else 1)
    x = x.mean(1) if x.ndim > 1 else x
    x = x[int(start * r):int((start + hard) * r) if hard else None]
    if r != R:
        x = resample_poly(x, R, r) if R % r else resample_poly(x, R // r, 1)
    return x / np.abs(x).max()


def sound(name):
    return load_wave(LAMBDA / f"{name}.wav")


def tone(x, ratio):
    """Acima de 1 sobe o tom e encurta."""
    return np.interp(np.arange(0, len(x) - 1, ratio), np.arange(len(x)), x)


def filter(x, variety, cut):
    return sosfilt(butter(2, cut, variety, fs=R, output="sos"), x, axis=0)


def tail(x, fall):
    return x * np.exp(-np.arange(len(x)) / R / fall)


def bass(hz, hard, descends=1.6):
    t = np.arange(int(hard * R)) / R
    phase = np.cumsum(hz * (1 + descends * np.exp(-t * 26))) / R
    return np.sin(2 * np.pi * phase) * np.exp(-t * 4 / hard) * np.minimum(1, t * 400)


class Band:
    def __init__(self, hard):
        self.x = np.zeros((int(hard * R), 2))

    def put(self, x, when, gain, side=0.):
        a = int(when * R)
        n = min(len(x), len(self.x) - a)
        if n <= 0:
            return self
        if x.ndim == 1:
            g = (side + 1) * np.pi / 4
            x = np.column_stack([x * np.cos(g), x * np.sin(g)]) * 2 ** .5
        self.x[a:a + n] += x[:n] * gain
        return self

    def room(self, amount, fall, treble=5200):
        t = np.arange(int(fall * 3 * R)) / R
        ir = rng.standard_normal((len(t), 2)) * np.exp(-t / fall * 2.3)[:, None]
        ir[:int(.012 * R)] = 0
        ir = filter(filter(ir, "low", treble), "high", 140)
        ir /= np.sqrt((ir ** 2).sum(0))
        self.x += amount * np.column_stack([fftconvolve(self.x[:, c], ir[:, c])[:len(self.x)] for c in (0, 1)])
        return self

    def end(self, peak, closure=.12):
        n = int(closure * R)
        self.x[-n:] *= np.linspace(1, 0, n)[:, None] ** 2
        x = np.tanh(self.x / np.abs(self.x).max() * 1.35)
        return x / np.abs(x).max() * peak


def opening():
    f = Band(4.2)
    t = np.arange(int(4.2 * R)) / R
    ar = filter(rng.standard_normal((len(t), 2)), "low", 150)
    ar /= np.abs(ar).max()
    f.put(ar * (np.minimum(1, t / .5) * np.exp(-t / 1.7))[:, None], 0, .34)
    f.put(np.sin(2 * np.pi * 43 * t) * np.minimum(1, t / .6) * np.exp(-t / 1.5), 0, .2)
    f.put(tone(sound("Impacts/blade"), .55), 0, .4)
    f.put(tone(sound("Foley/clank1"), .5), .26, .85)
    f.put(tone(sound("Samples/metal"), .4), .26, .5)
    f.put(bass(46, .8), .26, .8)
    return f.room(.5, 1.3).end(.28)


def bullet(v):
    f = Band(.6)
    f.put(tone(sound("Foley/lightclunk1"), [.82, .86, .79, .9][v]), 0, .8)
    f.put(tone(sound(["Foley/clink2", "Foley/clink3"][v % 2]), [.72, .78, .75, .7][v]), .004, .34)
    f.put(bass(88, .13, .7), 0, .55)
    f.put(tone(sound("Samples/tin"), 1.25 + .06 * v), .07, .3)
    return f.room(.1, .3).end(.22)


def spin():
    f = Band(.62)
    tooth, when, step = tail(tone(sound("Foley/typewriter"), .8), .02), 0., .06
    while when < SHOT - .02:
        f.put(tooth, when, .28 + .6 * when / SHOT, .35 * np.sin(when * 40))
        when += step
        step = max(.011, step * .84)
    breath = tone(sound("Samples/boom"), .9)[:int(SHOT * R)][::-1]
    breath *= np.linspace(0, 1, len(breath)) ** 2
    f.put(filter(breath, "high", 120), 0, .8)
    return f.room(.08, .2).end(.3)


def shot(i):
    last = i == 7
    f = Band(2. if last else .95)
    origin, start = [("Model 12/K_17P", .88), ("Nova/O_17P", .67), ("Mossberg/N_26P", .76), ("Model 12/K_22P", .82),
                      ("Nova/O_21P", .41), ("Mossberg/N_26P", 4.55), ("Model 12/K_17P", 7.03), ("Mossberg/N_26P", 7.92)][i]
    real = load_wave(FIELD / f"{origin}.wav", start - .02, 1.4)
    real = real[max(0, int(np.argmax(np.abs(real) > .35)) - 48):]
    side = LETTERS[ORDER[i]] / 2.3746 * .65
    f.put(tail(real, .5 if last else .045), 0, 1., side * .5)
    f.put(tail(sound(f"Samples/{['bang2', 'bang4', 'bang6', 'bang7', 'bang9', 'bang10', 'bang4', 'bang2'][i]}"), .06), 0, .5, side * .5)
    f.put(bass(58, .5 if last else .12), 0, .8)
    # A letra bate 0,13 s depois do tiro.
    rises = 2 ** ([0, 2, 3, 5, 7, 8, 10, 12][i] / 12)
    f.put(tone(sound("Samples/plate"), .62 * rises), FLIGHT, .6, side)
    f.put(tone(sound("Foley/clank1"), .9), FLIGHT, .3, side)
    f.put(bass(74, .16), FLIGHT, .5)
    return f.room(.34 if last else .07, 1.1 if last else .25).end(.88 if last else .78)


def notes():
    f = Band(3.)
    leaves = [sound(f"Impacts/{n}") for n in ("paper", "flick", "cut", "book")]
    for _ in range(46):
        when = rng.beta(1.15, 2.4) * 2.6
        leaf = filter(tone(leaves[rng.integers(4)], rng.uniform(.8, 1.5)), "high", 500)
        f.put(leaf * np.hanning(len(leaf)) ** .3, when, rng.uniform(.12, .42) * np.exp(-when / 1.6), rng.uniform(-.9, .9))
    return f.room(.14, .5, 8000).end(.3)


def coin():
    """Sai do tambor a rodar e cala-se quando passa a ser a letra O."""
    hard = FALLS - EXITS
    f = Band(hard + .3)
    f.put(tone(sound("Samples/coin"), .9), 0, .7, -.1)
    t = np.arange(int(hard * R)) / R
    ring = sum(g * np.sin(2 * np.pi * hz * t) for hz, g in ((2350, .5), (3910, .3), (6120, .16)))
    spins = .5 + .5 * np.sin(2 * np.pi * (5 * t + 9 * t ** 2))
    f.put(ring * spins * np.minimum(1, t * 8) * (1 - t / hard) ** .6, 0, .17, .15)
    breath = sound("Samples/boom")[:int(.55 * R)][::-1]
    f.put(filter(breath * np.linspace(0, 1, len(breath)) ** 3, "high", 90), hard - .55, .6)
    return f.room(.22, .6, 9000).end(.46)


def finial():
    f = Band(4.2)
    f.put(sound("Samples/boom"), 0, .9)
    f.put(tone(sound("Samples/bass"), .6), 0, .7)
    f.put(bass(38, 2.2, 2.2), 0, 1.15)
    f.put(tone(sound("Foley/clank1"), .55), 0, .4)
    f.put(tone(sound("Samples/coin"), .75), .03, .42, .2)
    t = np.arange(int(3.4 * R)) / R
    for hz, g, side in ((146.8, .13, -.4), (220., .1, .4), (293.7, .08, -.2), (440., .05, .3), (587.3, .03, 0)):
        f.put(np.sin(2 * np.pi * hz * t + .6 * np.sin(2 * np.pi * hz * 2 * t) * np.exp(-t * 3)) * np.minimum(1, t * 60) * np.exp(-t / .95), 0, g, side)
    return f.room(.5, 1.9).end(.88, .6)


# Sons dos menus. São curtos e baixos, porque se ouvem muitas vezes seguidas.
def turns(v):
    """O tambor avança uma câmara."""
    f = Band(.24)
    f.put(tail(tone(sound("Foley/typewriter"), [.82, .9, .86, .95][v]), .018), 0, .55)
    f.put(tail(tone(sound("Foley/lightclunk1"), [1.18, 1.26, 1.12, 1.22][v]), .05), .016, .8)
    f.put(bass(120, .07, .5), .016, .4)
    return f.room(.05, .15).end(.2, .05)


def tab(v):
    """Três dentes seguidos e o encaixe, para mudar de secção."""
    f = Band(.42)
    tooth = tail(tone(sound("Foley/typewriter"), .88 + .06 * v), .016)
    for i, when in enumerate((0, .032, .07)):
        f.put(tooth, when, .4 + .12 * i, -.3 + .3 * i)
    f.put(tail(tone(sound("Foley/lightclunk1"), .96), .09), .115, .85)
    f.put(tail(tone(sound("Foley/clink2"), .9), .08), .12, .16)
    f.put(bass(96, .1, .6), .115, .5)
    return f.room(.08, .25).end(.23, .08)


def value(v):
    """Um dente do mecanismo, para arrastar ou ampliar."""
    f = Band(.09)
    f.put(tail(tone(sound("Foley/typewriter"), [1.25, 1.34, 1.2][v]), .01), 0, 1.)
    return f.end(.3, .03)


def starts(v):
    """Patilha de segurança."""
    f = Band(.3)
    f.put(tail(tone(sound("Foley/lightclunk1"), 1.45 + .1 * v), .025), 0, .6)
    f.put(tail(tone(sound("Foley/clink3"), 1.05 + .06 * v), .07), .045, .38)
    f.put(tail(tone(sound("Foley/lightclunk1"), 1.05), .06), .045, .75)
    return f.room(.06, .2).end(.22, .06)


def lap():
    """O tambor recua e fecha."""
    f = Band(.42)
    tooth = tail(tone(sound("Foley/typewriter"), .74), .02)
    f.put(tooth, 0, .5, .25)
    f.put(tooth, .05, .4, -.1)
    f.put(tail(tone(sound("Foley/lightclunk1"), .72), .1), .095, .9)
    f.put(bass(72, .14, .6), .095, .6)
    return f.room(.1, .3).end(.22, .1)


def target():
    """A moeda cai sobre o destino e o tambor roda à volta dela."""
    f = Band(1.)
    f.put(tone(sound("Samples/coin"), .95), .02, .5)
    f.put(bass(64, .22, 1.2), 0, .7)
    breath = sound("Samples/boom")[:int(.3 * R)]
    f.put(filter(breath, "high", 160) * np.hanning(len(breath)), 0, .3)
    tooth, when, step = tail(tone(sound("Foley/typewriter"), .8), .02), .05, .035
    while when < .62:
        f.put(tooth, when, .34 * (1 - when / .8), .4 * np.sin(when * 30))
        when += step
        step *= 1.22
    return f.room(.2, .6, 8000).end(.26, .2)


def fires(v):
    """Confirmar: tiro curto, cápsula e notas."""
    f = Band(1.5)
    origin, start = [("Nova/O_17P", .67), ("Mossberg/N_26P", .76)][v]
    real = load_wave(FIELD / f"{origin}.wav", start - .02, 1.)
    real = real[max(0, int(np.argmax(np.abs(real) > .35)) - 48):]
    f.put(tail(tone(sound("Foley/lightclunk1"), 1.3), .02), 0, .3)
    f.put(tail(real, .1), .012, 1.)
    f.put(tail(sound("Samples/bang6"), .07), .012, .45)
    f.put(bass(52, .4), .012, .95)
    f.put(tone(sound("Samples/tin"), 1.15 + .08 * v), .3, .16, .5)
    f.put(tone(sound("Samples/tin"), 1.4), .43, .08, .6)
    paper = filter(tone(sound("Impacts/flick"), .9), "high", 600)
    for when, side in ((.12, -.3), (.2, .4), (.31, 0.)):
        f.put(paper, when, .14, side)
    return f.room(.26, .8).end(.5, .4)


def main():
    EXIT.mkdir(parents=True, exist_ok=True)
    sounds = {"Tambor_Abre": opening(), "Tambor_Giro": spin(), "Tambor_Notas": notes(), "Tambor_Moeda": coin(), "Tambor_Remate": finial()}
    sounds |= {f"Tambor_Bala{v + 1}": bullet(v) for v in range(4)}
    sounds |= {f"Tambor_Tiro{i + 1}": shot(i) for i in range(8)}
    sounds |= {f"Tambor_Vira{v + 1}": turns(v) for v in range(4)} | {f"Tambor_Aba{v + 1}": tab(v) for v in range(2)}
    sounds |= {f"Tambor_Valor{v + 1}": value(v) for v in range(3)} | {f"Tambor_Liga{v + 1}": starts(v) for v in range(2)}
    sounds |= {f"Tambor_Dispara{v + 1}": fires(v) for v in range(2)} | {"Tambor_Volta": lap(), "Tambor_Destino": target()}
    for name, x in sounds.items():
        wavfile.write(EXIT / f"{name}.wav", R, np.round(x * 32767).astype(np.int16))
        print(f"{name:15s} {len(x) / R:.2f} s  pico {np.abs(x).max():.2f}")
    if "--previa" in sys.argv:
        f = Band(8)
        f.put(sounds["Tambor_Abre"], .12, 1)
        entra = [.38 + .1 * i for i in range(8)]
        for i, e in enumerate(entra):
            f.put(tone(sounds[f"Tambor_Bala{i % 4 + 1}"][:, 0], 1 + .035 * i), e + .13, 1)
        fire = entra[-1] + .16
        f.put(sounds["Tambor_Giro"], fire, 1)
        for i in range(8):
            f.put(sounds[f"Tambor_Tiro{i + 1}"], fire + SHOT + BETWEEN * i, 1)
        f.put(sounds["Tambor_Notas"], fire + SHOT + FLIGHT, 1)
        f.put(sounds["Tambor_Moeda"], fire + EXITS, 1)
        f.put(sounds["Tambor_Remate"], fire + FALLS, 1)
        x = f.x / np.abs(f.x).max() * .9
        wavfile.write(sys.argv[sys.argv.index("--previa") + 1], R, np.round(x * 32767).astype(np.int16))


if __name__ == "__main__":
    main()
