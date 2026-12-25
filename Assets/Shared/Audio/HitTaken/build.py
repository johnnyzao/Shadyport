"""Rebuilds the three sounds from raw/. Run from the project root: python Assets/Shared/Audio/HitTaken/build.py [folder]"""
import sys
from pathlib import Path
import numpy as np
import soundfile as sf
from scipy.signal import butter, sosfiltfilt

HERE = Path(__file__).resolve().parent
sys.path.insert(0, ".agents/skills/shadyport-sound/scripts")
from clean_sound import SR, loudness, read

# snap take, band and length; punch take, band and length; gap in seconds; share of energy in the punch; loudness
HITS = {"Hurt_Bone": ("bone", (500, 5500), .045, "thump2", (75, 165), .085, .012, .42, -20.5),
        "Hurt_Vest": ("vest", (380, 6000), .075, "thump1", (75, 160), .10, .032, .45, -22),
        "Hurt_Punch": ("punch", (330, 4500), .05, "thump3", (70, 170), .09, 0, .55, -20.5)}


def take(name, band, post):
    x = np.pad(read(f"{HERE}/raw/{name}.mp3"), 2400)
    x = sosfiltfilt(butter(3, band, "bandpass", fs=SR, output="sos"), x)
    k = int(abs(x).argmax())
    a = max(0, k - int(.012 * SR))
    y, q = x[a:k + int(post * SR)].copy(), k - a
    n = len(y) - q
    y[:q] *= np.linspace(0, 1, q) ** 2
    y[q:] *= np.exp(-3.2 * np.arange(n) / n) * np.cos(np.linspace(0, np.pi / 2, n)) ** .5
    return y / np.sqrt((y ** 2).sum()), q


out = Path(sys.argv[1]) if len(sys.argv) > 1 else HERE
for name, (snap, high, short, punch, low, long, gap, share, level) in HITS.items():
    u, p = take(snap, high, short)
    v, q = take(punch, low, long)
    at, late = max(p, q), int(gap * SR)
    y = np.zeros(at + late + int(.13 * SR))
    y[at - p:at - p + len(u)] += u * (1 - share) ** .5
    y[at + late - q:at + late - q + len(v)] += v * share ** .5
    on = np.flatnonzero(abs(y) > abs(y).max() * .02)
    y = y[max(0, on[0] - 48):on[-1] + 240]
    y[:48] *= np.linspace(0, 1, 48)
    y[-240:] *= np.linspace(1, 0, 240)
    for _ in range(8):
        y = y * 10 ** ((-20.5 - loudness(y)) / 20)
        m = abs(y) > .55
        y[m] = np.sign(y[m]) * (.55 + .35 * np.tanh((abs(y[m]) - .55) / .35))
    y *= 10 ** ((level + 20.5) / 20)
    sf.write(out / f"{name}.wav", np.r_[0, 0, y, np.zeros(240)], SR, subtype="PCM_16")
