"""Seven engine layers of the hot hatch from three ElevenLabs takes. Run from the project root."""
import glob, sys
import numpy as np, soundfile as sf
from scipy.signal import butter, sosfiltfilt, fftconvolve
sys.path.insert(0, ".agents/skills/shadyport-sound/scripts")
from clean_sound import read, SR, db
OUT = "output/tartan-engine/"
take = lambda n: read(glob.glob(f"{OUT}originals/{n}-*.mp3")[0])
band = lambda x, lo, hi, n=2: sosfiltfilt(butter(n, (lo, hi), "bandpass", fs=SR, output="sos"), x)
low = lambda x, f, n=2: sosfiltfilt(butter(n, f, "lowpass", fs=SR, output="sos"), x)
rms = lambda x: np.sqrt((x ** 2).mean())


def at(x, position):
    """Band-limited read at any position: four times oversampled, then linear."""
    from scipy.signal import resample_poly
    return np.interp(position * 4, np.arange(len(x) * 4), resample_poly(x, 4, 1))


def steady(x, guess, rate):
    """Hold the pulse at exactly guess Hz, then play it at the given rate."""
    y, w, t, f = band(x, guess * .6, guess * 3.4), int(.5 * SR), [], []
    for s in range(0, len(y) - w, w // 4):
        q = y[s:s + w] * np.hanning(w)
        c = fftconvolve(q, q[::-1])[w - 1:]
        lo, hi = int(SR / guess / 1.06), int(SR / guess / .94)
        k = lo + c[lo:hi].argmax()
        t.append(s + w / 2); f.append(SR / k)
    f = np.convolve(np.pad(f, 2, "edge"), np.ones(5) / 5, "valid")
    speed = np.interp(np.arange(len(x)), t, f) / guess  # how fast the take runs
    phase = np.cumsum(speed)
    p = np.interp(np.arange(0, phase[-1], rate), phase, np.arange(len(x)))
    print(f"   pulse {min(f):.2f} to {max(f):.2f} Hz, held at {guess}")
    return at(x, p)


def loop(x, seconds, fade=.18):
    """Close a cycle where both ends match best. The crossfade keeps the power whatever their correlation."""
    n, L = int(fade * SR), int(seconds * SR)
    best = (-2,)
    for start in range(0, max(1, len(x) - L - n - 1200), 2400):
        head = x[start:start + n]
        for d in range(0, 1200, 3):
            tail = x[start + L + d:start + L + d + n]
            r = (head @ tail) / np.sqrt((head @ head) * (tail @ tail) + 1e-12)
            if r > best[0]:
                best = (r, start, L + d)
    r, s, L = best
    a = np.sin(np.linspace(0, np.pi / 2, n)); b = np.cos(np.linspace(0, np.pi / 2, n))
    y = x[s:s + L].copy()
    y[:n] = (x[s:s + n] * a + x[s + L:s + L + n] * b) / np.sqrt(1 + 2 * r * a * b)
    print(f"   cycle {L / SR:.3f} s, ends match {r:.2f}")
    return y


def save(name, x, level, top, seam=True):
    x = x - x.mean()
    x = x * 10 ** (level / 20) / rms(x)
    if abs(x).max() > 10 ** (top / 20):  # round the few highest peaks
        t = 10 ** (top / 20); k = .6 * t
        o = abs(x) > k
        x[o] = np.sign(x[o]) * (k + (t - k) * np.tanh((abs(x[o]) - k) / (t - k)))
    sf.write(f"{OUT}golf_{name}.wav", x, SR, "PCM_16")
    step = abs(np.diff(x))
    print(f"{name:9} {len(x) / SR:.3f} s  peak {db(abs(x).max()):6.1f}  rms {db(rms(x)):6.1f}  dc {x.mean():.4f}  join {abs(x[0] - x[-1]):.4f} against usual step {np.percentile(step, 99):.4f}")
    return x


S, L2, L1 = take("start4"), take("load2"), take("load1")
IDLE = .78  # a little slower: 43 pulses a second become 34. The starter keeps its own speed
raw = np.sqrt(np.convolve(S ** 2, np.ones(480) / 480, "same"))
first = int(np.flatnonzero(raw > .25 * raw.max())[0])
s = at(S, np.r_[np.arange(0, first), np.arange(first, len(S) - 1, IDLE)])
lift = lambda x, f, k: x + k * sosfiltfilt(butter(1, f, "highpass", fs=SR, output="sos"), x)
s = low(lift(s, 260, 6), 6000, 1)
s = sosfiltfilt(butter(2, 28, "highpass", fs=SR, output="sos"), s)

print("load, even firing")
g = steady(L2, 52.0, 1.0)
F = abs(np.fft.rfft(g * np.hanning(len(g)))); q = np.fft.rfftfreq(len(g), 1 / SR)
over = lambda: db(np.sqrt((F[abs(q - whistle) < 12] ** 2).mean()) / np.sqrt((F[(abs(q - whistle) > 30) & (abs(q - whistle) < 90)] ** 2).mean()))
span = (q > 560) & (q < 760); whistle = q[span][np.convolve(F ** 2, np.ones(80), "same")[span].argmax()]
was = over()
w1 = sosfiltfilt(butter(2, (whistle - 22, whistle + 22), "bandpass", fs=SR, output="sos"), g)
g = g - .8 * w1  # a lone whistle in the take, not an engine order
F = abs(np.fft.rfft(g * np.hanning(len(g))))
print(f"   whistle at {whistle:.0f} Hz, {was:.1f} dB over its surroundings, now {over():.1f}")
T = int(round(SR / 104))
comb = g.copy(); comb[T:-T] += .42 * (g[:-2 * T] + g[2 * T:])  # favours the four equal firings over the half orders
fast = at(comb, np.arange(0, len(comb) - 1, 1.75))
fast = sosfiltfilt(butter(2, 45, "highpass", fs=SR, output="sos"), fast)
torque = loop(low(lift(fast, 420, 1.3), 5200, 1), len(fast) / SR - .25)
save("Torque", torque, -16.6, -5)
wrap = np.tile(torque, 3)
save("Exhaust", low(wrap, 490, 1)[len(torque):2 * len(torque)], -15.4, -4.5)
def pure(parts, seconds):
    t = np.arange(int(round(seconds * SR))) / SR
    return sum(a * np.sin(2 * np.pi * f * t + p) for f, a, p in parts)
F = abs(np.fft.rfft(g * np.hanning(len(g)))); q = np.fft.rfftfreq(len(g), 1 / SR)
part = [np.sqrt((F[abs(q - 52 * n) < 3] ** 2).sum()) for n in (1, 2, 3)]
print("bass, measured orders", (np.array(part) / max(part)).round(2))
part = (1, .56, .25)  # the take leans on the third order, which is no bass: these are the weights of the other cars
save("Bass", pure([(52, part[0], 0), (104, part[1], .6), (156, part[2], 1.3)], 15 / 52), -13.7, -5)
save("Shift", pure([(83, 1, 0)], 1.0), -9, -5)
print("intake"); save("Intake", loop(band(band(L1, 520, 4900, 4), 520, 4900, 1), 4.0), -15.9, -3.2)

e = np.sqrt(np.convolve(s ** 2, np.ones(480) / 480, "same"))
catch = int(np.flatnonzero(e > .25 * e.max())[0])
print(f"idle, catches at {catch / SR:.3f} s of the slowed take")
body = s[catch + int(1.6 * SR):first + int((6.9 * SR - first) / IDLE)]
idle = save("Idle", loop(body, len(body) / SR - .35), -22.4, -9)
np.savez(OUT + "work/start.npz", s=s, catch=catch, body=rms(body))
k = s[catch - int(1.5 * SR):catch + int(1.9 * SR)].copy()
c = int(1.5 * SR)
gain = np.interp(np.arange(len(k)), [0, c - 1500, c], [10 ** (12 / 20)] * 2 + [1])  # the starter is quiet in the take
bark = 10 ** (-5 / 20)
gain *= np.interp(np.arange(len(k)) / SR, [1.5, 1.52, 1.75, 2.2], [1, bark, bark, 1])
k *= gain
k *= 10 ** (-24.5 / 20) / rms(k[int(2.7 * SR):int(3.2 * SR)])
k[:960] *= np.linspace(0, 1, 960); n = int(.22 * SR); k[-n:] *= np.cos(np.linspace(0, np.pi / 2, n))
save("KeyStart", k, db(rms(k)), -5)


# Demo with the mix of ShadyportCar.cpp: start, idle, first gear, one change, second gear, lift off.
L = {n: read(f"{OUT}golf_{n}.wav") for n in ("Idle", "KeyStart", "Torque", "Exhaust", "Bass", "Intake", "Shift")}
t = np.arange(int(10.5 * SR)) / SR
ch = 6.6; p = np.clip((t - ch) / .39, 0, 1); sm = p * p * (3 - 2 * p)
rev = np.interp(t, [0, 4.3, ch], [0, 0, .97]) * (t < ch) + (t >= ch) * ((.97 + (.55 - .97) * sm) + np.interp(t, [ch + .39, 9.2, 10.4], [0, .33, 0]))
load = np.interp(t, [4.2, 4.35, 9.2, 9.35], [0, 1, 1, 0]); cut = (4 * p * (1 - p)) ** 2
c_ = np.clip(1 - (p - .81) ** 2 / .0361, 0, 1); impact = .55 * c_ * c_ * (p < 1)
rg = .31 + .21 * rev; dip = 1 - .26 * cut; eg = rg * dip; pull = load * (.66 + .34 * rev); coast = .105 * rev
play = lambda n, pitch: np.interp(np.cumsum(np.broadcast_to(pitch, t.shape)) % len(L[n]), np.arange(len(L[n]) + 1), np.r_[L[n], L[n][0]])
rate = .31 + .82 * rev
run = np.interp(t, [3.2, 3.4], [0, 1])  # idle and engine layers take over in the last 0.20 s of the start
mix = run * (play("Idle", 1 + .88 * rev) * (.24 - .21 * rev) + play("Torque", rate) * eg * (1.35 * coast + .60 * pull + .008)
    + play("Exhaust", rate) * eg * (.012 + .135 * rev * (1 - .57 * load))
    + play("Bass", .248 + 1.752 * rev) * eg * 4 * (.010 + .015 * pull + .021 * rev) * np.minimum(1, rev * 4)
    + play("Intake", 1.) * eg * 10 * (.007 * pull + .015 * pull * rev + .002 * rev + .007 * cut) + play("Shift", 1.) * .034 * impact)
mix[:len(L["KeyStart"])] += L["KeyStart"] * .34
mix[-4800:] *= np.linspace(1, 0, 4800)
levels = [db(rms(mix[int(a * SR):int(b * SR)])) for a, b in ((.2, 1.4), (1.5, 2), (3.5, 4.2), (6, 6.6), (6.7, 6.9), (8.7, 9.2))]
print("demo in the game mix: starter, catch, idle, first gear, change, second gear:", *[f"{v:.1f}" for v in levels])
sf.write(OUT + "tartan_demo.wav", mix * 10 ** (-3 / 20) / abs(mix).max(), SR, "PCM_16")
print("demo raised by", round(-3 - db(abs(mix).max()), 1), "dB for listening")
