"""Rebuild the two kill cues from raw/. Usage: python Assets/Shared/Audio/KillBone/mix.py [folder]"""
import sys
from pathlib import Path

import numpy as np
import soundfile as sf
from scipy.signal import butter, fftconvolve, resample, sosfilt

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[3] / '.agents/skills/shadyport-sound/scripts'))
import clean_sound as c

SR = 48000
N = int(1.35 * SR)
PRE = int(.006 * SR)
LEVEL = -5  # dB below the other kill cues. The user asked for a subtler sound.
rng = np.random.default_rng(7)  # Room tail. The takes must be built in order, A then B.


def pass_filter(x, frequency, kind):
    return sosfilt(butter(2, frequency, kind, fs=SR, output='sos'), x)


def take(name, post, tone=0, high=35, fade=.5):
    """One recording, cut at its real onset and levelled."""
    x = c.read(str(HERE / 'raw' / f'{name}.mp3'))
    if tone:
        x = resample(x, int(len(x) * 2 ** (-tone / 12)))
    onset = int(np.argmax(abs(x) > abs(x).max() * .25))
    start = max(0, onset - PRE)
    x = x[start:start + int(post * SR)].copy()
    onset -= start
    x = pass_filter(x, high, 'highpass')
    x[:onset + 1] *= np.linspace(0, 1, onset + 1) ** 2
    tail = int(fade * len(x))
    x[-tail:] *= np.cos(np.linspace(0, np.pi / 2, tail)) ** 2
    return x * 10 ** ((-20 - c.loudness(x)) / 20), onset


def sub(start, end, seconds):
    """Low body with a fast drop in pitch."""
    t = np.arange(int(seconds * SR)) / SR
    x = np.sin(2 * np.pi * np.cumsum(end + (start - end) * np.exp(-t / .035)) / SR)
    x = np.tanh(2 * x) * np.minimum(1, t / .002)
    k = int(.4 * len(x))
    x[k:] *= np.cos(np.linspace(0, np.pi / 2, len(x) - k)) ** 2
    return x * .08, 0


def put(mix, sound, at, db, pan=0.):
    x, onset = sound
    i = int(at * SR) + PRE - onset
    x = x[max(0, -i):]
    i = max(0, i)
    x = x[:N - i] * 10 ** (db / 20)
    angle = (pan + 1) * np.pi / 4
    mix[i:i + len(x), 0] += x * np.cos(angle) * 1.414
    mix[i:i + len(x), 1] += x * np.sin(angle) * 1.414


def stereo(x, frequency, kind):
    return np.stack([pass_filter(x[:, i], frequency, kind) for i in (0, 1)], 1)


def build(name, folder, snap, crack, left, right, end, gap):
    hits, detail = np.zeros((N, 2)), np.zeros((N, 2))
    # The bullet goes in.
    put(hits, take(snap, .09, 1), 0, -7)
    put(hits, sub(150, 62, .07), 0, -3)
    # The skull cracks.
    put(hits, take(crack, .4, -1), gap, 3)
    put(hits, sub(130, 46, .62), gap, 1)
    # Shards on both sides, then two last ticks as the notes fall.
    put(detail, take(left, .75, high=700, fade=.6), gap + .012, -7, -.85)
    put(detail, take(right, .75, high=700, fade=.6), gap + .016, -7, .85)
    put(detail, take(end, .16, 3, high=300), gap + .30, -11, .4)
    put(detail, take(end, .14, 6, high=500), gap + .39, -14, -.5)
    y = hits + detail * 2.1
    n = int(.38 * SR)
    room = rng.standard_normal((n, 2)) * np.exp(-np.arange(n) / SR / .075)[:, None]
    room = pass_filter(room.T, 7000, 'lowpass').T
    room /= np.sqrt((room ** 2).sum(0))
    send = stereo(y, 250, 'highpass')
    y = y + np.stack([fftconvolve(send[:, i], room[:, i])[:N] for i in (0, 1)], 1) * 10 ** (-13 / 20)
    # Soft top: the cue sits under the shots.
    y = y + .3 * stereo(y, 5000, 'highpass')
    y = stereo(y, 9000, 'lowpass')
    y /= abs(y).max()
    y = np.tanh(1.3 * y) / np.tanh(1.3)
    for _ in range(14):
        y *= 10 ** ((-14.1 - max(c.loudness(y[:, 0]), c.loudness(y[:, 1]))) / 20)
        k = abs(y) > .7
        y[k] = np.sign(y[k]) * (.7 + .22 * np.tanh((abs(y[k]) - .7) / .22))
    y *= 10 ** (LEVEL / 20)
    y[:2] = 0
    y[-4800:] *= np.linspace(1, 0, 4800)[:, None] ** 2
    y[-240:] = 0
    sf.write(str(folder / f'{name}.wav'), y, SR, subtype='PCM_16')


if __name__ == '__main__':
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else HERE
    out.mkdir(parents=True, exist_ok=True)
    build('Series13_Bone_A', out, 'snap1', 'bone4', 'shards1', 'shards2', 'bone2', .085)
    build('Series13_Bone_B', out, 'snap2', 'bone2', 'shards3', 'shards4', 'bone3', .105)
