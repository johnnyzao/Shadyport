"""Drawer opening, proposal Direto: a wooden slide with no knock. python Assets/Shared/Audio/Furniture/mix.py [folder]"""
import sys
from pathlib import Path
import numpy as np
import soundfile as sf

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[3] / ".agents/skills/shadyport-sound/scripts"))
import clean_sound as c

SR = 48000
CENTRES = [30, 90, 160, 250, 375, 575, 850, 1250, 2000, 3200, 6000, 12000]
WANTED = [-26, -7, -6, -6, -9, -12, -16, -19, -25, -30, -34, -50]  # dB per band
EDGES = [60, 120, 200, 300, 450, 700, 1000, 1500, 2500, 4000, 8000]


def tone(x):
    spectrum = np.fft.rfft(x)
    f = np.fft.rfftfreq(len(x), 1/SR)
    power = abs(spectrum)**2
    gain = [-30]
    for i, (a, b) in enumerate(zip(EDGES, EDGES[1:])):
        gain.append(np.clip(WANTED[i+1] - 10*np.log10(power[(f >= a) & (f < b)].sum()/power.sum() + 1e-9), -14, 12))
    gain.append(-40)
    return np.fft.irfft(spectrum*10**(np.interp(np.log(np.maximum(f, 20)), np.log(CENTRES), gain)/20), len(x))


def pull(name, start, seconds=.78, fade=.38, loudness=-22):
    s = c.read(str(HERE / "raw" / f"{name}.mp3"))[int(start*SR):int((start+seconds)*SR)].copy()
    s = np.pad(s, (0, int(seconds*SR) - len(s)))
    w = int(.09*SR)
    s = tone(s/(np.sqrt(np.convolve(s**2, np.ones(w)/w, "same")) + 1e-5)**.6)
    for span in (.05, .02):  # flatten stray knocks: nothing stands far above the roll
        window = np.hanning(int(span*SR))
        level = np.sqrt(np.convolve(s**2, window/window.sum(), "same")) + 1e-6
        ratio = level/np.median(level)
        smooth = np.hanning(481)
        gain = np.convolve(np.pad(np.clip(ratio, .8, 1.25)/ratio, 480, "edge"), smooth/smooth.sum(), "same")[480:-480]
        s = s*np.minimum(gain, 2.5)
    i, j = int(.045*SR), int(fade*SR)
    s[:i] *= np.sin(np.linspace(0, np.pi/2, i))**2
    s[-j:] *= np.cos(np.linspace(0, np.pi/2, j))**2.4
    for _ in range(3):
        s *= 10**((loudness - c.loudness(s))/20)
    s[:2] = s[-2:] = 0
    return np.r_[np.zeros(480), s, np.zeros(480)]


if __name__ == "__main__":
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else HERE
    out.mkdir(parents=True, exist_ok=True)
    for take, args in {"A": ("fundo3", .1), "B": ("fundo1", .12)}.items():
        sf.write(out / f"Drawer_{take}.wav", pull(*args), SR, subtype="PCM_16")
