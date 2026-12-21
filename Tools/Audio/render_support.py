"""Rebuild Shadyport's support bank from archived CUDA takes and CC0 object recordings."""

import argparse
from functools import lru_cache
import hashlib
from pathlib import Path

import numpy as np
from scipy import signal
from scipy.io import wavfile

from master_loudness import biquad


ROOT = Path(__file__).resolve().parents[2]
BANK = ROOT / "Assets/Shared/Audio/SupportV2"
TAKES = BANK.with_name("SupportV2Sources")
OBJECTS = ROOT / "Assets/Weapons/Shipyard/Audio/Lambda/Foley"
SR = 48000


def samples(seconds):
    return round(seconds * SR)


def unit(x):
    return x / np.max(np.abs(x))


def band(x, lo, hi):
    return signal.sosfilt(signal.butter(3, [lo, hi], fs=SR, btype="bandpass", output="sos"), x)


@lru_cache(None)
def source(name):
    path = TAKES / (name + ".wav")
    rate, x = wavfile.read(path if path.exists() else OBJECTS / path.name)
    x = x.astype(float)
    if x.ndim > 1:
        x = x.mean(axis=1)
    return signal.resample_poly(unit(x), SR, rate)


def fade(x, attack, release):
    t = np.arange(len(x)) / SR
    ramp = lambda s: np.sin(np.minimum(1, s) * np.pi / 2) ** 2
    return x * ramp(t / attack) * ramp(t[::-1] / release)


def cut(name, start, duration, speed=1., lo=50, hi=11500, attack=.002, release=.035):
    x = source(name)[samples(start):samples(start + duration)]
    x = signal.resample_poly(x, 1000, round(speed * 1000))
    return unit(fade(band(x, lo, hi), attack, release))


def mix(*layers):
    n = max(samples(t) + len(x) for t, _, x in layers)
    out = np.zeros(n)
    for t, gain, x in layers:
        i = samples(t)
        out[i:i+len(x)] += gain * x
    return out


def tone(hz, decay, sweep=0., attack=.002):
    t = np.arange(samples(5 * decay)) / SR
    phase = hz * t + sweep * .024 * (1 - np.exp(-t / .024))
    return fade(np.sin(2 * np.pi * phase) * np.exp(-t / decay), attack, .015)


def overlap(x, seconds):
    # Rotate the splice into the clip. The loop boundary remains contiguous PCM.
    n = samples(seconds)
    angle = np.linspace(0, np.pi / 2, n)
    return np.r_[x[n:-n], x[-n:] * np.cos(angle) + x[:n] * np.sin(angle)]


def motion():
    sleeve = cut("jacket", .884, .54, 1.65, 110, 6200, .018, .075)
    clasp = cut("lightclunk1", .211, .15, .81, 115, 6900)
    yield "Equip", -22, mix(
        (0, .34, sleeve), (.006, .56, cut("mechanical2", .196, .123, 1.08, 170, 6600)),
        (.148, 1, clasp), (.172, .38, cut("thud3", .017, .14, .82)),
        (.158, .17, tone(163, .025, 60)))
    yield "Hurt", -21, mix(
        (0, 1, cut("bag", 2.318, .29, 1.04, 52, 3100)),
        (.009, .62, tone(82, .047, 85)), (0, .3, cut("cloth", .28, .14, .88)))
    yield "Slide", -20, mix(
        (0, .47, cut("bag", .195, .23, .95)),
        (.008, .93, cut("slide", 1.115, .918, 1.47, 105, 7800, .035, .18)),
        (.062, .53, cut("jacket", .9, .65, 1.3, 170, 6000, .045, .18)),
        (.391, .23, cut("boots", 2.59, .25, 1.12)))
    for i, (start, speed) in enumerate(((.202, .89), (.81, .94), (1.325, .91), (1.952, .9))):
        yield f"Step{i+1}", -24, mix(
            (0, 1, cut("boots", start, .24, speed, 63, 8500)),
            (.024, .30, cut("bag", .203, .199, speed * 1.25, 64, 790)),
            (.032, .15, cut("cloth", .09 * i, .11, 1.04, 620, 5600)))
    yield "Jump", -23, mix(
        (0, .85, cut("boots", 2.595, .254, 1.12)), (.033, .52, sleeve),
        (.08, .15, cut("zipper-1", .15, .099, .92, 250, 4000)))
    yield "Land", -20, mix(
        (0, 1, cut("boots", 1.968, .27, .73)), (.04, .72, cut("boots", .198, .27, .92)),
        (.016, .76, cut("bag", 2.31, .343, .86)), (.018, .46, tone(72, .041, 97)),
        (.055, .24, cut("cloth", .14, .29, .85)))


