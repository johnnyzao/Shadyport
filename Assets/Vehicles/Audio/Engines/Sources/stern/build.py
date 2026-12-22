"""Build the seven engine layers and the demo from the originals. Run from the project root.

python -B output/stern-engine/tools/build.py"""
import shutil, sys
from pathlib import Path
import numpy as np, soundfile as sf
from scipy.signal import butter, hilbert, sosfiltfilt, sosfilt
sys.path.insert(0, ".agents/skills/shadyport-sound/scripts")
from clean_sound import read

SR = 48000
HERE = Path("output/stern-engine")
BANK = Path("Assets/Vehicles/Audio/Engines")
rng = np.random.default_rng(12)
filt = lambda x, f, kind, n=2: sosfiltfilt(butter(n, f, kind, fs=SR, output="sos"), x)
rms = lambda x: np.sqrt((x ** 2).mean())
db = lambda v: 10 ** (v / 20)
at = lambda x, p: np.interp(p, np.arange(len(x)), x)


def steady(x, lo, hi):
    """Remove the slow pitch drift, following the partial between lo and hi."""
    ph = np.unwrap(np.angle(hilbert(filt(x, (lo, hi), "band"))))
    n = int(.25 * SR)
    ph = np.convolve(np.pad(ph, n, "reflect", reflect_type="odd"), np.hanning(n) / np.hanning(n).sum(), "same")[n:-n]
    a, b = int(.6 * SR), len(x) - int(.4 * SR)
    ph, x = np.maximum.accumulate(ph[a:b]), x[a:b]
    f = (ph[-1] - ph[0]) / len(ph) / 2 / np.pi * SR
    want = np.linspace(ph[0], ph[-1], len(x))
    pos = np.interp(want, ph, np.arange(len(ph)))
    return at(x, pos), f


def fast(x, k):
    """Play k times faster, without aliasing."""
    x = filt(x, min(20000, 20000 / k), "low", 4) if k > 1 else x
    return at(x, np.arange(0, len(x) - 1, k))


def match(ref, x, lo, hi):
    """Start in x[lo:hi] whose first samples fit ref best."""
    n = len(ref)
    seg = x[lo:hi + n]
    c = np.correlate(seg, ref, "valid")
    e = np.convolve(seg ** 2, np.ones(n), "valid")
    s = c / np.sqrt(e * (ref ** 2).sum() + 1e-12)
    return lo + int(s.argmax()), float(s.max())


