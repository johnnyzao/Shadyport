"""Rebuild the Movement 13 footsteps from raw/. Optional argument: output folder."""
from pathlib import Path
import sys
import numpy as np
import soundfile as sf
from scipy.signal import butter, sosfilt

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[3] / ".agents/skills/shadyport-sound/scripts"))
import clean_sound as c

SR, TAKES = c.SR, 10


def hits(x, gap):
    """Separate peaks as (sample, level, level above the surrounding silence)."""
    h = SR // 200
    e = np.sqrt((x[:len(x) // h * h].reshape(-1, h) ** 2).mean(1))
    e = np.convolve(e, np.ones(3) / 3, "same")
    found = []
    for i in np.argsort(-e):
        if e[i] < e.max() * .22:
            break
        if all(abs(i - j) > gap / .005 for j in found):
            found.append(i)
    out = []
    for i in sorted(found):
        if i < 6 or i + 30 > len(e):
            continue
        before, after = np.median(e[max(0, i - 24):max(1, i - 8)]), np.median(e[i + 26:i + 36])
        out.append((i * h, c.db(e[i]), c.db(e[i]) - c.db(max(before, after))))
    return out


def shape(s):
    """Median frequency in Hz and time to fall 20 dB in ms."""
    power = abs(np.fft.rfft(s, SR)) ** 2
    e = np.array([np.sqrt((s[i:i + 240] ** 2).mean()) for i in range(0, len(s) - 240, 240)])
    k = e.argmax()
    fall = next((j for j in range(k, len(e)) if e[j] < e[k] * .1), len(e))
    return int(np.searchsorted(np.cumsum(power) / power.sum(), .5)), (fall - k) * 5


def level(s, loudness):
    return s * 10 ** ((loudness - c.loudness(s)) / 20)


def join(*parts):
    y = np.zeros(max(int(t * SR) + len(s) for t, s in parts))
    for t, s in parts:
        i = int(t * SR)
        y[i:i + len(s)] += s
    return y


def steps(name, low, high, longest, tone=0, pre=.012, post=.11, clean=16, gap=.16):
    """Every clean footfall within the timbre, nearest to the usual level of its take first."""
    pool = []
    for p in sorted((HERE / "raw").glob(name + "*.mp3")):
        x, kept = c.read(str(p)), []
        for at, loud, above in hits(x, gap):
            if above < clean:
                continue
            part = x[max(0, at - int((pre + .02) * SR)):at + int((post + .05) * SR)].copy()
            s, _ = c.hit(part, pre, post, tone, 0, 90)
            centre, fall = shape(s)
            if low <= centre <= high and fall <= longest:
                kept.append((s, loud, centre))
        usual = np.median([k[1] for k in kept]) if kept else 0
        pool += [(abs(k[1] - usual), k[0], np.clip(k[1] - usual, -2.5, 2.5), k[2]) for k in kept]
    pool.sort(key=lambda k: k[0])
    if len(pool) < TAKES:
        sys.exit(f"Only {len(pool)} usable footfalls in {name}")
    return [k[1:] for k in pool]


def backpack():
    """One rustle per 0.35 s window, tightened to 90 ms."""
    pool = []
    for p in sorted((HERE / "raw").glob("roupa*.mp3")):
        x, w = c.read(str(p)), int(.35 * SR)
        for i in range(0, len(x) - w, w):
            k = i + abs(x[i:i + w]).argmax()
            a = max(0, k - int(.07 * SR))
            q = x[a:a + int(.24 * SR)]
            if len(q) == int(.24 * SR):
                q = sosfilt(butter(2, [180, 5000], "bandpass", fs=SR, output="sos"), q) * np.hanning(len(q)) ** .7
                pool.append((c.loudness(q), q))
    usual = np.median([k[0] for k in pool])
    pool.sort(key=lambda k: abs(k[0] - usual))
    n, a, out = int(.09 * SR), int(.012 * SR), []
    for _, q in pool[:TAKES]:
        i = np.convolve(q ** 2, np.ones(n), "valid").argmax()
        s = q[i:i + n].copy()
        s[:a] *= np.linspace(0, 1, a) ** 2
        s[a:] *= np.cos(np.linspace(0, np.pi / 2, n - a)) ** 2
        out.append(s)
    return out


def land(pool):
    """Both feet, 35 ms apart."""
    return [(join((0, level(pool[i][0], -20)), (.035, level(pool[(i + 3) % TAKES][0], -23))), pool[i][1] / 2) for i in range(TAKES)]


def soften(pool, cutoff):
    sos = butter(2, cutoff, "lowpass", fs=SR, output="sos")
    return [(sosfilt(sos, k[0]), k[1]) for k in pool]


def bank():
    run, sprint = steps("toque", 340, 560, 40)[:TAKES], steps("sprint", 440, 720, 45)[:TAKES]
    heavy = steps("sprint", 330, 620, 60, -3)[:TAKES]
    # Sand is a soft scrape: a slower attack, and the brighter half for the sprint.
    sand = sorted(steps("areia", 600, 1700, 170, 0, .03, .13, 4, .2)[:TAKES * 2], key=lambda k: k[2])
    if len(sand) < TAKES * 2:
        sys.exit(f"Only {len(sand)} sand footfalls")
    slow, fast = sand[:TAKES], sand[TAKES:]
    return {"Run_Hard": run, "Sprint_Hard": sprint, "Crouch_Hard": soften(run[::-1], 1800), "Jump_Hard": run[::-1],
            "Land_Hard": land(heavy), "Stop_Hard": heavy,
            "Run_Sand": slow, "Sprint_Sand": fast, "Crouch_Sand": soften(slow[::-1], 1800), "Jump_Sand": slow[::-1],
            "Land_Sand": land(fast), "Stop_Sand": fast[::-1]}


def main():
    folder = Path(sys.argv[1]) if len(sys.argv) > 1 else HERE
    folder.mkdir(parents=True, exist_ok=True)
    pack = backpack()
    for cue, pool in bank().items():
        made = []
        for i, k in enumerate(pool):
            s = join((0, level(pack[i], -30)), (.008, level(k[0], -20)))
            s = level(np.r_[0, s, np.zeros(240)], -20 + k[1])
            s *= min(1, .89 / abs(s).max())
            sf.write(str(folder / f"M13_{cue}_{i + 1}.wav"), s, SR, subtype="PCM_16")
            made.append((*shape(s), len(s) / SR * 1000, c.loudness(s)))
        a = np.median(made, 0)
        print(f"{cue:12s} centre {a[0]:5.0f} Hz  fall {a[1]:3.0f} ms  length {a[2]:3.0f} ms  loudness {a[3]:5.1f}")


if __name__ == "__main__":
    main()
