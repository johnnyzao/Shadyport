"""Build the seven Urus engine layers and the demo from the original takes.
Run from the project root: python output/auroch-engine/tools/build.py"""
from fractions import Fraction
from pathlib import Path
import wave
import av
import numpy as np
from scipy.ndimage import map_coordinates, median_filter
from scipy.signal import butter, correlate, istft, resample_poly, sosfiltfilt, stft

SR = 48000
HERE = Path(__file__).resolve().parent.parent
LEVEL = dict(Idle=-22.4, KeyStart=-21.2, Torque=-16.6, Bass=-13.7, Exhaust=-15.4, Intake=-15.9, Shift=-9.03)  # Lambo RMS
ORDER1 = 46.45   # Hz, crankshaft rotation heard in load1 (partials at 2, 3, 4, 5 times this)
FIRING = 290.0   # Hz of Torque at pitch 1 (4th order of a V8); the game reaches 1.13x, about 4900 rpm
SPEED = FIRING / (4 * ORDER1)
CATCH = 1.5
db = lambda v: 20 * np.log10(max(float(v), 1e-9))
rms = lambda x: np.sqrt(np.mean(x ** 2))


def take(name):
    with av.open(str(HERE / "originals" / (name + ".mp3"))) as c:
        r = av.AudioResampler(format="fltp", layout="mono", rate=SR)
        return np.concatenate([g.to_ndarray()[0] for f in c.decode(audio=0) for g in r.resample(f)]).astype(float)


def speed(x, ratio):
    f = Fraction(1 / ratio).limit_denominator(400)
    return resample_poly(x, f.numerator, f.denominator)


def band(x, lo=None, hi=None, order=4):
    if lo: x = sosfiltfilt(butter(order, lo, "high", fs=SR, output="sos"), x)
    if hi: x = sosfiltfilt(butter(order, hi, "low", fs=SR, output="sos"), x)
    return x


def cross(a, b):
    """Constant power crossfade that also holds the level when both sides are in phase."""
    t = np.linspace(0, np.pi / 2, len(a)); c, s = np.cos(t), np.sin(t)
    rho = np.clip((a * b).mean() / (rms(a) * rms(b) + 1e-12), 0, 1)
    return (a * c + b * s) / np.sqrt(1 + 2 * rho * c * s)


def extend(x, length, lo, fade=.18):
    """Append the take to itself from the point near `lo` seconds that best matches the ending."""
    F = int(fade * SR)
    while len(x) < length:
        a, w = int(lo * SR), int(.25 * SR)
        k = a + int(np.argmax(correlate(x[a:a + F + w], x[-F:], "valid")))
        x = np.r_[x[:-F], cross(x[-F:], x[k:k + F]), x[k + F:]]
    return x


def loop_start(x, L, F):
    """Start that makes head and tail line up best."""
    starts = range(0, len(x) - L - F, 7)
    score = [np.dot(x[s:s + F:4], x[s + L:s + L + F:4]) / (rms(x[s:s + F:4]) * rms(x[s + L:s + L + F:4])) for s in starts]
    k = int(np.argmax(score)); print("  loop match %.2f at %.2f s" % (score[k] / (F / 4), starts[k] / SR))
    return starts[k]


def loop(x, seconds, fade=.18, start=None):
    L, F = round(seconds * SR), int(fade * SR)
    s = loop_start(x, L, F) if start is None else start
    y = x[s:s + L].copy()
    y[:F] = cross(x[s + L:s + L + F], x[s:s + F])
    return y


def level(x, name, ceiling=-4.0):
    x = x * 10 ** (LEVEL[name] / 20) / rms(x)
    top = 10 ** (ceiling / 20)
    if abs(x).max() > top:  # soft knee, only on the few peaks above it
        knee = top * .7; over = abs(x) > knee
        print("  %s soft knee on %.3f%% of samples" % (name, 100 * over.mean()))
        x[over] = np.sign(x[over]) * (knee + (top - knee) * np.tanh((abs(x[over]) - knee) / (top - knee)))
    return x


