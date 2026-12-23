"""Mixes the sounds of the loot drag from raw/ with the tools of the shadyport-sound skill.

    python Assets/Shared/Audio/LootDrag/build.py
"""
import importlib.util
from pathlib import Path

import numpy as np
import soundfile as sf
from scipy.signal import butter, sosfilt

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("clean_sound", HERE.parents[3] / ".agents/skills/shadyport-sound/scripts/clean_sound.py")
clean = importlib.util.module_from_spec(spec)
spec.loader.exec_module(clean)
SR = clean.SR
# The longest drag is heard for 3.35 s. The game fades it out when the gesture ends.
SECONDS = 3.7
# Take, level under the first one in dB, high-pass in Hz.
BEDS = {"Notes": (("remexer4", 0, 70), ("cair3", -7, 60)), "Gold": (("ouro1", 0, 80), ("cair2", -8, 60))}
CLOSES = {"Notes": "ombro1", "Gold": "ombro3"}


def level(y, wanted):
    y = y * 10 ** ((wanted - clean.loudness(y)) / 20)
    return np.where(abs(y) > .5, np.sign(y) * (.5 + .3 * np.tanh((abs(y) - .5) / .3)), y)


def bed(take, high):
    x = sosfilt(butter(2, high, "highpass", fs=SR, output="sos"), clean.read(str(HERE / f"raw/{take}.mp3"))[int(.12 * SR):])
    x = x[:int(SECONDS * SR)].copy()
    rise, fall = int(.05 * SR), int(.22 * SR)
    x[:rise] *= np.linspace(0, 1, rise)
    x[-fall:] *= np.cos(np.linspace(0, np.pi / 2, fall)) ** 2
    return x * 10 ** ((-20 - clean.loudness(x)) / 20)


def save(name, y):
    y[:2] = y[-240:] = 0
    assert abs(y).max() < .98
    sf.write(HERE / f"{name}.wav", y, SR, subtype="PCM_16")
    print(f"{name} {len(y) / SR:.3f} s, peak {abs(y).max():.2f}, {clean.loudness(y):.1f} dB")


for loot, layers in BEDS.items():
    parts = [bed(take, high) * 10 ** (gain / 20) for take, gain, high in layers]
    y = np.zeros(max(map(len, parts)))
    for part in parts:
        y[:len(part)] += part
    save(f"LootDrag_{loot}", level(y, -23))
    y, peak = clean.hit(clean.read(str(HERE / f"raw/{CLOSES[loot]}.mp3")), .12, .42, 0, 0, 45)
    save(f"LootDrag_{loot}_Close", level(y, -20))
    print(f"  the close peaks at {peak / SR:.3f} s")
