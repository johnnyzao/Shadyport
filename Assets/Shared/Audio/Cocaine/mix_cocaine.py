"""Assembles Cocaine_32_A/B (3.2 s, mono PCM16 48 kHz) from the ElevenLabs takes Discreta A and B.

Run with: blender -b --python Assets/Shared/Audio/Cocaine/mix_cocaine.py -- Source_Discreet_A.mp3 Source_Discreet_B.mp3
The sources are the original takes (ElevenLabs Sound Effects v3, node Q58qi7aPlNcE895As4gQ of flow akG821Q3ZQOVhj8UuUnj).
The start of the sniff sits at 1.20 s, when the fist reaches the nose in the Costas da mão animation (touch at 1.16 s).
"""
import sys, wave
from pathlib import Path
import aud, numpy as np

RATE, LENGTH, NOSE = 48000, 3.2, 1.20
HERE = Path(__file__).resolve().parent
sources = sys.argv[sys.argv.index("--")+1:]
for take, source in zip("AB", sources):
    x = aud.Sound(source).resample(RATE, False).rechannel(1).data()[:, 0].astype(np.float64)
    # Energy peak (150 ms) and fall back until the 10 ms envelope drops below 15% of the maximum, as in the preview.
    w = int(RATE*.15); energy = np.convolve(x*x, np.ones(w), "valid"); at = int(np.argmax(energy)) + w//2
    e = int(RATE*.01); env = np.abs(x[:len(x)//e*e]).reshape(-1, e).max(1)
    o = min(len(env)-1, at//e)
    while o > 0 and env[o-1] > env.max()*.15: o -= 1
    onset = o*e
    out = np.zeros(int(RATE*LENGTH))
    start = int(RATE*NOSE) - onset
    src = x[max(0, -start):]; dst = max(0, start)
    n = min(len(src), len(out)-dst); out[dst:dst+n] = src[:n]
    # 5 ms ramps at the ends of the sound and exact silence on the first and last frame.
    r = int(RATE*.005); seg = out[dst:dst+n]; seg[:r] *= np.linspace(0, 1, r); seg[-r:] *= np.linspace(1, 0, r)
    # Peak at -10 dBFS: lighter than the other consumables (−2 to −9 dBFS), but audible in the mix.
    out *= 10**(-10/20)/np.abs(out).max()
    out[0] = out[-1] = 0
    pcm = np.clip(np.round(out*32767), -32768, 32767).astype("<i2")
    with wave.open(str(HERE/f"Cocaine_32_{take}.wav"), "wb") as f:
        f.setnchannels(1); f.setsampwidth(2); f.setframerate(RATE); f.writeframes(pcm.tobytes())
    print(f"Cocaine_32_{take}: source onset {onset/RATE:.3f} s -> {NOSE:.2f} s, peak {20*np.log10(np.abs(out).max()):.1f} dBFS")
