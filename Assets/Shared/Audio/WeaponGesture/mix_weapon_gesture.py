"""Repair, cocaine and vest with stowing and drawing the weapon, at the HandProgress times (ShadyportConsume.cpp).

Reuses the approved sounds of each gesture and the stow and draw ones from PlateKit. Run with python, no arguments.
"""
from pathlib import Path
import sys
import numpy as np
import soundfile as sf

AQUI = Path(__file__).resolve().parent
RAIZ = AQUI.parents[3]
sys.path[:0] = [str(AQUI.parent / "PlateKit/Sources"), str(RAIZ / "Tools/Audio")]
from mix_plate_kit import SR, camada
from render_screwdriver import CUTS, TURNS, extract, rms

STOW, DRAW = .28, .2


def arma(y, k, guarda, saca, coldre=.18):
    """The same instants as the plate: stow at 0.18 s and draw 0.06 s before the end."""
    fim, d = len(y) / SR, (0, .006, -.006)[k]
    camada(y, ("holster2", "holster3", "holster1")[k], coldre + d, guarda, pre=.16, pos=.14)
    camada(y, ("cloth2", "cloth1", "cloth3")[k], fim - .115, guarda, pre=.08, pos=.1)
    camada(y, ("draw1", "draw4", "draw3")[k], fim - .06 + .5 * d, saca, pre=.02, pos=.1, lp=6500)
    y[:144] *= np.linspace(0, 1, 144)
    y[-1200:] *= np.linspace(1, 0, 1200)
    y[:2] = y[-2:] = 0
    return y


def idade(c, dur):
    """Second of the gesture at which the repair reaches instant c of the 6 s clip."""
    u = np.interp(c, (0, .96, 5.17, 6), (0, .92 / 5.52, 4.72 / 5.52, 1))
    return STOW + u * (dur - STOW - DRAW)


def estiva(dur, k):
    y = np.zeros(round(dur * SR))
    for (a, b), corte, ganho in zip(TURNS, CUTS["ABC"[k]], (1, .91, 1.04, .96, 1.07)):
        i, j = (round(idade(t, dur) * SR) for t in (a, b))
        y[i:j] = ganho * extract(*corte, j - i)
    y = .86 * np.tanh(y * (.044 / rms(y)) / .86)
    return arma(y, k, -25, -24)


def cocaina(k):
    y, _ = sf.read(AQUI.parent / f"Cocaine/Cocaine_32_{'AB'[k]}.wav")
    return arma(y, k, -28, -27, .26)  # guarda em 0,40 s


def colete(k):
    x, _ = sf.read(AQUI.parent / f"Slice09/Vest_20_{'ABC'[k]}.wav")
    y = np.zeros(len(x))
    for a, b in ((.08, .47), (.76, 1.07), (1.67, 1.95)):  # grab, put on and tighten, between silences
        s = x[round(a * SR):round(b * SR)]
        p = round((STOW + a * (2 - STOW - DRAW) / 2) * SR)
        y[p:p + len(s)] += s
    return arma(y, k, -24, -23)


if __name__ == "__main__":
    sons = {f"RepairKit_{round(d * 10)}_{'ABC'[k]}": estiva(d, k) for d in (6., 6.5) for k in range(3)}
    sons |= {f"Cocaine_32_{'AB'[k]}": cocaina(k) for k in range(2)}
    sons |= {f"Vest_20_{'ABC'[k]}": colete(k) for k in range(3)}
    for nome, y in sons.items():
        assert abs(y).max() < .9, nome
        sf.write(AQUI / f"{nome}.wav", y, SR, subtype="PCM_16")
        print(nome, len(y), f"pico {abs(y).max():.2f} rms {20 * np.log10(rms(y)):.1f} dB")