def loop(x, seconds, piece=1.1, fade=.18, period=None):
    """Seamless loop: pieces of the take joined in phase, and the end joined to the start."""
    N, F, P = int(round(seconds * SR)), int(fade * SR), int(piece * SR)
    def join(a, b, corr):
        t = np.arange(F) / F
        u = np.sin(np.pi / 2 * t) ** 2
        g = np.sqrt((1 - u) ** 2 + u ** 2 + 2 * max(corr, 0) * u * (1 - u))  # constant power for this likeness
        return (a * (1 - u) + b * u) / g
    first = int(rng.integers(0, len(x) - P - F))
    out, used, scores = x[first:first + P + F].copy(), [first], []
    while len(out) < N + F:
        top = len(x) - P - 2 * F
        tries = []
        for lo in range(0, top - 1, SR // 5):  # best place away from the ones already used
            p, c = match(out[-F:], x, lo, min(lo + SR // 5, top))
            near = min(abs(p - q) for q in used)
            tries.append((c - .25 * (near < .15 * SR), p, c))
        _, p, c = max(tries)
        used.append(p)
        scores.append(round(c, 2))
        out = np.r_[out[:-F], join(out[-F:], x[p:p + F], c), x[p + F:p + P + F]]
    # close: the length is a whole number of periods, then a resample under 1 % gives the exact size
    span = int(.012 * SR) if period is None else int(period * .55 * SR)
    p, c = match(out[:F], out, N - span, min(N + span, len(out) - F))
    scores.append(round(c, 2))
    body = out[:p].copy()
    body[:F] = join(out[p:p + F], out[:F], c)
    t = np.arange(N) * p / N
    return np.interp(t, np.arange(p + 1), np.r_[body, body[0]]), scores, p / N


def level(x, want, peak=-4.5):
    x = x - x.mean()
    x = x * db(want) / rms(x)
    top = db(peak)
    if abs(x).max() > top:  # rounded peaks, no hard clipping
        k = top * .7
        x = np.where(abs(x) > k, np.sign(x) * (k + (top - k) * np.tanh((abs(x) - k) / (top - k))), x)
        x = x * min(db(want) / rms(x), top / abs(x).max())
    return x


def save(name, x):
    sf.write(HERE / f"stern_{name}.wav", x, SR, subtype="PCM_16")


org = lambda n: read(str(HERE / "originals" / (n + ".mp3")))
load, f0 = steady(org("load7"), 40, 60)
print(f"load7 fundamental {f0:.2f} Hz")

# Torque and exhaust: same take, same places
quick = fast(load, 2.4)
torque, c, k = loop(filt(quick, 45, "high"), 6.32, piece=.9)
print(f"Torque likeness {c}, length x{k:.4f}")
save("Torque", level(torque, -16.6, -6))
ring = np.r_[torque, torque, torque]
save("Exhaust", level(filt(ring, 330, "low", 1)[len(torque):2 * len(torque)], -15.4))

# Bass: the average pulse of the same take, first and second harmonics
F = f0 * 2.4
cyc = 512
n = int(len(quick) / SR * F) - 1
tone = filt(quick, (F * .7, F * 2.5), "band", 3)
wave = at(tone, (np.arange(n * cyc) / cyc) * SR / F).reshape(n, cyc).mean(0)
count = int(round(.33 * F))
N = int(round(count * SR / F))
spec = np.fft.rfft(wave); spec[0] = 0; spec[2] *= 2; spec[3:] = 0
wave = np.fft.irfft(spec, cyc)
bass = np.interp(np.arange(N) * count / N % 1 * cyc, np.arange(cyc + 1), np.r_[wave, wave[0]])
save("Bass", level(bass, -13.7, -8.9))

# Intake: the air of a second take
air = fast(org("load6")[SR // 4:-SR // 4], 2.4)
ic, c, k = loop(filt(filt(air, 760, "high", 4), 2300, "low", 2), 4., piece=.8)
save("Intake", level(ic, -15.9, -3.2))

# Idle: the load take close to its own speed, softened
SLOW = .92
def soft(x):
    return filt(filt(x, 62, "high", 1), 260, "low", 1)
calm = soft(fast(load, SLOW))
idle, c, k = loop(calm, 6., piece=1.4, period=1 / (f0 * SLOW))
print(f"Idle likeness {c}, length x{k:.4f}")
idle = level(idle, -22.3, -10)
save("Idle", idle)

# Shift: the bank uses one file for every car
shutil.copyfile(BANK / "Lambo_Shift.wav", HERE / "stern_Shift.wav")

# KeyStart: real starter, longer, then the engine catches at 1.5 s
s = org("start2")
crank = filt(filt(s, 180, "high", 2), 4500, "low", 2)
S = lambda t: int(t * SR)
env = filt(abs(crank), 14, "low", 1)
a, b, d = .535, 1.17, .74   # start, jump back, first place to land
CATCH = 1.25                # the engine takes over in the take
G = S(.03)
def splice(x, y):
    u = np.sin(np.pi / 2 * np.arange(G) / G)
    return np.r_[x[:-G], x[-G:] * np.sqrt(1 - u ** 2) + y[:G] * u, y[G:]]
total = 1.5
base = (b - a) - .03 + (CATCH - d)             # one repeat
extra = total - base + .03
print(f"starter extra piece {extra:.3f} s")
# dips of the cranking near the wanted places make the joins fall between two pulses
dip = lambda t, r=.05: (S(t - r) + int(env[S(t - r):S(t + r)].argmin())) / SR
b, d = dip(b), dip(d, .04)
mid = total - ((b - a) + (CATCH - d)) + .06
e = d + mid
st = splice(crank[S(a):S(b)], crank[S(d):S(e)])
st = splice(st, crank[S(CATCH) - (S(total) - len(st)) - G:S(CATCH) + S(.25)])
fall = np.ones(len(st)); q = S(total)
fall[q:] = np.cos(np.pi / 2 * np.linspace(0, 1, len(st) - q)) ** 2
fall[:96] = np.linspace(0, 1, 96)
st = st * fall
st *= db(-25.5) / rms(st[:q])
LEN = S(3.05)
out = np.zeros(LEN)
out[:len(st)] += st
t = np.arange(LEN - q) / SR
# the engine catches, rises and settles on the idle: recorded load take with a moving speed
rise = np.clip(t / .16, 0, 1) ** 1.5 * np.exp(-np.maximum(t - .16, 0) / .30)
speed = SLOW * (.80 + .20 * np.clip(t / .10, 0, 1) + .55 * rise)
run = soft(at(load, SR * .5 + np.cumsum(speed)))
run *= db(-22.3) / rms(run[S(1.0):])
gain = np.clip(t / .045, 0, 1) * (1 + 1.5 * rise)
out[q:] += run * gain
out[-S(.06):] *= np.linspace(1, 0, S(.06))
top = abs(out).max()
print(f"KeyStart peak {20 * np.log10(top):.1f}")
save("KeyStart", out * min(1, db(-4.5) / top))


# Demo: the layers mixed as ShadyportCar.cpp and ShadyportMotorGears do, heard close by, dry
wav = {n: sf.read(HERE / f"stern_{n}.wav")[0] for n in "Idle KeyStart Torque Bass Exhaust Intake Shift".split()}
T, dt = 10.4, 1 / 240
steps = int(T / dt)
sm = lambda x: np.clip(x, 0, 1) ** 2 * (3 - 2 * np.clip(x, 0, 1))
unit = lambda x: min(1., max(0., x))
LIM, SEC = (.42, .73, 1.), .33                  # Regent box, the one this car uses
rev = load_ = v = shift = frm = cut = 0.; gear = 1
rows = []
start = len(wav["KeyStart"]) / SR
for i in range(steps):
    now = i * dt
    pedal = 1. if 4.4 < now < 8.6 else 0.
    v = unit(v + dt * (.158 * pedal - (.07 if now > 8.6 else 0)))
    if gear < 3 and v >= LIM[gear - 1] and shift <= 0: gear, frm, shift = gear + 1, rev, SEC
    ph = unit(1 - shift / SEC); dp = 4 * ph * (1 - ph); cut = dp * dp
    hit = unit(1 - (ph - .81) ** 2 / .0361); imp = .55 * hit * hit
    wh = v / LIM[gear - 1]; tg = unit(wh + pedal * .23 * unit(1 - wh * 1.65))
    if shift > 0: rev = frm + (tg - frm) * ph * ph * (3 - 2 * ph)
    else: rev += (tg - rev) * unit(dt * (7 if tg > rev else 5))
    load_ += (pedal * (1 - .45 * cut) - load_) * unit(dt * 14)
    shift = max(0, shift - dt)
    on = 1 - unit((start - now) / .2)
    rg = .31 + .21 * rev; dipg = 1 - .26 * cut; pull = load_ * (.66 + .34 * rev); eg = on * rg * dipg
    rate = .31 + .82 * rev
    har = .010 + .015 * pull + .021 * rev; airg = .007 * pull + .015 * pull * rev + .002 * rev + .007 * cut
    rows.append((on * (.24 - .21 * rev), 1 + .88 * rev, eg * (1.35 * .105 * rev + .6 * pull + .008), rate,
                 eg * (.012 + .135 * rev * (1 - .57 * load_)), rate, eg * 4 * har * min(1, rev * 4), .248 + 1.752 * rev,
                 eg * 10 * airg, 1, on * .034 * imp, 1, .34 * (1 - .8 * on) * (now < start), rev, v * 120, gear))
rows = np.array(rows)
tt = np.arange(int(T * SR)) / SR
col = lambda i: np.interp(tt, np.arange(steps) * dt, rows[:, i])
mix = np.zeros(len(tt))
for i, name in enumerate(("Idle", "Torque", "Exhaust", "Bass", "Intake", "Shift")):
    w = wav[name]; pos = np.cumsum(col(2 * i + 1)) % len(w)
    mix += np.interp(pos, np.arange(len(w) + 1), np.r_[w, w[0]]) * col(2 * i)
k = wav["KeyStart"]
mix[:len(k)] += k * col(12)[:len(k)]
mix[-SR // 2:] *= np.linspace(1, 0, SR // 2)
print("game level before the demo gain", round(20 * np.log10(abs(mix).max()), 1), "dBFS peak")
save("demo", mix * db(-3) / abs(mix).max())
for x in np.arange(0, T, .8): print(f"{x:.1f}s rev {np.interp(x, np.arange(steps)*dt, rows[:,13]):.2f} km/h {np.interp(x, np.arange(steps)*dt, rows[:,14]):.0f}", end=" | ")
print()
