"""Render the three generic Rebite vehicle loops from the Shadyport source bank."""
from pathlib import Path
import hashlib

import numpy as np
from scipy import signal
from scipy.io import wavfile

ROOT = Path(__file__).resolve().parents[2]
BANK = ROOT / "Assets/Partilhados/Audio/ApoioV2"
DEST = ROOT / "Assets/Veiculos/Audio/Rebite"
SR = 48000


def source(path):
    rate, pcm = wavfile.read(path)
    assert pcm.ndim == 1 and pcm.dtype.kind == "i"
    x = pcm.astype(float) / 2 ** (pcm.itemsize * 8 - 1)
    return signal.resample_poly(x, SR, rate)


def overlap(x, seconds):
    """Place an equal-power crossfade inside the file, leaving adjacent PCM at wrap."""
    n = round(SR * seconds)
    theta = np.linspace(0, np.pi / 2, n)
    return np.r_[x[n:-n], x[-n:] * np.cos(theta) + x[:n] * np.sin(theta)]


def texture(x):
    return x * min(.11 / np.std(x), .89 / np.max(np.abs(x)))


def repeat(x, t, speed=1.):
    return np.interp(t * speed * SR, np.arange(len(x)), x, period=len(x))


def tyre_noise(rng, low, high):
    sos = signal.butter(2, (low, high), fs=SR, btype="bandpass", output="sos")
    return texture(overlap(signal.sosfilt(sos, rng.normal(size=6 * SR)), .23))


def render():
    # The variable engine gain moves outside the single pre-mixed voice.
    rough = source(BANK.with_name("ApoioV2Fontes") / "engine.wav")
    rough = texture(overlap(rough[5200:-5600], .42))
    t = np.arange(round(8.35 * SR)) / SR
    bed = .235 * repeat(source(BANK / "EngineLoop.wav"), t) + .18 * repeat(rough, t, .93)
    bed = overlap(bed, .35)
    # Eight seconds preserve whole periods of the quarter-frequency modulation.
    r = np.arange(len(bed)) * (2 * np.pi * 43 / SR)
    pulse = (np.sin(r + .16 * np.sin(.5 * r)) + .53 * np.sin(2 * r)
             + .21 * np.sin(4 * r + .35) + .12 * np.sin(7 * r))
    yield "Engine", 2 * (bed + .017 * pulse * (1 + .44 * np.sin(r / 4)))

    rng = np.random.default_rng(1284)
    road = tyre_noise(rng, 130, 930)
    air = tyre_noise(rng, 410, 5200)
    yield "Road", 4 * (.135 * road + .016 * air)

    t = np.arange(round(6.32 * SR)) / SR
    skid = repeat(source(BANK / "GT_Skid.wav"), t, 1.13)
    # A separate noise realization keeps the slipping tyre independent of Road.
    grit = repeat(tyre_noise(rng, 130, 930), t, 1.2)
    yield "Slip", 3 * overlap(.24 * grit + skid * (.15 + .08 * np.sin(t * 38)), .32)


def main():
    DEST.mkdir(parents=True, exist_ok=True)
    for name, x in render():
        pcm = np.rint((x - np.mean(x)) * 32767)
        assert np.max(np.abs(pcm)) < 32767
        path = DEST / (name + ".wav")
        wavfile.write(path, SR, pcm.astype("<i2"))
        rate, decoded = wavfile.read(path)
        assert rate == SR and decoded.dtype == np.int16 and np.array_equal(decoded, pcm)
        y = pcm / 32768
        true_peak = np.max(np.abs(signal.resample_poly(y, 4, 1, padtype="wrap")))
        delta = abs(pcm[0] - pcm[-1])
        assert delta < np.percentile(abs(np.diff(pcm)), 99) and true_peak < .90
        print(f"{name} {len(y)/SR:.2f}s  RMS {20*np.log10(np.std(y)):.2f} dBFS  "
              f"4x {20*np.log10(true_peak):.2f} dBTP  seam {delta:.0f} LSB  "
              f"{hashlib.sha256(path.read_bytes()).hexdigest()}")


if __name__ == "__main__":
    main()
