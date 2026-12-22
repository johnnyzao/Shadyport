"""Builds the seven P911 engine layers and the demo. Run from the project root."""
import numpy as np, soundfile as sf, re
from scipy.signal import butter, sosfiltfilt, resample_poly, hilbert
SR = 48000; OUT = 'output/rennard-engine/'; REF = 'Assets/Vehicles/Audio/Engines/Lambo_'
rms = lambda x: np.sqrt(np.mean(x ** 2)); db = lambda v: 20 * np.log10(v + 1e-12)

def take(name):
    x, r = sf.read(f'{OUT}originals/{name}.mp3'); return resample_poly(x.mean(1), 160, 147)
def band(x, lo=None, hi=None, n=2):
    if lo and hi: s = butter(n, [lo, hi], 'band', fs=SR, output='sos')
    else: s = butter(n, lo or hi, 'high' if lo else 'low', fs=SR, output='sos')
    return sosfiltfilt(s, x)
def flatten(x, lo, hi, target):
    """Warp time so the partial between lo and hi stays at target Hz (slow drift only)."""
    ph = np.unwrap(np.angle(hilbert(band(x, lo, hi, 3)))); f = np.gradient(ph) * SR / 2 / np.pi
    w = int(.25 * SR) | 1; f = np.convolve(np.pad(np.clip(f, lo, hi), w // 2, 'edge'), np.ones(w) / w, 'valid')
    pos = np.concatenate([[0], np.cumsum(f / target)[:-1]]) / SR           # output time of each input sample
    return np.interp(np.arange(0, pos[-1], 1 / SR), pos, x), f
def level(x, w=.15):
    e = np.sqrt(np.convolve(np.pad(x ** 2, int(w * SR) // 2, 'reflect'), np.ones(int(w * SR)) / int(w * SR), 'same'))[int(w * SR) // 2:][:len(x)]
    return x / e * np.mean(e)
def loop(x, start, seconds, fade=.18, period=None):
    """Close a cycle: the audio after the end is faded over the beginning.
    The length moves by up to one period for the best phase match; gain follows the real correlation."""
    a, n, k = int(start * SR), int(seconds * SR), int(fade * SR)
    if period is None: period = .03
    best = max(range(n, n + int(period * SR)), key=lambda m: np.dot(x[a:a + k], x[a + m:a + m + k]) /
               np.sqrt(np.dot(x[a + m:a + m + k], x[a + m:a + m + k])))
    return cut(x, a, best, k), (a, best, k)
def cut(x, a, n, k):
    y = x[a:a + n].copy(); tail = x[a + n:a + n + k]; t = np.arange(k) / k
    u, v = np.sin(t * np.pi / 2), np.cos(t * np.pi / 2)
    r = np.dot(y[:k], tail) / np.sqrt(np.dot(y[:k], y[:k]) * np.dot(tail, tail))
    y[:k] = (y[:k] * u + tail * v) / np.sqrt(1 + 2 * r * u * v); return y
def save(name, x, target, ceiling=-3.0):
    x = x - x.mean() if name not in ('KeyStart', 'demo') else x
    x = x * 10 ** ((target - db(rms(x))) / 20); c = 10 ** (ceiling / 20)
    if abs(x).max() > c:                                                   # soft knee, only the highest peaks
        kn = c * .7; m = abs(x) > kn; x[m] = np.sign(x[m]) * (kn + (c - kn) * np.tanh((abs(x[m]) - kn) / (c - kn)))
    sf.write(f'{OUT}p911_{name}.wav', x, SR, 'PCM_16'); return x

FIRE = 286.0                                                               # firing note of the recording, about 5720 rpm
s1, s2, l1, h1, h2 = (take(n) for n in ('start1', 'start2', 'load1', 'howl1', 'howl2'))
main, f2 = flatten(h2, 520, 620, 2 * FIRE); low, f1 = flatten(h1[:int(6.2 * SR)], 525, 645, 2 * FIRE)

# Torque and Exhaust: same position, length and speed
low_beat = band(low, 60, 235, 3)
n = min(len(main), len(low_beat)); body = main[:n] / rms(main[:n]) + .42 * low_beat[:n] / rms(low_beat[:n])
body = body + .7 * band(body, lo=1000)                                     # opens the rasp
body = band(level(body), hi=11000, n=3)
L = 5.75
torque, place = loop(body, .05, L, period=6 / FIRE)
exhaust = cut(band(body, hi=490, n=2), *place)
L_torque = save('Torque', torque, -16.6); L_exh = save('Exhaust', exhaust, -15.4)
bass, _ = loop(level(band(low, 85, 330, 3)), .1, 5.0, period=6 / FIRE); bass = save('Bass', bass, -14.0)
air = sosfiltfilt(butter(3, [540, 690], 'bandstop', fs=SR, output='sos'), band(l1, 700, 4900, 3))  # the layer plays at a fixed speed, so no note may stay
air = band(air, lo=700, n=3); air = level(air + 1.2 * band(air, lo=1500))
intake, _ = loop(air, .3, 4.0); intake = save('Intake', intake, -15.9)
idle_src = level(band(s1, 32, 9000, 2)[int(3.6 * SR):int(8.5 * SR)], .5)
idle, _ = loop(idle_src, .02, 4.5, period=.066); idle = save('Idle', idle, -22.3)
shift, _ = loop(level(band(s1[int(1.25 * SR):int(2.45 * SR)], 45, 800, 2), .08), 0, .924, .12); shift = save('Shift', shift, -11.9)

# KeyStart: approved Lambo starter (slightly lower) up to 1.5 s, then our own catch settling on our idle
lam, _ = sf.read(REF + 'KeyStart.wav'); CATCH = 1.5
src = lam[int(.10 * SR):int(1.488 * SR)]; crank = np.interp(np.linspace(0, len(src) - 1, int(CATCH * SR)), np.arange(len(src)), src)
crank[:480] *= np.linspace(0, 1, 480); crank[-960:] *= np.linspace(1, 0, 960)
total = int(3.4 * SR); key = np.zeros(total); key[:len(crank)] = crank
flare = s2[int(.42 * SR):int(1.50 * SR)].copy(); flare *= 10 ** (-14.5 / 20) / rms(flare[:int(.35 * SR)])
flare *= 10 ** (np.interp(np.arange(len(flare)) / SR, [0, .33, .42, .75, 1.1], [0, 0, 5, 3, 0]) / 20)  # softens the sudden drop after the catch
flare[:240] *= np.linspace(0, 1, 240); k = int(.45 * SR); q = np.linspace(0, np.pi / 2, k); flare[-k:] *= np.cos(q)
a = int(CATCH * SR); key[a:a + len(flare)] += flare
b = a + len(flare) - k; rest = np.resize(idle, total - b).copy(); rest[:k] *= np.sin(q); key[b:] += rest
key[-int(.25 * SR):] *= np.cos(np.linspace(0, np.pi / 2, int(.25 * SR))) ; key = save('KeyStart', key, db(rms(key)))

# Demo with the game's own formula: 1.5 s starter, idle, pull with one upshift, lift
DT = 1 / 200; T = 10.4; N = int(T / DT); LIM = (.38, .64, .85, 1.); SH = .30
gear, rev, sh, frm, hold, v = 0, 0., 0., 0., 0., 0.; tr = {c: np.zeros(N) for c in ('rev', 'load', 'cut', 'imp')}
for i in range(N):
    t = i * DT; gas = 1. if 3.4 <= t < 8.3 else 0.
    v = min(.60, v + DT * (.150 if v < .38 else .085)) if gas else max(0, v - DT * .16)
    hold -= DT
    if hold <= 0 and gear < 3 and v >= LIM[gear]: gear += 1; frm = rev; sh = SH; hold = 1.05
    ph = min(1, max(0, 1 - sh / SH)); dip = 4 * ph * (1 - ph); c = dip * dip
    imp = .55 * max(0, 1 - (ph - .81) ** 2 / .0361) ** 2; wheel = v / LIM[gear]
    target = min(1, wheel + gas * .23 * min(1, max(0, 1 - wheel * 1.65)))
    rev = frm + (target - frm) * ph * ph * (3 - 2 * ph) if sh > 0 else rev + (target - rev) * min(1, DT * (7 if target > rev else 5))
    tr['rev'][i], tr['load'][i], tr['cut'][i], tr['imp'][i] = rev, gas * (1 - .45 * c), c, imp; sh = max(0, sh - DT)
tt = np.arange(int(T * SR)) / SR; g = {c: np.interp(tt, np.arange(N) * DT, tr[c]) for c in tr}
Rev, Ld, Cut = g['rev'], g['load'], g['cut']; Run = np.clip((tt - 1.3) / .2, 0, 1); Pull = Ld * (.66 + .34 * Rev)
rg = Run * (.31 + .21 * Rev) * (1 - .26 * Cut)
def play(x, pitch): p = np.cumsum(np.broadcast_to(pitch, tt.shape)) % len(x); return np.interp(p, np.arange(len(x) + 1), np.append(x, x[0]))
def mix(I, K, To, Ex, Ba, In, Sh):
    y = play(I, 1 + .88 * Rev) * Run * (.24 - .21 * Rev) + play(To, .31 + .82 * Rev) * rg * (1.35 * .105 * Rev + .6 * Pull + .008)
    y += play(Ex, .31 + .82 * Rev) * rg * (.012 + .135 * Rev * (1 - .57 * Ld))
    y += play(Ba, .248 + 1.752 * Rev) * rg * 4 * (.010 + .015 * Pull + .021 * Rev) * np.minimum(1, Rev * 4)
    y += play(In, 1.) * rg * 10 * (.007 * Pull + .015 * Pull * Rev + .002 * Rev + .007 * Cut) + play(Sh, 1.) * Run * .034 * g['imp']
    y[:len(K)] += K[:len(y)] * .34 * (1 - .8 * Run[:len(K)]); y[-14400:] *= np.linspace(1, 0, 14400); return y
Y = mix(idle, key, L_torque, L_exh, bass, intake, shift)
R = mix(*(sf.read(REF + c + '.wav')[0] for c in ('Idle', 'KeyStart', 'Torque', 'Exhaust', 'Bass', 'Intake', 'Shift')))
gain = 10 ** (-3 / 20) / abs(Y).max(); sf.write(OUT + 'rennard_demo.wav', Y * gain, SR, 'PCM_16')
print('demo gain %.1f dB' % db(gain), ' drift howl2 %.0f-%.0f howl1 %.0f-%.0f' % (f2.min(), f2.max(), f1.min(), f1.max()))
print('same mix, rms per second  p911', [round(db(rms(Y[i * SR:(i + 1) * SR])), 1) for i in range(10)]); print('                         Lambo', [round(db(rms(R[i * SR:(i + 1) * SR])), 1) for i in range(10)])
print('rev per half second', np.round(tr['rev'][::100], 2))
