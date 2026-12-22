"""Rebuild the four kill grunts from raw/. Usage: python Assets/Shared/Audio/KillGrunts/mix.py [folder]"""
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[3] / '.agents/skills/shadyport-sound/scripts'))
from clean_sound import SR, butter, loudness, np, read, resample_poly, sf, sosfilt

# Name: source, start and end of the grunt in seconds.
TAKES = {'Series13_Hush_A': ('comic1', 9.56, 9.85), 'Series13_Hush_B': ('comic2', 9.09, 9.35),
         'Series13_Raven_A': ('woman1', 5.92, 6.22), 'Series13_Raven_B': ('woman3', 6.61, 6.92)}


def grunt(source, start, end):
    x = read(str(HERE / 'raw' / f'{source}.mp3'))[int((start - .02) * SR):int((end + .03) * SR)]
    # Retro: 11 025 Hz and about 100 steps per side.
    x = resample_poly(sosfilt(butter(6, 4800, 'lowpass', fs=SR, output='sos'), x), 11025, SR)
    x = resample_poly(np.round(x / abs(x).max() * 100) / 100, SR, 11025)
    x = sosfilt(butter(2, 80, 'highpass', fs=SR, output='sos'), x)
    on = np.flatnonzero(abs(x) > abs(x).max() * .03)
    x = x[max(0, on[0] - 96):on[-1] + 480].copy()
    x[:96] *= np.linspace(0, 1, 96)
    fade = min(1920, len(x) // 5)
    x[-fade:] *= np.cos(np.linspace(0, np.pi / 2, fade)) ** 2
    # Same loudness as Series13_Safe, the cue they replace.
    for _ in range(8):
        x *= 10 ** ((-14.1 - loudness(x)) / 20)
        hot = abs(x) > .6
        x[hot] = np.sign(x[hot]) * (.6 + .25 * np.tanh((abs(x[hot]) - .6) / .25))
    x[:2] = 0
    return np.r_[x, np.zeros(240)]


out = Path(sys.argv[1]) if len(sys.argv) > 1 else HERE
out.mkdir(parents=True, exist_ok=True)
for name, take in TAKES.items():
    sf.write(str(out / f'{name}.wav'), grunt(*take), SR, subtype='PCM_16')