def save(name, x):
    pcm = np.round(np.clip(x, -1, 1) * 32767).astype("<i2")
    with wave.open(str(HERE / f"auroch_{name}.wav"), "wb") as w:
        w.setparams((1, 2, SR, 0, "NONE", "")); w.writeframes(pcm.tobytes())
    return pcm / 32768


out = {}
# Torque and Exhaust: same take, position and speed, so they stay in phase.
raw = take("load1")[int(.1 * SR):-int(.1 * SR)]
load = extend(speed(raw, SPEED), int(7.6 * SR), .3)
start = loop_start(load, 303360, int(.18 * SR))
out["Torque"] = level(loop(band(load, 45), 6.32, start=start), "Torque")
out["Exhaust"] = level(loop(band(load, 45, 490), 6.32, start=start), "Exhaust")

# Bass: crank orders 2 to 6 with the strength measured in load1. The game plays it at 2.0x when
# Torque is at 1.13x, so it is tuned to match there. Whole cycles, too short a loop for noise.
P = abs(np.fft.rfft(raw * np.hanning(len(raw)))) ** 2; q = np.fft.rfftfreq(len(raw), 1 / SR)
f = FIRING / 2 * 1.13 / 2; L = round(24 / f * SR); t = np.arange(L) / L
out["Bass"] = level(sum(np.sqrt(P[abs(q - n * ORDER1) < 4].sum()) * min(1, (2 / n) ** 1.2) * np.sin(2 * np.pi * 12 * n * t)
                        for n in range(2, 7)), "Bass")
print("bass", round(f, 1), "Hz, speed", round(SPEED, 3))

