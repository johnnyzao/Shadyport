"""Build the seven pickup layers and the demo from Originals. Run from the project root."""
import sys, wave; sys.path.insert(0, ".agents/skills/shadyport-sound/scripts")
from clean_sound import read, SR
import numpy as np
from scipy.signal import butter, sosfiltfilt, resample
O = "output/ironhorn-engine/"
db = lambda v: 20 * np.log10(v + 1e-9)
rms = lambda x: np.sqrt((x * x).mean())
mono = lambda n: (lambda x: x if x.ndim == 1 else x.mean(1))(read(f"{O}Originals/{n}.mp3"))
band = lambda x, lo, hi, k=4: sosfiltfilt(butter(k, [lo, hi] if lo and hi else lo or hi, "band" if lo and hi else "high" if lo else "low", fs=SR, output="sos"), x)

soft = lambda x, k: x - (1 - k) * band(x, 2000, None, 2)      # less hiss above 2 kHz

def loop(x, fade, guide=None, search=.12):
    """Close a cycle: the tail fades into the material just before the start, at the best matching offset."""
    g = x if guide is None else guide
    n, s = int(fade * SR), int(search * SR)
    best = max(range(0, s, 6), key=lambda k: np.dot(g[:n], g[len(x) - n - k:len(x) - k]) / (rms(g[len(x) - n - k:len(x) - k]) + 1e-9))
    x = x[:len(x) - best]
    a, b = x[:n], x[-n:]
    c = np.clip(np.dot(a, b) / (np.linalg.norm(a) * np.linalg.norm(b)), 0, 1)
    t = np.linspace(0, 1, n, endpoint=False)
    u, v = t, 1 - t
    k = 1 / np.sqrt(u * u + v * v + 2 * c * u * v)      # constant power for the measured correlation
    y = x[:-n].copy(); y[:n] = (a * u + b * v) * k
    return y, best, c

def level(x, target, top=-2.):
    x = x * 10 ** ((target - db(rms(x))) / 20)
    lim = 10 ** (top / 20)                               # soft knee, only touches rare peaks
    k = .7 * lim; over = abs(x) > k
    x[over] = np.sign(x[over]) * (k + (lim - k) * np.tanh((abs(x[over]) - k) / (lim - k)))
    return x

def save(name, x):
    w = wave.open(f"{O}{name}.wav", "wb"); w.setparams((1, 2, SR, 0, "NONE", ""))
    w.writeframes((np.clip(x, -1, 1) * 32767).round().astype("<i2").tobytes()); w.close()

L = {}
s4 = soft(band(mono("start4"), 25, None, 2), .35)
# Starter: repeat whole cranking strokes so that the engine catches at 1.5 s. The rest is untouched.
e = band(s4, 800, 6000); h = 240; env = np.array([rms(e[i:i + h]) for i in range(0, 2 * SR, h)])
a = env[int(.35 * SR / h):int(1.1 * SR / h)]; a = a - a.mean()
ac = np.correlate(a, a, "full")[len(a) - 1:]; lo = int(.09 * SR / h); stroke = (lo + ac[lo:int(.26 * SR / h)].argmax()) * h
CATCH = float(sys.argv[1]) if len(sys.argv) > 1 else 1.30
need = int((1.5 - CATCH) * SR); reps = max(1, round(need / stroke)); f = int(.02 * SR)
cut = int(.95 * SR); out = s4[:cut].copy()
for _ in range(reps):
    seg = s4[cut - stroke - f:cut]; t = np.linspace(0, np.pi / 2, f)
    out[-f:] = out[-f:] * np.cos(t) + seg[:f] * np.sin(t); out = np.r_[out, seg[f:]]
