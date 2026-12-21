"""Rebuild just the nine Doca/Baía footfalls and purchase cues.

Run python -B Tools/Audio/render_support_v3.py [--out output/check].
Sources.zip keeps selected 24-bit takes and the local Stable Audio 3 generation
records, including prompts and seeds. See Tools/Audio/README.md for licensing.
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
BANK = ROOT / "Assets/Shared/Audio/SupportV3"
SR = 48000


@lru_cache(None)
def take(name):
    with ZipFile(BANK / "Sources.zip") as archive:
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


def steps():
    # Each surface shares the same four shoe contacts. The sole is muted on
    # sand, where most of the detail comes from short, offset granular scuffs.
    for i, (shoe, pavement, trail, dune, speed) in enumerate((
        (.634, .286, .081, .627, 1.02),
        (1.293, 1.651, .354, 1.456, .98),
        (2.346, 2.288, .697, 2.704, 1.04),
        (3.034, 2.921, 1.612, .721, 1.00),
    ), 1):
        body = clip("sole", shoe, .114, speed * .77, 95, 360, .003, .051)
        sand = layers(
            (0., .89, body),
            (.002, .66, clip("path", trail, .106, speed * .91, 310, 5300, .003, .036)),
            (.014, .54, clip("dune", dune, .125, speed * .91, 960, 5100, .018, .056)))
        hard = layers(
            (0., 1., body),
            (.001, .86, clip("paving", pavement, .125, speed, 180, 5100, .002, .048)))
        yield f"Step{i}", -30., sand
        yield f"Hard{i}", -30., hard


def purchase():
    # Drawer, coin and a single damped brass bell. Cut before the second clack.
    t = np.arange(round(.227 * SR)) / SR
    ring = np.sin(2 * np.pi * 1568 * t) + .32 * np.sin(2 * np.pi * 3312 * t)
    ring *= np.exp(-t / .061) * np.minimum(1., t / .004) * np.minimum(1., t[::-1] / .034)
    return layers(
        (0., .84, clip("till", .143, .075, 1.07, 190, 3800, .001, .018)),
        (.049, .77, clip("coins", .614, .134, .94, 430, 6800, .003, .035)),
        (.076, .51, ring),
        (.065, .59, clip("till", .226, .22, 1.17, 440, 5200, .004, .097)))


def render(out):
    out.mkdir(exist_ok=True, parents=True)
    for name, target, x in [*steps(), ("Purchase", -26., purchase())]:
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
