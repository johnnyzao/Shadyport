"""Build the seven R34 engine layers and the demo from the original takes.
Run from the project root: python output/nightline-engine/build.py"""
from fractions import Fraction
from pathlib import Path
import wave
import av
import numpy as np
from scipy.ndimage import map_coordinates, median_filter, gaussian_filter1d
from scipy.signal import butter, correlate, istft, resample_poly, sosfiltfilt, stft

SR = 48000
HERE = Path(__file__).resolve().parent
LEVEL = dict(Idle=-22.4, KeyStart=-21.2, Torque=-16.6, Bass=-13.7, Exhaust=-15.4, Intake=-15.9, Shift=-9.0)  # Lambo RMS
FIRING = 360.0  # Hz of Torque at pitch 1; the game reaches 1.13x, about 8100 rpm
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
    return starts[int(np.argmax(score))]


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
        x[over] = np.sign(x[over]) * (knee + (top - knee) * np.tanh((abs(x[over]) - knee) / (top - knee)))
    return x


def save(name, x):
    pcm = np.round(np.clip(x, -1, 1) * 32767).astype("<i2")
    with wave.open(str(HERE / f"nightline_{name}.wav"), "wb") as w:
        w.setparams((1, 2, SR, 0, "NONE", "")); w.writeframes(pcm.tobytes())
    return pcm / 32768


out = {}
# Torque and Exhaust: same take, position and speed, so they stay in phase.
load = take("load_4")[int(.05 * SR):-int(.05 * SR)]
load = extend(speed(load, FIRING / 266.2), int(8.0 * SR), .3)
start = loop_start(load, 303360, int(.18 * SR))
bright = band(load, 55) + .55 * band(load, 1300, order=2)  # metallic edge
out["Torque"] = level(loop(bright, 6.32, start=start), "Torque")
out["Exhaust"] = level(loop(band(load, 45, 490), 6.32, start=start), "Exhaust")