def cases():
    handle = cut("rattle1", .04, .26, .92, 210, 6200)
    body = cut("bag", .202, .305, .87)
    yield "CatchBag", -21, mix((0, 1, body), (.065, .54, handle),
                                (.107, .37, cut("lightclunk2", .06, .16)))
    yield "SFX_CaseThrow", -22, mix(
        (0, .5, handle), (0, 1, cut("jacket", .91, .55, 1.53, 105, 7100, .02, .08)),
        (.014, .44, cut("cloth", .199, .23, 1.08)))
    yield "SFX_CaseCatch", -21, mix(
        (0, .52, cut("cloth", .276, .215)), (.006, 1, cut("bag", 2.31, .38, 1.09)),
        (.086, .59, cut("mechanical1", .315, .184, .89, 190, 7100)))
    yield "SFX_CaseBounce", -22, mix(
        (0, 1, body), (.006, .75, cut("thud2", .014, .188, 1.04)),
        (.138, .42, cut("bag", 2.318, .25, 1.12)), (.141, .27, handle))


def vehicles():
    engine = cut("engine", .17, 2.87, 1, 34, 4900)
    yield "EngineLoop", -16, overlap(engine, .46)
    yield "GT_Skid", -19, overlap(cut("skid", .89, 2, .95, 155, 6200), .37)
    shards = cut("shards", .067, 1.1, 1.13, 420, 11500, .001, .24)
    strike = cut("clank1", .118, .325, .74, 65, 6200)
    yield "GT_Glass", -20, mix((0, 1, shards), (.026, .43, cut("shards", .74, .53, .78)),
                                (.002, .41, cut("thud3", .02, .15)))
    yield "GT_Metal", -19, mix((0, .9, strike), (.003, 1, cut("thud2", .013, .26, .8)),
                               (.016, .29, tone(273, .075, 19)))
    yield "GT_Crash", -17, mix(
        (0, 1, cut("crash", .047, .715, 1.05, 54, 7900, .002, .184)),
        (.011, .69, tone(61, .075, 130)), (.034, .48, strike))
    yield "GT_Landing", -18, mix(
        (0, .94, cut("thud3", .012, .296, .62, 42, 3900)), (.01, .7, tone(69, .072, 100)),
        (.056, .64, cut("bag", .187, .26, .74)), (.071, .45, cut("crash", .397, .34, .87)))
    yield "GT_Wreck", -16, mix(
        (0, 1, cut("crash", .046, 1.97, .81, 37, 9200, .004, .29)),
        (.027, .81, tone(53, .131, 117)), (.076, .44, shards), (.46, .42, strike))


