"""Builds the seven Supra engine layers and the demo from originals/. Run from the project root."""
import sys
from pathlib import Path
import numpy as np
import soundfile as sf
from scipy.signal import butter, resample, resample_poly, sosfiltfilt

sys.path.insert(0, ".agents/skills/shadyport-sound/scripts")
from clean_sound import SR, db, read

HERE = Path(__file__).parent
REF = Path("Assets/Vehicles/Audio/Engines")
take = lambda n: read(str(HERE / "originals" / (n + ".mp3")))
filt = lambda x, f, kind, order=2: sosfiltfilt(butter(order, f, kind, fs=SR, output="sos"), x)
rms = lambda x: np.sqrt((x ** 2).mean())


def shelf(x, f, gain):
    """Lift everything above f by gain dB, gently."""
    return x + (10 ** (gain / 20) - 1) * filt(x, f, "highpass", 1)


def loop(x, start, seconds, fade, length=None):
    """Cut a loop. Its length moves up to 25 ms until both ends agree, then it is resampled (under 0.5 %) to the exact time."""
    n, f, a = round(seconds * SR), round(fade * SR), round(start * SR)
    p = x[a:a + f]

    def alike(m):
        q = x[a + m:a + m + f]
        return float((p * q).sum() / np.sqrt((p * p).sum() * (q * q).sum()))

    m = length or max(range(n - 1200, n + 1201, 3), key=alike)
    rho = alike(m)
    t = (np.arange(f) + .5) / f * np.pi / 2
    y = x[a:a + m].copy()
    norm = np.sqrt(1 + 2 * max(rho, 0) * np.sin(t) * np.cos(t))  # constant power for waves that are partly alike
    y[:f] = (y[:f] * np.sin(t) + x[a + m:a + m + f] * np.cos(t)) / norm
    return resample(y, n), rho, m


def level(x, target, ceiling=-4.0):
    """Set the loudness. Only samples above half the ceiling are rounded off."""
    top = 10 ** (ceiling / 20)
    knee, gain = top / 2, 10 ** (target / 20) / rms(x)
    for _ in range(30):
        y = x * gain
        over = np.maximum(abs(y) - knee, 0)
        y = np.where(over > 0, np.sign(y) * (knee + (top - knee) * np.tanh(over / (top - knee))), y)
        gain *= 10 ** (target / 20) / rms(y)
    return y


def layers():
    out, note = {}, {}
    # Load 3 played 1.5 times faster: firing pulse 175 -> 262 Hz. Torque and Exhaust share position and speed.
    load = filt(resample_poly(take("load3"), 2, 3), 45, "highpass")
    torque, note["Torque"], note["length"] = loop(shelf(load, 400, 9), 0, 6.32, .18)
    ex, note["Exhaust"], _ = loop(filt(load, 520, "lowpass"), 0, 6.32, .18, note["length"])
    out["Torque"], out["Exhaust"] = level(torque, -16.6), level(ex, -15.4)
    # Air only: a high band without the pulse, because the game never changes its pitch
    air = filt(filt(resample_poly(take("load3"), 2, 3), 900, "highpass", 4), 4300, "lowpass")
    air, note["Intake"], _ = loop(air, 1.2, 4.0, .18)
    out["Intake"] = level(air, -15.9)
    idle_take = shelf(filt(take("start4"), 28, "highpass"), 250, 8)
    idle, note["Idle"], _ = loop(idle_take, 1.0, 6.0, .18)
    out["Idle"] = level(idle, -22.4)
    # Bass: the partials of load 3 below 400 Hz, as clean sines on whole periods, like the seven current cars
    base = 43.75 * 1.5
    n = round(19 / base * SR)
    t = np.arange(n) / n * 19 * 2 * np.pi
    out["Bass"] = level(sum(10 ** (g / 20) * np.sin(k * t + k * .7) for k, g in ((2, 0), (1, -20), (3, -14), (4, -4), (5, -20), (6, -12))), -13.7)
    # Shift: 1 s of one low tone, 83 Hz in the current cars, 66 Hz here
    out["Shift"] = 10 ** (-6 / 20) * np.sin(2 * np.pi * 66 * (np.arange(SR) + .5) / SR)
    # KeyStart: starter alone, engine catches at 1.5 s, then settles on the same take as Idle
    n = round(3.3 * SR)
    key = np.zeros(n)
    crank = filt(take("crank1"), 120, "highpass")[round(.09 * SR):]
    crank = crank[:round(1.56 * SR)] * 10 ** (-25 / 20) / rms(crank[round(.3 * SR):round(1.4 * SR)])
    crank = np.tanh(crank / .35) * .35
    crank[:240] *= np.linspace(0, 1, 240)
    crank[-4800:] *= np.cos(np.linspace(0, np.pi / 2, 4800))
    key[:len(crank)] += crank
    fire = shelf(filt(take("start2"), 28, "highpass"), 250, 6)
    env = np.sqrt(np.convolve(fire ** 2, np.ones(480) / 480, "same"))
    catch = int(np.argmax(env > 10 ** (-20 / 20)))
    note["catch in start2"] = catch / SR
    fire = fire[catch - 960:][:n - round(1.48 * SR)] * .8
    fire[:960] *= np.linspace(0, 1, 960) ** 2
    a, b = round(.95 * SR), round(1.45 * SR)
    g = np.interp(np.arange(len(fire)), [a, b], [0, np.pi / 2])
    tail = idle_take[SR:SR + len(fire)] * rms(out["Idle"]) / rms(idle_take)
    key[-len(fire):] += fire * np.cos(g) + tail * np.sin(g)
    key[-2880:] *= np.cos(np.linspace(0, np.pi / 2, 2880))
    out["KeyStart"] = key * min(1, 10 ** (-6.4 / 20) / abs(key).max())
    return out, note


