"""Rebuild car glass and panel hits from the 24-bit takes in Fontes.zip.

Run python -B Tools/Audio/render_paineis.py [--out output/check].
See generation.json in the archive and Tools/Audio/README.md for credits.
"""

import argparse
from functools import lru_cache
import hashlib
import io
from pathlib import Path
from zipfile import ZipFile

import numpy as np
from scipy import signal
from scipy.io import wavfile

from master_loudness import momentary


ROOT = Path(__file__).resolve().parents[2]
BANK = ROOT / "Assets/Veiculos/Audio/PaineisV3"
SR = 48000


@lru_cache(None)
def take(name):
    with ZipFile(BANK / "Fontes.zip") as archive:
        rate, x = wavfile.read(io.BytesIO(archive.read(name + ".wav")))
    return signal.resample_poly(x.astype(float), SR, rate)


def clip(name, at, length, speed, low, high, attack=.002, release=.033):
    """Source offset, output length and fades are in seconds."""
    i = round(at * SR)
    n = round(length * SR)
    x = take(name)[i:i + round(n * speed) + 32]
    x = signal.resample_poly(x, 1000, round(speed * 1000))[:n]
    x = signal.sosfilt(signal.butter(3, (low, high), fs=SR, btype="bandpass", output="sos"), x)
    t = np.arange(n) / SR
    ramp = np.minimum(1., np.minimum(t / attack, t[::-1] / release))
    x *= np.sin(np.pi * ramp / 2) ** 2
    return x / max(abs(x))


def layers(*parts):
    out = np.zeros(max(round(t * SR) + len(x) for t, _, x in parts))
    for t, gain, x in parts:
        i = round(t * SR)
        out[i:i+len(x)] += gain * x
    return out


def impacts():
    # Keep the contact up front. Offset only the scatter and panel rebound.
    for i, (snap, at, fragments, speed, delay) in enumerate((
        ("crack", .609, 1.010, 1.03, .028),
        ("window", .020, .511, .95, .022),
        ("crack", .609, .261, .90, .036),
        ("window", .020, 1.177, 1.09, .018),
    ), 1):
        glass = layers(
            (0., .68, clip(snap, at, .103, speed, 180, 11000, .001)),
            (.002, .34, clip("crack", 0., .123, 1.24 / speed, 160, 4100)),
            (.009, .53, clip("crack", .609, .156, 1.13 / speed, 1900, 11500)),
            (delay, .40, clip("shards", fragments, .148, speed, 1300, 10400, .003, .047)))
        yield f"Glass{i}", -27., glass

    for i, (body, at, dent, speed, delay) in enumerate((
        ("door", .041, .110, 1.02, .006),
        ("hood", .112, .923, .96, .003),
        ("door", .044, .924, .91, .001),
        ("hood", .115, .110, 1.08, .008),
    ), 1):
        panel = layers(
            (0., 1., clip(body, at, .203, speed, 74, 1600, .002, .076)),
            (delay, .50, clip("dent", dent, .127, .87 / speed, 290, 6400)),
            (.002, .68, clip("hood", .129, .151, 1.09 / speed, 510, 7800)))
        yield f"Panel{i}", -27., panel


def render(out):
    out.mkdir(exist_ok=True, parents=True)
    for name, target, x in impacts():
        # Preserve dynamics and headroom for the game's master compressor.
        x *= 10 ** ((target - momentary(x, SR)) / 20)
        pcm = np.round(x * 32767)
        if max(abs(pcm)) >= 32767:
            raise ValueError(f"{name} clips")
        path = out / (name + ".wav")
        wavfile.write(path, SR, pcm.astype("<i2"))
        rate, data = wavfile.read(path)
        assert rate == SR and data.dtype == np.int16 and np.array_equal(data, pcm)
        assert data[0] == data[-1] == 0
        y = data / 32768.
        peak = 20 * np.log10(max(abs(signal.resample_poly(y, 4, 1))))
        level = momentary(y, SR)
        assert peak < -4 and abs(level - target) < .02
        print(f"{name:10} {len(y)/SR:.3f}s {level:.1f} LUFS-M {peak:.2f} dBTP "
              f"{hashlib.sha256(path.read_bytes()).hexdigest()[:12]}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=BANK)
    render(parser.parse_args().out)
