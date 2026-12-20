"""Rebuild RepairKit from ElevenLabs takes with numpy, scipy and soundfile."""
from pathlib import Path

import numpy as np
import soundfile as sf
from scipy import signal
from scipy.io import wavfile

BANK = Path(__file__).resolve().parents[2] / "Assets/Partilhados/Audio/Screwdriver"
SR = 48000
TURNS = ((.96, 1.28), (1.45, 1.78), (3., 3.33), (3.92, 4.25), (4.88, 5.17))
# Take number and start in milliseconds, before snapping to the first tooth.
CUTS = {
    "A": [(1, 260), (4, 225), (1, 1360), (5, 725), (11, 2360)],
    "B": [(5, 220), (1, 2150), (11, 265), (4, 1620), (1, 1490)],
    "C": [(11, 2430), (5, 935), (4, 257), (1, 2270), (5, 410)],
}


def rms(x):
    return np.sqrt(np.mean(x ** 2))


def extract(number, offset, length):
    raw, rate = sf.read(BANK / "Originais" / f"{number:02}.mp3", always_2d=True)
    mono = signal.resample_poly(raw.mean(axis=1), SR, rate)
    filtered = signal.sosfilt(signal.butter(2, 130, "highpass", fs=SR, output="sos"), mono)
    start = offset * 48
    region = filtered[start:start + length]
    onset = np.flatnonzero(abs(region) > abs(region).max() * .18)[0]
    clip = filtered[start + onset - 240:start + onset - 240 + length].copy()
    clip[:192] *= np.sin(np.linspace(0, np.pi / 2, 192)) ** 2
    clip[-1200:] *= np.cos(np.linspace(0, np.pi / 2, 1200)) ** 2
    return clip / rms(clip)


def render(tenths, take):
    out = np.zeros(tenths * SR // 10)
    windows = []
    for (a, b), cut, gain in zip(TURNS, CUTS[take], (1, .91, 1.04, .96, 1.07)):
        start, end = (round(t * SR * tenths / 60) for t in (a, b))
        clip = extract(*cut, round((b - a) * SR))
        if tenths == 65:
            clip = signal.resample_poly(clip, 13, 12)
        out[start:end] = gain * clip[:end-start]
        windows.append((start, end))
    out = .86 * np.tanh(out * (.044 / rms(out)) / .86)
    pcm = np.rint(32767 * out).astype("<i2")
    return pcm, windows


if __name__ == "__main__":
    for duration in (60, 65):
        for variant in CUTS:
            path = BANK / f"RepairKit_{duration}_{variant}.wav"
            data, turns = render(duration, variant)
            wavfile.write(path, SR, data)
            rate, check = wavfile.read(path)
            assert rate == SR and check.dtype == np.int16 and check.shape == (duration * SR // 10,)
            x = check / 32768.
            assert abs(x).max() < .9 and .036 < rms(x) < .045
            peaks = []
            remaining = x.copy()
            for a, b in turns:
                active = np.flatnonzero(abs(x[a:b]) > .01)
                assert active[0] < .02 * SR and active[-1] > .55 * (b-a)
                assert np.diff(active).max() < .16 * SR and rms(x[a:b]) > .05
                peaks.append(round((a + abs(x[a:b]).argmax()) / SR, 4))
                remaining[a:b] = 0
            assert not remaining.any()
            print(path.name, len(x), round(abs(x).max(), 4), round(rms(x), 5), peaks)
