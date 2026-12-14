"""Render car glass and panel hits from CC0 field recordings in Fontes.zip.

Run python -B Tools/Audio/render_paineis_v4.py [--out output/check].
Creditos.txt inside the archive lists source links and offsets.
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

from master_loudness import biquad


ROOT = Path(__file__).resolve().parents[2]
BANK = ROOT / "Assets/Veiculos/Audio/PaineisV4"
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


def momentary(x, sr):
    # Rolling 400 ms energy with the same K-weighting as master_loudness.
    for kind in ("shelf", "high"):
        x = signal.lfilter(*biquad(sr, kind), x)
    block = round(.4 * sr)
    energy = np.cumsum(np.r_[0., x*x])
    return -.691 + 10 * np.log10(max(energy[block:] - energy[:-block]) / block)


def impacts():
    # Keep the entire spill of fragments, including the last isolated ticks.
    for i, (start, length, speed, window_speed, gain) in enumerate((
        (.006, .85, .94, 1.03, .48),
        (.000, .74, 1., .95, .53),
        (.008, 1.32, 1.06, 1.10, .41),
        (.015, 1.25, 1.02, .99, .32),
    ), 1):
        glass = layers(
            (0., 1., clip(f"break{i}", start, length, speed, 120, 14400, .001, .052)),
            (.014, gain, clip("window", .065, 1.2 / window_speed, window_speed,
                              240, 10400, .002, .092)))
        yield f"Glass{i}", -25., glass

    # Bonnet resonance follows a different sheet impact for each variation.
    for i, (at, speed, bonnet_speed, gain) in enumerate((
        (.318, 1.08, .96, .76),
        (2.369, .99, 1.11, .83),
        (3.407, 1.12, 1.03, .67),
        (4.434, 1.04, .98, .73),
    ), 1):
        panel = layers(
            (0., 1., clip("sheet", at, .76, speed, 88, 12500, .001, .119)),
            (.002, gain, clip("bonnet", .005, .826, bonnet_speed, 92, 11500, .001, .146)),
            (.003, .29, clip("hit", .007, .235, speed, 65, 560, .002, .073)))
        yield f"Panel{i}", -25., panel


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
