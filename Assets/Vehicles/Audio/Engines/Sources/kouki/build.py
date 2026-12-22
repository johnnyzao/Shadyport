"""Cut the seven S14 engine layers from Originals/ and mix the demo as the game does. Run from the project root:
python output/kouki-engine/build.py"""
import sys, numpy as np, soundfile as sf
sys.path.insert(0, '.agents/skills/shadyport-sound/scripts')
from clean_sound import read, game_mix
from scipy.signal import butter, sosfiltfilt, resample
R, O = 48000, 'output/kouki-engine/'
take = {n: read(f'{O}Originals/{n}.mp3') for n in ('load4', 'load2', 'start4')}
band = lambda x, kind, f, n=4: sosfiltfilt(butter(n // 2, f, kind, fs=R, output='sos'), x)
rms = lambda x: np.sqrt((x ** 2).mean())
db = lambda v: 10 ** (v / 20)

def align(x, y, p, q, k, reach=.03):
    """Moves q up to 30 ms so that y before q and x before p have their explosions at the same moment."""
    d = max(range(-round(reach * R), round(reach * R), 8), key=lambda d: np.dot(x[p - k:p], y[q + d - k:q + d]) / (rms(y[q + d - k:q + d]) + 1e-9))
    return q + d

def loop(x, at, seconds, fade):
    """Constant power crossfade: the sound before the start leads into it, so the end meets the first sample."""
    n, k, a = round(seconds * R), round(fade * R), round(at * R)
    a = max(range(a - 1440, a + 1440, 8), key=lambda a: np.dot(x[a - k:a], x[a + n - k:a + n]) / (rms(x[a - k:a]) * rms(x[a + n - k:a + n])))
    y = x[a:a + n].copy(); t = np.linspace(0, np.pi / 2, k); c = np.corrcoef(x[a - k:a], y[-k:])[0, 1]
    y[-k:] = (y[-k:] * np.cos(t) + x[a - k:a] * np.sin(t)) / np.sqrt(1 + 2 * max(0, c) * np.cos(t) * np.sin(t))
    return y

def level(x, target, peak):
    x = x - x.mean()
    for _ in range(12):
        x = x * db(target) / rms(x); c = db(peak); over = abs(x) > .7 * c
        x[over] = np.sign(x[over]) * (.7 * c + .3 * c * np.tanh((abs(x[over]) - .7 * c) / (.3 * c)))
    return x

def rough(x, drive):
    """Soft clipping adds the rasp of the open exhaust. The mean goes, the pulse stays."""
    x = x / x.std() * drive; return np.tanh(x + .25) - np.tanh(.25)

L = {}
# Load 4: 51 Hz engine cycle, 203 Hz firing, uneven cylinders. Same place and speed for Torque and Exhaust.
load = take['load4'] # its last two seconds change character, so 1.5 s of the steady part comes again
k, p = round(.18 * R), round(5.7 * R); q = align(load, load, p, round(1.7 * R), k); t = np.linspace(0, np.pi / 2, k)
load = np.r_[load[:p - k], load[p - k:p] * np.cos(t) + load[q - k:q] * np.sin(t), load[q:q + round(1.5 * R)]]
bite = load + 1.4 * band(load, 'bandpass', (600, 3200))
at, dur = .4, 6.32
L['Torque'] = level(loop(band(rough(bite, 1.1), 'highpass', 35), at, dur, .18), -16.6, -5.5)
L['Exhaust'] = level(loop(band(band(rough(load, .9), 'highpass', 35), 'lowpass', 490, 8), at, dur, .18), -15.4, -4.5)
# Bass: eight engine cycles averaged from the take, firing at 113 Hz so that it meets Torque at full revs.
per = 113 / 4; cyc = load[round(.4 * R):round(5.6 * R)]; N = round(8 * R / per); low = band(cyc, 'lowpass', 420, 8)
best = None
for f in np.arange(49.5, 52.5, .02):
    m = round(8 * R / f); k = len(low) // m; a = low[:k * m].reshape(k, m).mean(0)
    if best is None or a.std() > best[0]: best = (a.std(), f, a)
a = resample(best[2], N); S = np.fft.rfft(a); f = np.fft.rfftfreq(N, 1 / R); S[(f > 260) | (f < 20)] = 0
L['Bass'] = level(np.fft.irfft(S, N), -13.7, -6)
# Intake: load 2 after its burst, only the band of the turbo and the intake. It has one pitch in the game.
L['Intake'] = level(loop(band(band(take['load2'], 'highpass', 430), 'lowpass', 4900), 3.75, 4., .18), -15.9, -3.2)
# Shift: the low thump of this engine, steady as the shared one.
L['Shift'] = level(loop(band(load, 'bandpass', (45, 130), 8), 1., 1., .12), -9.05, -3.5)
# Start 4: starter, catch and idle. A little more of the bark above 140 Hz, the quiet starter 9 dB up, and the settling engine 7 dB up to meet Idle.
s = band(take['start4'], 'highpass', 28); s = s + 1.5 * band(s, 'highpass', 140)
L['Idle'] = level(loop(s, 5.6, 3.25, .18), -22.3, -9)
# KeyStart: only the starter is made longer, with a copy of itself, until the engine catches at 1.5 s.
CATCH, a, b, k = .97, .34, .93, round(.06 * R); extra = 1.5 - (CATCH - .24)
s = s * db(np.interp(np.arange(len(s)) / R, (.93, .99, 1.35, 2.0), (9, 0, 0, 7)))
cut = lambda p, q: s[round(p * R):round(q * R)]
def join(x, y):
    t = np.linspace(0, np.pi / 2, k); return np.r_[x[:-k], x[-k:] * np.cos(t) + y[:k] * np.sin(t), y[k:]]
y = cut(.24, b); need = extra
while need > 1e-6: # each copy loses its 60 ms joint
    step = min(need + .06, b - a); y = join(y, cut(b - step, b)); need -= step - .06
y = join(y, cut(b - .06, 2.98)); n = round(.35 * R); y[-n:] *= np.cos(np.linspace(0, np.pi / 2, n)) ** 2
y[:240] *= np.linspace(0, 1, 240); catch = round(1.5 * R)
L['KeyStart'] = level(y, -20.9, -5)

for n, x in L.items(): sf.write(f'{O}s14_{n}.wav', x, R, subtype='PCM_16')

# Demo: gears, gains and pitches of ShadyportMotorGears.h and ShadyportCar.cpp, heard beside the car.
H, T = 240, 10.4; F = int(T * R / H); D = H / R; Lim, SH = (.38, .64, .85, 1.), .30; u = lambda v: min(1., max(0., v))
go, rel = 4.0, 9.0; V = Rev = Sh = Cut = Imp = Frm = 0.; Hold = 0.; G = 1; curve = {n: ([], []) for n in L}
for i in range(F):
    t = i * D; gas = 1. if go < t < rel else 0.
    V = u(V + D * (.118 if gas else -.02)) if t > go else 0.
    Hold -= D
    if Hold <= 0 and G < 4 and V >= Lim[G - 1]: G += 1; Frm, Sh, Hold = Rev, SH, 1.05
    ph = u(1 - Sh / SH); dip = 4 * ph * (1 - ph); Cut = dip * dip; c = u(1 - (ph - .81) ** 2 / .0361); Imp = .55 * c * c
    w = V / Lim[G - 1]; tgt = u(w + gas * .23 * u(1 - w * 1.65)); bl = ph * ph * (3 - 2 * ph)
    Rev = Frm + (tgt - Frm) * bl if Sh > 0 else Rev + (tgt - Rev) * u(D * (7 if tgt > Rev else 5))
    Load = gas * (1 - .45 * Cut); Sh = max(0, Sh - D)
    start = len(L['KeyStart']) / R; run = max(1 - u((start - t) / .2), min(1, V * 12)); g = .31 + .21 * Rev; e = run * g * (1 - .26 * Cut); pull = Load * (.66 + .34 * Rev)
    vals = dict(KeyStart=(.34 * (1 - .8 * run), 1), Idle=(run * (.24 - .21 * Rev), 1 + .88 * Rev), Torque=(e * (1.35 * .105 * Rev + .6 * pull + .008), .31 + .82 * Rev),
                Exhaust=(e * (.012 + .135 * Rev * (1 - .57 * Load)), .31 + .82 * Rev), Bass=(e * 4 * (.01 + .015 * pull + .021 * Rev) * min(1, Rev * 4), .248 + 1.752 * Rev),
                Intake=(e * 10 * (.007 * pull + .015 * pull * Rev + .002 * Rev + .007 * Cut), 1), Shift=(run * .034 * Imp, 1))
    for n, (p, q) in vals.items(): curve[n][0].append(p); curve[n][1].append(q)
mix = np.zeros(F * H); grid = np.arange(F * H) / H
for n, (p, q) in curve.items():
    pos = np.cumsum(np.interp(grid, range(F), q)) - 1; x = L[n]
    w = np.interp(pos, np.arange(len(x)), x, right=0) if n == 'KeyStart' else np.interp(pos % len(x), np.arange(len(x) + 1), np.r_[x, x[0]])
    mix += w * np.interp(grid, range(F), p)
mix = game_mix(mix, 1.); mix[-14400:] *= np.linspace(1, 0, 14400); mix *= db(-3) / abs(mix).max()
sf.write(O + 'kouki_demo.wav', mix, R, subtype='PCM_16')
print('cycle Hz %.2f' % best[1], 'gear at the end', G)

print('layer      s      peak   rms    centre >2k    seam jump / largest step inside')
for n in ('Idle', 'KeyStart', 'Torque', 'Bass', 'Exhaust', 'Intake', 'Shift', 'demo'):
    x, _ = sf.read(f'{O}s14_{n}.wav'); S = abs(np.fft.rfft(x)) ** 2; f = np.fft.rfftfreq(len(x), 1 / R)
    print(f'{n:9s} {len(x)/R:5.3f} {20*np.log10(abs(x).max()):6.1f} {20*np.log10(rms(x)):6.1f} {(S*f).sum()/S.sum():6.0f} {10*np.log10(S[f>2000].sum()/S.sum()+1e-12):6.1f}  {abs(x[0]-x[-1]):.4f} / {abs(np.diff(x)).max():.4f}')
