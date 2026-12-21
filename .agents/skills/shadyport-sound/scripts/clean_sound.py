"""Clean sounds: download takes, measure, assemble only the requested actions and verify the result.

python clean_sound.py fetch   STATE.txt FOLDER name="start of the description" ...
python clean_sound.py measure FOLDER
python clean_sound.py mix     RECIPE.json OUTPUT_FOLDER
python clean_sound.py check   FILES.wav --sounds N [--gain G]
Needs numpy, scipy, soundfile and av."""
import argparse, glob, json, os, sys, urllib.request
import numpy as np, soundfile as sf
from scipy.signal import butter, lfilter, resample, resample_poly, sosfilt

SR = 48000
sys.stdout.reconfigure(encoding="utf-8")
db = lambda v: 20 * np.log10(max(float(v), 1e-6))


def read(path):
    if path.lower().endswith(".wav"):
        x, sr = sf.read(path)
        x = x if x.ndim == 1 else x.mean(1)
    else:
        import av
        with av.open(path) as c:
            sr = c.streams.audio[0].rate
            x = np.concatenate([f.to_ndarray() for f in c.decode(audio=0)], 1).astype(float)
        x = x.mean(0) / (32768 if abs(x).max() > 2 else 1)
    g = np.gcd(SR, sr)
    return x if sr == SR else resample_poly(x, SR // g, sr // g)


def loudness(y, window=.1):
    """Loudest perceived volume over 100 ms, with K weighting."""
    y = lfilter([1.53512485958697, -2.69169618940638, 1.19839281085285], [1, -1.69065929318241, .73248077421585], y)
    y = lfilter([1, -2, 1], [1, -1.99004745483398, .99007225036621], y)
    n = int(window * SR)
    c = np.cumsum(np.r_[0, np.pad(y, (0, max(0, n - len(y)))) ** 2])
    return -.691 + 10 * np.log10((c[n:] - c[:-n]).max() / n + 1e-12)


def sounds(x, floor=0., gap=.03):
    """Stretches with sound, separated by at least 30 ms below the threshold."""
    on = np.flatnonzero(abs(x) > floor)
    if not len(on):
        return []
    cut = np.flatnonzero(np.diff(on) > gap * SR)
    return list(zip(on[np.r_[0, cut + 1]], on[np.r_[cut, len(on) - 1]] + 1))


def game_mix(x, gain, master=1.):
    """Compressor e limitador do submix principal, iguais a InstallLimiter em ShadyportSfx.cpp."""
    def envelope(a, attack, release):
        out, e = [], 0.
        for v in a.tolist():
            c = attack if v > e else release
            e = v + c * (e - v)
            out.append(e)
        return np.array(out)
    x = x * gain * 10 ** (6 / 20)
    over = 20 * np.log10(envelope(abs(x), np.exp(-1 / (.003 * SR)), np.exp(-1 / (.095 * SR))) + 1e-9) + 18
    slope = 1 / 2.4 - 1
    g = np.where(over < -3, 0, np.where(over > 3, slope * over, slope * (over + 3) ** 2 / 12))
    look = int(.003 * SR)
    x = x * 10 ** ((np.r_[g[look:], np.full(look, g[-1])] + 10) / 20)
    return x * np.minimum(1, 10 ** (-1.5 / 20) / np.maximum(envelope(abs(x), 0., np.exp(-1 / (.07 * SR))), 1e-9)) * master


def fetch(a):
    # The file is the response of creative_get_flow_run_status. Signed URLs are never shown or saved.
    names = dict(n.split("=", 1) for n in a.names)
    data = json.loads(open(a.status, encoding="utf-8").read())
    os.makedirs(a.folder, exist_ok=True)
    count, waiting = {}, 0
    for g in data["generations"]:
        if not g.get("thumbnail_url"):
            waiting += 1
            continue
        name = next((n for n, start in names.items() if g["prompt"].startswith(start)), None)
        if name is None:
            sys.exit(f"No name for the description: {g['prompt'][:60]}")
        if not g["thumbnail_url"].startswith("https://elevenlabsusercontent.com/"):
            sys.exit("Unexpected address.")
        count[name] = count.get(name, 0) + 1
        while os.path.exists(f"{a.folder}/{name}{count[name]}.mp3"):
            count[name] += 1
        request = urllib.request.Request(g["thumbnail_url"], headers={"User-Agent": "Mozilla/5.0"})
        body = urllib.request.urlopen(request, timeout=30).read()
        open(f"{a.folder}/{name}{count[name]}.mp3", "wb").write(body)
    print(f"{sum(count.values())} downloaded", count, f"· {waiting} unfinished" if waiting else "")


def measure(a):
    print("take        peak dB  instant  signal/noise  hits  centre Hz  verdict")
    for p in sorted(glob.glob(a.folder + "/*.mp3") + glob.glob(a.folder + "/*.wav")):
        x = read(p)
        h = SR // 50
        e = np.sqrt((x[:len(x) // h * h].reshape(-1, h) ** 2).mean(1))
        peak, snr = abs(x).max(), db(e.max()) - db(np.median(e))
        hits = len(sounds(np.repeat(e, h), e.max() * .18, .05))
        s = abs(np.fft.rfft(x)) ** 2
        centre = (s * np.fft.rfftfreq(len(x), 1 / SR)).sum() / max(s.sum(), 1e-12)
        verdict = "reject: nearly silent" if db(peak) < -34 else "reject: noise" if snr < 14 else "warning: several hits" if hits > 1 else "good"
        print(f"{os.path.basename(p)[:-4]:11s} {db(peak):6.1f} {abs(x).argmax() / SR:8.2f} {snr:11.0f} {hits:8d} {centre:10.0f}  {verdict}")


def hit(x, pre, post, tone, low, high):
    """Cuts out a single hit around the peak, with soft fade-in and fade-out."""
    if tone:
        x = resample(x, int(len(x) * 2 ** (-tone / 12)))
    peak = abs(x).argmax()
    start = max(0, peak - int(pre * SR))
    s, p = np.pad(x[start:peak + int(post * SR)], (0, 240)), peak - start
    s = sosfilt(butter(2, high, "highpass", fs=SR, output="sos"), s)
    if low:
        s = sosfilt(butter(2, low, "lowpass", fs=SR, output="sos"), s)
    fade_in, fade_out = max(48, int(p * .6)), int(.6 * (len(s) - p))
    s[:fade_in] *= np.linspace(0, 1, fade_in) ** 2
    s[-fade_out:] *= np.cos(np.linspace(0, np.pi / 2, fade_out)) ** 2
    return s * 10 ** ((-20 - loudness(s)) / 20), p


VERSIONS = {"direto": {}, "cinema": {"tone": -3, "tail": 1.5}, "curto": {"tail": .5},
            "macio": {"tone": -1, "lowpass": 1500}, "firme": {"tone": 2.5, "highpass": 220, "tail": .8}}


def mix(a):
    r = json.load(open(a.recipe, encoding="utf-8"))
    raw = os.path.join(os.path.dirname(os.path.abspath(a.recipe)), r["raw"])
    os.makedirs(a.out, exist_ok=True)
    for name, v in r.get("versions", VERSIONS).items():
        for k in range(r.get("takes", 3)):
            y = np.zeros(round(r["seconds"] * SR))
            for e in r["actions"]:
                files = e["files"]
                s, p = hit(read(f"{raw}/{files[k % len(files)]}.mp3"), e.get("pre", .012), max(.04, e.get("post", .15) * v.get("tail", 1)),
                           v.get("tone", 0) + [0, -.35, .35][k % 3], v.get("lowpass", 0), v.get("highpass", 70))
                at = round(e["at"] * SR) - p
                s, at = s[max(0, -at):], max(0, at)
                s = s[:len(y) - at]
                y[at:at + len(s)] += s * 10 ** (e.get("db", 0) / 20)
            for _ in range(8):
                y *= 10 ** ((r.get("loudness", -20) - loudness(y)) / 20)
                k_ = abs(y) > .45
                y[k_] = np.sign(y[k_]) * (.45 + .17 * np.tanh((abs(y[k_]) - .45) / .17))
            y[:2] = y[-240:] = 0
            sf.write(f"{a.out}/{r['name']}-{name}-{'ABCDEFGH'[k]}.wav", y, SR, subtype="PCM_16")
    print("Montado em", a.out)


def check(a):
    bad = 0
    for p in [f for g in a.files for f in sorted(glob.glob(g))]:
        info, x = sf.info(p), sf.read(p, dtype="int16")[0]
        form = (info.channels, info.samplerate, info.subtype) == (1, SR, "PCM_16")
        x = (x if x.ndim == 1 else x[:, 0]) / 32768
        found = sounds(x)
        ok = form and len(found) == a.sounds and x[0] == x[-1] == 0 and abs(x).max() < .98
        bad += not ok
        times = " · ".join(f"{(s + abs(x[s:e]).argmax()) / SR:.2f}" for s, e in found)
        level = f"  no jogo {loudness(game_mix(x, a.gain)):.1f} dB" if a.gain else ""
        print("OK   " if ok else "FAIL", os.path.basename(p), f"{len(found)} sounds in {times} s  volume {loudness(x):.1f} dB{level}")
    sys.exit(bool(bad))


if __name__ == "__main__":
    q = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    c = q.add_subparsers(required=True)
    s = c.add_parser("fetch"); s.add_argument("status"); s.add_argument("folder"); s.add_argument("names", nargs="+"); s.set_defaults(run=fetch)
    s = c.add_parser("measure"); s.add_argument("folder"); s.set_defaults(run=measure)
    s = c.add_parser("mix"); s.add_argument("recipe"); s.add_argument("out"); s.set_defaults(run=mix)
    s = c.add_parser("check"); s.add_argument("files", nargs="+"); s.add_argument("--sounds", type=int, required=True); s.add_argument("--gain", type=float); s.set_defaults(run=check)
    a = q.parse_args(); a.run(a)
