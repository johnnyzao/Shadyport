"""Monta Cocaine_32_A/B (3,2 s, mono PCM16 48 kHz) a partir das tomadas Discreta A e B do ElevenLabs.

Corre com: blender -b --python Assets/Shared/Audio/Cocaine/mix_cocaine.py -- Source_Discreet_A.mp3 Source_Discreet_B.mp3
As fontes são as tomadas originais (ElevenLabs Sound Effects v3, nó Q58qi7aPlNcE895As4gQ do flow akG821Q3ZQOVhj8UuUnj).
O início da fungadela fica aos 1,20 s, quando o punho chega ao nariz na animação Costas da mão (toque aos 1,16 s).
"""
import sys, wave
from pathlib import Path
import aud, numpy as np

RATE, LENGTH, NOSE = 48000, 3.2, 1.20
HERE = Path(__file__).resolve().parent
sources = sys.argv[sys.argv.index("--")+1:]
for take, source in zip("AB", sources):
    x = aud.Sound(source).resample(RATE, False).rechannel(1).data()[:, 0].astype(np.float64)
    # Pico de energia (150 ms) e recuo até o envelope de 10 ms cair abaixo de 15% do máximo, como na preview.
    w = int(RATE*.15); energy = np.convolve(x*x, np.ones(w), "valid"); at = int(np.argmax(energy)) + w//2
    e = int(RATE*.01); env = np.abs(x[:len(x)//e*e]).reshape(-1, e).max(1)
    o = min(len(env)-1, at//e)
    while o > 0 and env[o-1] > env.max()*.15: o -= 1
    onset = o*e
    out = np.zeros(int(RATE*LENGTH))
    start = int(RATE*NOSE) - onset
    src = x[max(0, -start):]; dst = max(0, start)
    n = min(len(src), len(out)-dst); out[dst:dst+n] = src[:n]
    # Rampas de 5 ms nas pontas do som e silêncio exato no primeiro e no último fotograma.
    r = int(RATE*.005); seg = out[dst:dst+n]; seg[:r] *= np.linspace(0, 1, r); seg[-r:] *= np.linspace(1, 0, r)
    # Pico a -10 dBFS: mais leve do que os outros consumíveis (−2 a −9 dBFS), mas audível na mistura.
    out *= 10**(-10/20)/np.abs(out).max()
    out[0] = out[-1] = 0
    pcm = np.clip(np.round(out*32767), -32768, 32767).astype("<i2")
    with wave.open(str(HERE/f"Cocaine_32_{take}.wav"), "wb") as f:
        f.setnchannels(1); f.setsampwidth(2); f.setframerate(RATE); f.writeframes(pcm.tobytes())
    print(f"Cocaine_32_{take}: início da fonte {onset/RATE:.3f} s -> {NOSE:.2f} s, pico {20*np.log10(np.abs(out).max()):.1f} dBFS")