# Intake: another take. The game never changes its pitch, so fixed notes are flattened into air.
air = extend(take("load2")[SR // 20:-SR // 20], int(6 * SR), .3)
_, _, Z = stft(air, SR, nperseg=8192, noverlap=6144)
mag = np.sqrt((abs(Z) ** 2).mean(1)); Z *= np.minimum(1, 1.1 * median_filter(mag, 121) / (mag + 1e-12))[:, None]
air = band(istft(Z, SR, nperseg=8192, noverlap=6144)[1], 430, 4900, 2)
out["Intake"] = level(loop(air, 4.0), "Intake")

# Idle: steady part of the start take, 56 Hz firing (about 840 rpm).
first = band(take("start2"), 24, None, 2)
idle = extend(first[int(4.0 * SR):int(8.85 * SR)], int(7.4 * SR), .2)
out["Idle"] = level(loop(idle, 6.0), "Idle")

# Shift: same plain low push as the other cars, lower for the heavier body.
out["Shift"] = .5 * np.sin(2 * np.pi * 72 * np.arange(SR) / SR)

# KeyStart: starter extended at its own pitch, catch at 1.5 s, natural flare, then the idle layer itself.
n = 164278; F = int(.03 * SR)
e = np.array([rms(first[i:i + 240]) for i in range(int(.8 * SR), int(1.1 * SR), 240)])
hit = int(.8 * SR) + int(np.argmax(e > .4 * e.max())) * 240 - 240; print("catch in take", hit / SR)
crank = extend(first[int(.08 * SR):hit - int(.02 * SR)], int((CATCH + .1) * SR), .24, .05)
at = int(CATCH * SR)
key = np.zeros(n); key[:at] = crank[:at] * 10 ** (-16.5 / 20) * rms(first[hit:hit + SR // 2]) / rms(crank[int(.4 * SR):at])  # starter 16.5 dB under the catch
body = first[hit - F:]; m = min(len(body), n - at + F)
key[at - F:at] *= np.cos(np.linspace(0, np.pi / 2, F))
body = body[:m].copy(); body[:F] *= np.sin(np.linspace(0, np.pi / 2, F))
t = np.arange(m) / SR - F / SR
body *= 10 ** (np.interp(t, [0, .9, 1.5], [0, 0, -2]) / 20)
key[at - F:at - F + m] += body
key *= 10 ** (LEVEL["KeyStart"] / 20) / rms(key)
# Settle: 0.6 s fade to the idle layer at the level the game gives it (.24 against .34).
a, X = at + int(1.0 * SR), int(.6 * SR); tail = out["Idle"][-(n - a):] * .24 / .34
key[a:a + X] = cross(key[a:a + X], tail[:X]); key[a + X:] = tail[X:]
fade = int(.2 * SR); key[-fade:] *= np.cos(np.linspace(0, np.pi / 2, fade)); key[:240] *= np.linspace(0, 1, 240)
out["KeyStart"] = level(key, "KeyStart", -5.5)

out = {k: save(k, v) for k, v in out.items()}


def demo(seconds=10.4):
    """The mix of AShadyportCar at the car, with the three-gear SUV box, and no road, wind or echo."""
    step = 480; dt = step / SR; N = int(seconds * SR / step)
    T = np.arange(N) * dt; SH = .29
    V = np.interp(T, [0, 4.4, 7.1, 9.8, 10.4], [0, 0, .43, .68, .685]); gas = np.where((T > 4.35) & (T < 9.9), 1., 0.)
    lim = [.43, .74, 1.]; unit = lambda v: min(1., max(0., v))
    gear, rev, shift, frm, hold, load = 1, 0., 0., 0., 0., 0.
    G = {k: np.zeros(N) for k in out}; R = {k: np.ones(N) for k in out}; pedal = 0.
    for i in range(N):
        v = V[i]; pedal += (gas[i] - pedal) * min(1, dt * 9); hold -= dt
        if hold <= 0 and gear < 3 and v >= lim[gear - 1]:
            gear += 1; frm = rev; shift = SH; hold = 1.05; print("  shift at %.2f s, rev %.2f" % (T[i], rev))
        if v < .015: gear = 1; shift = hold = 0.
        ph = unit(1 - shift / SH); cut = (4 * ph * (1 - ph)) ** 2
        c = unit(1 - (ph - .81) ** 2 / .0361); impact = .55 * c * c if shift > 0 else 0.
        wheel = v / lim[gear - 1]; target = unit(wheel + pedal * .23 * unit(1 - wheel * 1.65))
        rev = frm + (target - frm) * ph * ph * (3 - 2 * ph) if shift > 0 else rev + (target - rev) * unit(dt * (7 if target > rev else 5))
        load = pedal * (1 - .45 * cut); shift = max(0, shift - dt)
        left = max(0, n / SR - T[i]); run = max(1 - unit(left / .2), min(1, v * 12))
        rg, dip = .31 + .21 * rev, 1 - .26 * cut; eg = run * rg * dip; pull = load * (.66 + .34 * rev)
        G["KeyStart"][i] = .34 * (1 - .8 * run)
        G["Idle"][i] = run * (.24 - .21 * rev); R["Idle"][i] = 1 + .88 * rev
        G["Torque"][i] = eg * (1.35 * .105 * rev + .6 * pull + .008)
        G["Exhaust"][i] = eg * (.012 + .135 * rev * (1 - .57 * load)); R["Torque"][i] = R["Exhaust"][i] = .31 + .82 * rev
        G["Bass"][i] = eg * 4 * (.010 + .015 * pull + .021 * rev) * min(1, rev * 4); R["Bass"][i] = .248 + 1.752 * rev
        G["Intake"][i] = eg * 10 * (.007 * pull + .015 * pull * rev + .002 * rev + .007 * cut)
        G["Shift"][i] = run * .034 * impact
    M = N * step; s = np.arange(M) / step; mix = np.zeros(M)
    for k, x in out.items():
        g = np.interp(s, np.arange(N), G[k]); pos = np.cumsum(np.interp(s, np.arange(N), R[k]))
        y = np.pad(x, (0, M))[:M] if k == "KeyStart" else map_coordinates(x, [pos % len(x)], order=3, mode="grid-wrap")
        mix += g * y
    mix[-int(.35 * SR):] *= np.cos(np.linspace(0, np.pi / 2, int(.35 * SR)))
    return mix * 10 ** (-3 / 20) / abs(mix).max()


save("demo", demo())