def demo(s):
    """The gear and mix rules of ShadyportMotorGears.h and ShadyportCar.cpp, default gearbox, listener at the car."""
    unit = lambda v: min(1., max(0., v))
    limits, seconds, fps = (.38, .64, .85, 1.), .30, 200
    total, go, lift = 10.5, 4.3, 9.2
    step, n = SR // fps, round(10.5 * SR)
    names = ("Idle", "Torque", "Exhaust", "Bass", "Intake", "Shift")
    gain, pitch = {k: [] for k in names}, {k: [] for k in names}
    v = rev = shift = came = hold = 0.
    gear, shifts, dt = 1, [], 1 / fps
    start = len(s["KeyStart"]) / SR
    for i in range(round(total * fps)):
        t = i * dt
        gas = 1. if go <= t < lift else 0.
        v = min(.62, v + dt * .135) if gas else max(0., v - dt * .05 * (t >= lift))
        hold -= dt
        if hold <= 0 and gear < 4 and v >= limits[gear - 1]:
            gear, came, shift, hold = gear + 1, rev, seconds, 1.05
            shifts.append(round(t, 2))
        phase = unit(1 - shift / seconds)
        cut = (4 * phase * (1 - phase)) ** 2
        impact = .55 * unit(1 - (phase - .81) ** 2 / .0361) ** 2
        wheel = v / limits[gear - 1]
        target = unit(wheel + gas * .23 * unit(1 - wheel * 1.65))
        rev = came + (target - came) * phase * phase * (3 - 2 * phase) if shift > 0 else rev + (target - rev) * unit(dt * (7 if target > rev else 5))
        load = gas * (1 - .45 * cut)
        shift = max(0., shift - dt)
        run = max(unit(1 - (start - t) / .2), min(1., v * 12))
        pull, coast = load * (.66 + .34 * rev), .105 * rev
        e = run * (.31 + .21 * rev) * (1 - .26 * cut)
        rate = .31 + .82 * rev
        air = .007 * pull + .015 * pull * rev + .002 * rev + .007 * cut
        tone = .010 + .015 * pull + .021 * rev
        for k, g, p in (("Idle", run * (.24 - .21 * rev), 1 + .88 * rev), ("Torque", e * (1.35 * coast + .60 * pull + .008), rate),
                        ("Exhaust", e * (.012 + .135 * rev * (1 - .57 * load)), rate), ("Bass", e * 4 * tone * min(1, rev * 4), .248 + 1.752 * rev),
                        ("Intake", e * 10 * air, 1), ("Shift", run * .034 * impact if shifts else 0, 1)):
            gain[k].append(g)
            pitch[k].append(p)
    x, at = np.zeros(n), (np.arange(len(gain["Idle"])) + .5) * step
    x[:len(s["KeyStart"])] += .34 * s["KeyStart"]
    for k in names:
        g, p = (np.interp(np.arange(n), at, d[k]) for d in (gain, pitch))
        pos = np.cumsum(p) % len(s[k])
        i = pos.astype(int)
        a, b = s[k][i], s[k][(i + 1) % len(s[k])]
        x += g * (a + (b - a) * (pos - i))
    x[-9600:] *= np.cos(np.linspace(0, np.pi / 2, 9600))
    return x * 10 ** (-3 / 20) / abs(x).max(), shifts


def describe(x, looped=True):
    P, F = abs(np.fft.rfft(x * np.hanning(len(x)))) ** 2, np.fft.rfftfreq(len(x), 1 / SR)
    bands = "/".join(f"{10 * np.log10(P[(F >= a) & (F < b)].sum() / P.sum() + 1e-9):.0f}" for a, b in ((30, 120), (120, 300), (300, 800), (800, 2500), (2500, 9000)))
    seam = abs(x[0] - x[-1]) / max(np.percentile(abs(np.diff(x)), 99.9), 1e-9)
    return f"{len(x) / SR:.3f} s | {db(abs(x).max()):.1f} | {db(rms(x)):.1f} | {bands} | {f'{seam:.2f}' if looped else 'once'}"


if __name__ == "__main__":
    out, note = layers()
    print({k: round(v, 3) for k, v in note.items()})
    for k in ("Idle", "KeyStart", "Torque", "Bass", "Exhaust", "Intake", "Shift"):
        sf.write(HERE / f"sopra_{k}.wav", out[k], SR, "PCM_16")
        print(k, "|", describe(read(str(HERE / f"sopra_{k}.wav")), k != "KeyStart"), "\n   Lambo |", describe(read(str(REF / f"Lambo_{k}.wav")), k != "KeyStart"))
    x, shifts = demo(out)
    sf.write(HERE / "sopra_demo.wav", x, SR, "PCM_16")
    print("demo", describe(x, False), "shift at", shifts)
