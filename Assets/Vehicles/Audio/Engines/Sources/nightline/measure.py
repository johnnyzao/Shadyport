"""Compare the delivered layers with the Lambo. Run from the project root."""
import wave
import numpy as np
def read(p):
    w = wave.open(p); a = np.frombuffer(w.readframes(w.getnframes()), "<i2") / 32768
    return a, (w.getnchannels(), w.getsampwidth() * 8, w.getframerate())
db = lambda v: 20 * np.log10(max(v, 1e-9))
for k in "Idle KeyStart Torque Bass Exhaust Intake Shift demo".split():
    for who, p in (("nightline", f"output/nightline-engine/nightline_{k}.wav"), ("Lambo", f"Assets/Vehicles/Audio/Engines/Auroch_Sturm_{k}.wav")):
        if k == "demo" and who == "Lambo": continue
        a, fmt = read(p); s = abs(np.fft.rfft(a)) ** 2; q = np.fft.rfftfreq(len(a), 1 / 48000)
        line = f"{k:9}{who:6}{fmt} {len(a):7} {len(a)/48000:6.3f}s rms {db(a.std()):6.1f} peak {db(abs(a).max()):6.1f} centroid {(s*q).sum()/s.sum():5.0f}"
        if k not in ("KeyStart", "demo"):
            d = abs(np.diff(np.r_[a, a[:1]], 1)); r = np.r_[a, a]; n = 1200; L = len(a)
            wins = [db(r[i:i + n].std()) for i in range(0, L, n // 2)]; j = db(r[L - n // 2:L + n // 2].std())
            line += f"  seam step {d[-1]:.4f} (99.9% {np.quantile(d, .999):.4f}) level at seam {j:.1f}, elsewhere {min(wins):.1f}..{max(wins):.1f}"
        print(line)
