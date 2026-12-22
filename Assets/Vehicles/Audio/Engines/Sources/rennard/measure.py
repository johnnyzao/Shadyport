"""Format, level and loop measurements next to the Lambo reference. Run from the project root."""
import numpy as np, soundfile as sf
from scipy.signal import butter, sosfiltfilt
db = lambda v: 20 * np.log10(v + 1e-12)
for c in ('Idle', 'KeyStart', 'Torque', 'Bass', 'Exhaust', 'Intake', 'Shift'):
    for p in ('output/rennard-engine/rennard_', 'Assets/Vehicles/Audio/Engines/Lambo_'):
        f = p + c + '.wav'; i = sf.info(f); x, r = sf.read(f); y = np.concatenate([x[-r // 2:], x[:r // 2]]) if len(x) >= r else np.tile(x, 4)
        s = f'{c:9}{"p911 " if "rennard" in p else "Lambo"} {i.subtype} {i.channels}ch {r} {len(x)/r:.3f}s rms {db(np.sqrt((x**2).mean())):.1f} peak {db(abs(x).max()):.1f}'
        if c == 'KeyStart':
            n = r // 20; e = [db(np.sqrt((x[k * n:k * n + n] ** 2).mean())) for k in range(len(x) // n)]; print(s, ' 1.30-1.90 s, 50 ms:', np.round(e[26:38], 0))
        else:
            step = abs(np.diff(np.append(x, x[0]))); h = sosfiltfilt(butter(4, 6000, 'high', fs=r, output='sos'), np.tile(x, 3))[len(x) - r // 50:2 * len(x) + r // 50]
            w = r // 100; j = np.array([np.sqrt((h[k:k + w] ** 2).mean()) for k in range(0, len(h) - w, w // 2)]); seam = max(j[1:4].max(), j[-4:].max())
            z = np.tile(x, 2); lv = [np.sqrt((z[k:k + r // 10] ** 2).mean()) for k in range(0, len(x), r // 50)]
            print(s, f' join step {step[-1]:.4f} (median {np.median(step):.4f} p99 {np.percentile(step, 99):.4f})  hiss at join/typical {db(seam / np.median(j)):.1f} dB  level spread {db(max(lv) / min(lv)):.1f} dB')