out = np.r_[out, s4[cut:]]
lead = int(1.5 * SR) - (int(CATCH * SR) + reps * stroke)
out = out[-lead:] if lead < 0 else np.r_[np.zeros(lead), out]
ks = out[:int(3.1 * SR)].copy(); ks[:48] *= np.linspace(0, 1, 48); n = int(.2 * SR); ks[-n:] *= np.cos(np.linspace(0, np.pi / 2, n)) ** 2
print("starter stroke", stroke / SR, "repeats", reps, "lead", lead / SR)
idle, k, c = loop(s4[int(4.2 * SR):int(8.85 * SR)], .18); print("idle offset", k, "corr", round(c, 2))
L["Idle"] = level(idle, -22.3)
ks *= 10 ** (np.interp(np.arange(len(ks)) / SR, [2.0, 2.9], [0, -7]) / 20)       # settle towards the idle level
L["KeyStart"] = level(ks, -21., -5.5)
SPEED = 1.5
ld = band(mono("load2")[int(.25 * SR):int(7.75 * SR)], 25, None, 2); ld = soft(resample(ld, int(len(ld) / SPEED)), .4)
tq, k, c = loop(ld, .18); print("torque offset", k, "corr", round(c, 2))
S = np.abs(np.fft.rfft(tq)); q = np.fft.rfftfreq(len(tq), 1 / SR); m = (q > 70) & (q < 130); f0 = q[m][S[m].argmax()]; print("firing at speed 1:", round(f0, 1), "Hz")
per = np.r_[tq, tq, tq]; ex = band(per, None, 330)[len(tq):2 * len(tq)]        # same samples, so the phase stays locked
L["Torque"], L["Exhaust"] = level(tq, -16.6), level(ex, -15.4)
it = band(mono("load4"), 430, 4900); L["Intake"] = level(loop(it[int(.3 * SR):int(.3 * SR) + int(4.3 * SR)], .18)[0], -15.9)
b0 = f0 * 1.13 / 2; n = round(SR * 30 / b0); t = np.arange(n) / n * 2 * np.pi * 30
L["Bass"] = .25 * np.sin(t) + .136 * np.sin(2 * t) + .061 * np.sin(3 * t) + .016 * np.sin(1.5 * t) + .016 * np.sin(2.5 * t)
L["Shift"] = .5 * np.sin(2 * np.pi * 62 * np.arange(SR) / SR)
for name, x in L.items(): save("ironhorn_" + name, x)

# Demo: the gains and pitches of ShadyportCar.cpp for a player beside the car, without road, echo or compressor.
T = 10.4; N = int(T * SR); tt = np.arange(N) / SR
rev = np.interp(tt, [0, 4.2, 6.9, 7.05, 7.3, 9.3, 9.6, 10.4], [0, 0, .93, .93, .56, .86, .82, .5])
load = np.interp(tt, [0, 4.1, 4.35, 6.9, 6.96, 7.25, 7.4, 9.3, 9.5], [0, 0, 1, 1, 0, 0, 1, 1, 0])
cutg = np.interp(tt, [0, 6.9, 6.96, 7.2, 7.32], [0, 0, 1, 1, 0]); imp = np.where(tt >= 7.2, np.exp(-(tt - 7.2) / .07), 0)
kd = len(L["KeyStart"]) / SR; run = 1 - np.clip((kd - tt) / .2, 0, 1)
def play(x, rate): p = np.cumsum(np.broadcast_to(rate, N)) % len(x); i = p.astype(int); return x[i] + (x[(i + 1) % len(x)] - x[i]) * (p - i)
pull = load * (.66 + .34 * rev); dip = 1 - .26 * cutg; g = run * (.31 + .21 * rev) * dip; rate = .31 + .82 * rev
y = play(L["Idle"], 1 + .88 * rev) * run * (.24 - .21 * rev) + play(L["Torque"], rate) * g * (1.35 * .105 * rev + .6 * pull + .008)
y += play(L["Exhaust"], rate) * g * (.012 + .135 * rev * (1 - .57 * load)) + play(L["Bass"], .248 + 1.752 * rev) * g * 4 * (.01 + .015 * pull + .021 * rev) * np.minimum(1, rev * 4)
y += play(L["Intake"], np.ones(N)) * g * 10 * (.007 * pull + .015 * pull * rev + .002 * rev + .007 * cutg) + play(L["Shift"], np.ones(N)) * run * .034 * imp
k = len(L["KeyStart"]); y[:k] += L["KeyStart"] * .34 * (1 - .8 * run[:k]); y[-7200:] *= np.linspace(1, 0, 7200)
save("ironhorn_demo", y * 10 ** (-3 / 20) / abs(y).max())