def harbour():
    yield "Horn", -17, mix(
        (0, 1, cut("ferry", .03, 1.96, .91, 48, 5100, .03, .4)),
        (.07, .42, cut("ferry", .03, 1.35, 1.21, 86, 2800, .08, .41)),
        (.33, .18, cut("ferry", .03, 1.54, .905, 68, 1300, .12, .5)))
    yield "Siren", -19, mix(
        (0, 1, cut("alarm", .076, 2.31, .89, 280, 5800, .009, .42)),
        (0, .8, cut("mechanical2", .401, .17, .7)), (.016, .71, tone(217, .063, 46)))
    # A continuous wind bed keeps the tide moving between individual wavelets.
    t = np.arange(samples(18.4)) / SR
    air = np.random.default_rng(987).normal(size=len(t))
    wind = unit(band(air, 79, 690)) + .29 * unit(band(air, 720, 4700))
    wind *= .67 + .13*np.sin(1.11*t) + .09*np.sin(2.42*t)
    sea = mix((0, .87, wind),
              (0, .38, cut("surf", 1.16, 1.97, .87, 100, 7400, .6, .75)),
              (1.57, .48, cut("quay", .08, 3.49, .88, 98, 6200, .49, .83)),
              (3.99, .27, cut("surf", .04, .81, .72, 140, 5400, .38, .44)),
              (5.11, .24, cut("gull", .21, 2.48, .95, 300, 4900, .22, .43)),
              (5.62, .39, cut("quay", 1.91, 1.69, .81, 170, 6400, .73, .68)),
              (7.38, .54, cut("surf", .02, 3.08, .96, 80, 8400, .48, .57)),
              (10.18, .32, cut("quay", 2.03, 1.53, 1.09, 110, 4800, .48, .58)),
              (11.4, .12, cut("gull", .25, .79, .84, 210, 3800, .2, .25)),
              (12.45, .41, cut("surf", 1.12, 1.87, .76, 110, 7100, .71, .86)),
              (14.44, .33, cut("quay", .92, 2.62, 1.17, 100, 6400, .44, .74)),
              (16.15, .41, cut("surf", .02, .83, .73, 110, 6600, .51, .55)))
    yield "SFX_Harbour", -15, overlap(sea, 1.36)


def interface():
    click = cut("typewriter", .004, .087, .96, 330, 5700, .001, .031)
    # Short wooden attacks and the same open fifth across navigation and markers.
    def key(hz, decay):
        return mix((0, .86, tone(hz, decay, hz * .14)), (0, .38, tone(2.07*hz, decay*.53)),
                   (.001, .62, click))
    yield "Tap", -23, mix((0, 1, key(329.63, .029)), (.01, .44, cut("thud3", .02, .15)))
    yield "SFX_MenuMove", -26, key(493.88, .019)
    yield "SFX_MenuConfirm", -22, mix((0, .71, key(493.88, .023)), (.062, 1, key(739.99, .043)))
    yield "Ping", -21, mix((0, 1, key(987.77, .05)), (.029, .46, tone(1479.98, .052)))
    yield "Chime", -22, mix((0, .76, key(739.99, .039)), (.079, 1, key(493.88, .071)))


def level(x):
    for kind in ("shelf", "high"):
        x = signal.lfilter(*biquad(SR, kind), x)
    n = samples(.4)
    energy = np.cumsum(np.pad(x*x, (1, n)))
    return -.691 + 10*np.log10(np.max(energy[n:] - energy[:-n]) / n)


def render(out):
    out.mkdir(exist_ok=True, parents=True)
    for group in (motion, cases, vehicles, harbour, interface):
        for name, target, x in group():
            x = unit(x)
            for drive in (1., 1.65, 2.5):
                y = np.tanh(x * drive)
                y *= 10 ** ((target - level(y)) / 20)
                peak = np.max(np.abs(signal.resample_poly(y, 4, 1)))
                if peak < .83:
                    break
            y *= min(1., .83 / peak)
            pcm = np.round(y * 32767).astype("<i2")
            path = out / (name + ".wav")
            wavfile.write(path, SR, pcm)
            rate, actual = wavfile.read(path)
            assert rate == SR and actual.ndim == 1 and actual.dtype == np.int16
            assert np.array_equal(actual, pcm) and -33 < level(actual / 32768.) < -12
            print(f"{name:18} {len(y)/SR:6.3f}s {level(y):6.2f} LUFS-M "
                  f"{20*np.log10(min(peak, .83)):6.2f} dBTP {hashlib.sha256(path.read_bytes()).hexdigest()[:12]}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=BANK)
    render(parser.parse_args().out)
