"""Masters Shadyport game cues to a loudness target with a look-ahead peak limiter.

Usage: python master_loudness.py <input-dir> <output-dir> NAME=TARGET_LUFS [...]
The target is the momentary maximum (400 ms, BS.1770 K-weighted) of the
mono file played centred at unity gain. Peaks stay under -1 dBFS.
"""
import math
import sys
import wave
from pathlib import Path

import numpy as np
from scipy.signal import lfilter

CEILING = 10 ** (-1 / 20)
CENTRE = 1 / math.sqrt(2)


def biquad(sr, kind):
    if kind == "shelf":
        g, q, fc = 3.99984385397, .7071752369554193, 1681.9744509555319
        a = 10 ** (g / 40)
        w0 = 2 * math.pi * fc / sr
        al = math.sin(w0) / (2 * q)
        c = math.cos(w0)
        b = [a * ((a + 1) + (a - 1) * c + 2 * math.sqrt(a) * al), -2 * a * ((a - 1) + (a + 1) * c),
             a * ((a + 1) + (a - 1) * c - 2 * math.sqrt(a) * al)]
        den = [(a + 1) - (a - 1) * c + 2 * math.sqrt(a) * al, 2 * ((a - 1) - (a + 1) * c),
               (a + 1) - (a - 1) * c - 2 * math.sqrt(a) * al]
    else:
        q, fc = .5003270373253953, 38.13547087613982
        w0 = 2 * math.pi * fc / sr
        al = math.sin(w0) / (2 * q)
        c = math.cos(w0)
        b = [(1 + c) / 2, -(1 + c), (1 + c) / 2]
        den = [1 + al, -2 * c, 1 - al]
    return [v / den[0] for v in b], [v / den[0] for v in den]


def momentary(x, sr):
    y = x
    for kind in ("shelf", "high"):
        y = lfilter(*biquad(sr, kind), y)
    block = int(.4 * sr)
    if len(y) < block:
        y = np.pad(y, (0, block - len(y)))
    power = np.convolve(y ** 2, np.ones(block) / block, mode="valid")
    # Two centred channels at -3 dB each.
    return -0.691 + 10 * math.log10(2 * CENTRE ** 2 * power.max() + 1e-12)


def limit(x, sr):
    look = int(.002 * sr)
    release = math.exp(-1 / (.06 * sr))
    need = np.minimum(1, CEILING / np.maximum(np.abs(x), 1e-9))
    padded = np.concatenate([need, np.ones(look)])
    window = np.lib.stride_tricks.sliding_window_view(padded, look + 1).min(axis=1)[:len(x)]
    gain = np.empty_like(window)
    g = 1.0
    for i, w in enumerate(window):
        g = w if w < g else w + (g - w) * release
        gain[i] = g
    # The forward window already anticipates each peak by the look-ahead time.
    return np.clip(x * gain, -CEILING, CEILING)


MAX_REDUCTION_DB = 12.0


def master(x, sr, target):
    # Never reduce peaks by more than MAX_REDUCTION_DB: sharper takes stay a
    # little under the target instead of being crushed.
    normalise = 20 * math.log10(CEILING / max(np.abs(x).max(), 1e-9))
    low, high = 0.0, max(0.0, normalise + MAX_REDUCTION_DB)
    if momentary(limit(x * 10 ** (high / 20), sr), sr) < target:
        return limit(x * 10 ** (high / 20), sr), high
    for _ in range(24):
        mid = (low + high) / 2
        if momentary(limit(x * 10 ** (mid / 20), sr), sr) < target:
            low = mid
        else:
            high = mid
    return limit(x * 10 ** (high / 20), sr), high


def read(path):
    with wave.open(str(path)) as w:
        if w.getsampwidth() != 2:
            raise ValueError(f"{path.name}: 16-bit PCM expected")
        sr, ch = w.getframerate(), w.getnchannels()
        x = np.frombuffer(w.readframes(w.getnframes()), "<i2") / 32768
    return x.reshape(-1, ch).mean(axis=1), sr


def write(path, x, sr):
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(sr)
        w.writeframes((np.round(x * 32767)).astype("<i2").tobytes())


def main():
    source, target_dir = Path(sys.argv[1]), Path(sys.argv[2])
    target_dir.mkdir(parents=True, exist_ok=True)
    for rule in sys.argv[3:]:
        name, target = rule.split("=")
        x, sr = read(source / f"{name}.wav")
        before = momentary(x, sr)
        y, gain = master(x, sr, float(target))
        write(target_dir / f"{name}.wav", y, sr)
        print(f"{name:20s} {before:6.1f} -> {momentary(y, sr):6.1f} LUFS  gain {gain:4.1f} dB  "
              f"peak {20 * math.log10(np.abs(y).max()):5.1f} dBFS")


if __name__ == "__main__":
    main()