# Bass: lower pulse. The game plays it at 2.0x when Torque is at 1.13x, so it is tuned to match there.
f = FIRING / 2 * 1.13 / 2
low = speed(take("load_4")[SR // 10:-SR // 10], f / 133.1)
# Too short a loop for any beating: keep only the measured strength of the pulse and its harmonics.
P = abs(np.fft.rfft(low * np.hanning(len(low)))) ** 2; q = np.fft.rfftfreq(len(low), 1 / SR)
L = round(round(.287 * f) / f * SR); turns = round(.287 * f); t = np.arange(L) / L
out["Bass"] = level(sum(np.sqrt(P[abs(q - k * f) < 4].sum()) * np.sin(2 * np.pi * k * turns * t + k * k)
                        for k in range(1, 5)), "Bass")

# Intake: another take. The game never changes its pitch, so fixed notes are flattened into air.
air = extend(speed(take("load_2")[SR // 20:-SR // 20], 1.25), int(7 * SR), .3)
_, _, Z = stft(air, SR, nperseg=8192, noverlap=6144)
mag = np.sqrt((abs(Z) ** 2).mean(1)); Z *= np.minimum(1, 1.1 * median_filter(mag, 121) / (mag + 1e-12))[:, None]
air = band(istft(Z, SR, nperseg=8192, noverlap=6144)[1], 850, 4900, 2)
out["Intake"] = level(loop(air, 4.0), "Intake")

# Idle: steady part of the start take.
first = take("start_2")


def calm(x):
    """Keep the pulse and a little metal; take out most of the hiss."""
    return .22 * band(x, 30, 6000, 2) + .78 * band(x, 30, 420, 1)


idle = extend(calm(first[int(3.3 * SR):-int(.05 * SR)]), int(7.6 * SR), .2)
out["Idle"] = level(loop(idle, 6.0), "Idle")

# Shift: short low push. The game opens this loop only during the change.
push = speed(take("load_4")[SR // 10:-SR // 10], 88 / 133.1)
push = band(push, 70, 112); push = np.tanh(1.6 * push / rms(push) / 1.4)
out["Shift"] = level(loop(push, 1.0, .12), "Shift")

# KeyStart: starter extended to 1.5 s at its own pitch, then the catch, a small flare and the idle.
CATCH = 1.5
crank = extend(band(first, 60, 5500, 2)[:int(.92 * SR)], int((CATCH + .1) * SR), .30, .05)[:int((CATCH + .02) * SR)]
edge = np.clip((np.arange(len(first)) / SR - 2.3) / .5, 0, 1)  # full bark, calm idle after it
hit = (first * (1 - edge) + calm(first) * edge)[int(2.13 * SR):]
n = 164278
key = np.zeros(n + SR)
F = int(.04 * SR); at = int(CATCH * SR) - F // 2
crank = crank[:at + F] * 10 ** (-25 / 20) / rms(crank)
env = np.sqrt(gaussian_filter1d(hit ** 2, .03 * SR))
t = np.arange(len(hit)) / SR
want = 10 ** (np.interp(t, [0, .08, .25, .8, 1.6], [-20, -15, -18, -20.5, -22]) / 20)
hit = hit * want / np.maximum(env, 1e-4)
key[:at + F] = crank; key[at:at + F] *= np.cos(np.linspace(0, np.pi / 2, F))
hit[:F] *= np.sin(np.linspace(0, np.pi / 2, F)); m = min(len(hit), len(key) - at); key[at:at + m] += hit[:m]
t = np.arange(len(key) - at) / SR
rate = np.interp(t, [0, .22, .5, 1.3, 9], [.17, .33, .30, .155, .15])
gain = np.interp(t, [0, .06, .25, .6, 1.5, 9], [0, .55, .6, .4, 0, 0])
flare = map_coordinates(out["Exhaust"], [np.cumsum(rate) * 1.0 % len(out["Exhaust"])], order=3, mode="grid-wrap")
key[at:] += gain * flare
key = key[:n]; fade = int(.2 * SR); key[-fade:] *= np.cos(np.linspace(0, np.pi / 2, fade)); key[:240] *= np.linspace(0, 1, 240)
out["KeyStart"] = level(key, "KeyStart", -5.5)

out = {k: save(k, v) for k, v in out.items()}


def demo(seconds=10.4):
    """The mix of AShadyportCar at the car, with the default four-gear box, and no road, wind or echo."""
    step = 480; dt = step / SR; N = int(seconds * SR / step)
    T = np.arange(N) * dt
    V = np.interp(T, [0, 4.3, 6.6, 9.8, 10.4], [0, 0, .38, .63, .635]); gas = np.where((T > 4.25) & (T < 9.9), 1., 0.)
    lim = [.38, .64, .85, 1.]; unit = lambda v: min(1., max(0., v))
    gear, rev, shift, frm, hold, load = 1, 0., 0., 0., 0., 0.
    G = {k: np.zeros(N) for k in out}; R = {k: np.ones(N) for k in out}; pedal = 0.
    for i in range(N):
        v = V[i]; pedal += (gas[i] - pedal) * min(1, dt * 9); hold -= dt
        if hold <= 0 and gear < 4 and v >= lim[gear - 1]: gear += 1; frm = rev; shift = .30; hold = 1.05
        if v < .015: gear = 1; shift = hold = 0.
        ph = unit(1 - shift / .30); cut = (4 * ph * (1 - ph)) ** 2
        c = unit(1 - (ph - .81) ** 2 / .0361); impact = .55 * c * c if shift > 0 else 0.
        wheel = v / lim[gear - 1]; target = unit(wheel + pedal * .23 * unit(1 - wheel * 1.65))
        rev = frm + (target - frm) * ph * ph * (3 - 2 * ph) if shift > 0 else rev + (target - rev) * unit(dt * (7 if target > rev else 5))
        load = pedal * (1 - .45 * cut); shift = max(0, shift - dt)
        left = max(0, 3.4225 - T[i]); run = max(1 - unit(left / .2), min(1, v * 12))
        rg, dip = .31 + .21 * rev, 1 - .26 * cut; eg = run * rg * dip; pull = load * (.66 + .34 * rev)
        G["KeyStart"][i] = .34 * (1 - .8 * run)
        G["Idle"][i] = run * (.24 - .21 * rev); R["Idle"][i] = 1 + .88 * rev
        G["Torque"][i] = eg * (1.35 * .105 * rev + .6 * pull + .008)
        G["Exhaust"][i] = eg * (.012 + .135 * rev * (1 - .57 * load)); R["Torque"][i] = R["Exhaust"][i] = .31 + .82 * rev
        G["Bass"][i] = eg * 4 * (.010 + .015 * pull + .021 * rev) * min(1, rev * 4); R["Bass"][i] = .248 + 1.752 * rev
        G["Intake"][i] = eg * 10 * (.007 * pull + .015 * pull * rev + .002 * rev + .007 * cut)
        G["Shift"][i] = run * .034 * impact
    n = N * step; s = np.arange(n) / step; mix = np.zeros(n)
    for k, x in out.items():
        g = np.interp(s, np.arange(N), G[k]); pos = np.cumsum(np.interp(s, np.arange(N), R[k]))
        if k == "KeyStart": y = np.pad(x, (0, n))[:n]
        else: y = map_coordinates(x, [pos % len(x)], order=3, mode="grid-wrap")
        mix += g * y
    mix[-int(.35 * SR):] *= np.cos(np.linspace(0, np.pi / 2, int(.35 * SR)))
    return mix * 10 ** (-3 / 20) / abs(mix).max()


save("demo", demo())
