"""FUGA's recorded-object foley for the seven Lambda reload animations."""

from dataclasses import dataclass
from functools import lru_cache
import math
from pathlib import Path

import numpy as np
from scipy import signal
from scipy.io import wavfile


RATE = 48_000
FOLEY = Path(__file__).with_name("Foley")
STYLES = ("direto", "cinema", "arcade", "pop", "neon")


@dataclass(frozen=True)
class Gesture:
    source: str
    pitch: float
    length: float
    gain: float


@dataclass(frozen=True)
class Model:
    name: str
    accents: tuple[float, ...]
    contacts: tuple[Gesture, ...]
    detail: Gesture
    weight: float
    brightness: float
    resonance: float


MODELS = (
    Model("Vaga", (.23, .71),
          (Gesture("mechanical1", .93, .123, .66), Gesture("lightclunk2", .94, .102, .83)),
          Gesture("rattle1", .98, .086, .24), 1.0, .94, 151),
    Model("Brasa", (.23, .71),
          (Gesture("typewriter", 1.17, .055, .60), Gesture("squeakyclick1", 1.11, .073, .79)),
          Gesture("clink2", 1.13, .071, .27), .68, 1.20, 214),
    Model("Salina", (.33, .66),
          (Gesture("thud3", .89, .106, .59), Gesture("mechanical2", .90, .120, .82)),
          Gesture("squeakyclick2", .91, .088, .24), 1.18, .77, 134),
    Model("Falésia", (.23, .71, .80, .93),
          (Gesture("squeakyclick2", .81, .120, .60), Gesture("lightclunk1", .84, .106, .78),
           Gesture("mechanical1", .78, .090, .39), Gesture("clink3", .85, .109, .50)),
          Gesture("clink2", .76, .105, .29), 1.03, .86, 164),
    Model("Duna", (.23, .71),
          (Gesture("lightclunk1", 1.05, .096, .63), Gesture("clink3", 1.06, .105, .74)),
          Gesture("typewriter", .91, .061, .29), .85, 1.03, 182),
    Model("Norte", (.23, .71),
          (Gesture("rattle1", 1.31, .128, .59), Gesture("clank1", 1.23, .101, .84)),
          Gesture("mechanical2", 1.25, .079, .32), .95, 1.13, 238),
    Model("Basalto", (.33, .66),
          (Gesture("clank1", .68, .132, .69), Gesture("thud2", .70, .149, .89)),
          Gesture("rattle1", .69, .109, .27), 1.41, .70, 108),
)


def _samples(seconds):
    return round(seconds * RATE)


def _filter(audio, kind, cutoff):
    return signal.sosfilt(signal.butter(2, cutoff, btype=kind, fs=RATE, output="sos"), audio)


def _unit_peak(audio):
    return audio / max(1e-8, float(np.max(np.abs(audio))))


def _fade(audio, attack, release):
    for amount, start in ((attack, True), (release, False)):
        count = min(len(audio), _samples(amount))
        if count:
            ramp = np.sin(np.linspace(0, np.pi / 2, count)) ** 2
            if start:
                audio[:count] *= ramp
            else:
                audio[-count:] *= ramp[::-1]
    return audio


@lru_cache(maxsize=None)
def _source(name):
    rate, pcm = wavfile.read(FOLEY / f"{name}.wav")
    divisor = np.iinfo(pcm.dtype).min
    audio = pcm.astype(np.float64) / abs(divisor)
    if audio.ndim == 2:
        audio = audio.mean(axis=1)
    common = math.gcd(rate, RATE)
    return _filter(signal.resample_poly(audio, RATE // common, rate // common), "highpass", 85)


def _sample(gesture, speed, brightness):
    audio = _source(gesture.source)
    focus = np.argmax(np.abs(audio))
    lead = min(focus, _samples(.011 * speed))
    cursor = focus - lead + np.arange(_samples(gesture.length)) * speed
    audio = np.interp(cursor, np.arange(len(audio)), audio, right=0)
    audio = _filter(audio, "lowpass", min(12_800, 7000 * brightness))
    audio = _fade(audio, .002, .025)
    window = np.ones(_samples(.004))
    energy = np.convolve(audio ** 2, window, mode="same")
    return _unit_peak(audio), np.argmax(energy) / RATE


def _add(target, audio, at, gain):
    start = _samples(at)
    source_start = max(0, -start)
    start = max(start, 0)
    count = min(len(audio) - source_start, len(target) - start)
    if count > 0:
        target[start:start + count] += audio[source_start:source_start + count] * gain


def _texture(target, source, start, span, brightness, strength, rng):
    audio = _source(source)
    count = max(3, _samples(span))
    speed = rng.uniform(.72, 1.26)
    offset = rng.integers(0, max(1, len(audio) - round(count * speed)))
    cursor = offset + np.arange(count) * speed
    texture = np.interp(cursor, np.arange(len(audio)), audio, right=0)
    texture = _filter(texture, "bandpass", (190, 3100 * brightness))
    move = np.linspace(0, np.pi, count)
    texture *= np.sin(move) ** 1.45 * (.7 + .3 * np.cos(move * 2.8 + rng.random()))
    _add(target, _unit_peak(texture), start, strength)


def _body(frequency, length, decay, sweep, ratios, rng):
    time = np.arange(_samples(length)) / RATE
    pitch = frequency * (1 + sweep * np.exp(-time / .029))
    phase = 2 * np.pi * np.cumsum(pitch) / RATE
    audio = np.zeros_like(time)
    for partial, ratio in enumerate(ratios):
        damping = decay / (1 + .26 * partial)
        audio += np.sin(phase * ratio + rng.uniform(-.35, .35)) * np.exp(-time / damping) / (1 + partial)
    return _unit_peak(_fade(audio, .006, .023))


def _accent(target, detail, start, style, model, number, rng):
    frequency = model.resonance * (1 + .08 * number)
    weight = model.weight
    if style == "direto":
        body = _body(frequency, .065, .012, .04, (1, 2.61), rng)
        _add(target, body, start + .002, .076 * weight)
    elif style == "cinema":
        body = _body(frequency * .55, .180, .052, .33, (1, 1.58, 2.84), rng)
        _add(target, body, start - .007, (.27 + .06 * number) * weight)
        shadow, lead = _sample(detail, detail.pitch * .64, .54)
        _add(target, shadow, start + .021 - lead, .10 * weight)
    elif style == "arcade":
        body = _body(frequency * .84, .115, .022, .80, (1, 1.82, 2.73), rng)
        _add(target, body, start, .32 * weight)
        snap, lead = _sample(detail, detail.pitch * 1.21, 1.38)
        _add(target, snap, start + (.034 if number % 2 else .027) - lead, .18)
    elif style == "pop":
        bend = _body(frequency * (1.72 + .26 * number), .133, .036, -.52, (1, 1.57, 2.18), rng)
        spring = _body(frequency * (2.10 + .28 * number), .095, .023, .28, (1, 1.47, 2.66), rng)
        _add(target, bend, start - .004, .39)
        _add(target, spring, start + .062, .20)
    elif style == "neon":
        flux = _body(frequency * .72, .198, .060, .62, (1, 1.498, 2.007, 2.498), rng)
        flux = np.tanh(flux * 1.8) * (1 + .26 * np.sin(np.linspace(0, 6 * np.pi, len(flux))))
        glint = _body(frequency * 2.08, .119, .038, -.41, (1, 1.996, 3.03), rng)
        _add(target, flux, start - .013, .34)
        _add(target, glint, start + .034, .16)


def _room(audio):
    # Dense, frequency-dependent reflections with no long separate echo.
    rng = np.random.default_rng(815)
    time = np.arange(_samples(.114)) / RATE
    impulse = _filter(rng.standard_normal(len(time)), "bandpass", (175, 3200))
    impulse *= np.exp(-time / .034) * np.minimum(1, time / .013)
    for delay, level in ((.013, .70), (.027, -.51), (.039, .37), (.063, .26)):
        impulse[_samples(delay)] += level
    impulse /= np.linalg.norm(impulse)
    return audio + .33 * signal.fftconvolve(audio, impulse)[:len(audio)]


def render(model: int, style: str, take: int, seconds: float) -> np.ndarray:
    """Return one deterministic 48 kHz mono animation cue with a 140 ms tail."""
    if not 0 <= model < len(MODELS):
        raise ValueError(f"Unknown reload model {model}")
    if style not in STYLES:
        raise ValueError(f"Unknown reload style {style!r}")
    if take not in (0, 1):
        raise ValueError(f"Unknown reload take {take}")
    if not math.isfinite(seconds) or seconds <= 0:
        raise ValueError("The cycle must have a positive, finite duration")

    profile = MODELS[model]
    rng = np.random.default_rng(4081 + model * 319 + take * 47)
    track = np.zeros(_samples(seconds + .14))
    speed, brightness, presence = {
        "direto": (1.00, 1.00, 1.00),
        "cinema": (.79, .76, .89),
        "arcade": (1.11, 1.25, .80),
        "pop": (1.20, .87, .60),
        "neon": (.95, 1.08, .61),
    }[style]
    brightness *= profile.brightness
    speed *= rng.uniform(.945, 1.055)
    cloth = .065 * (1 if style in ("direto", "cinema") else .73)
    _texture(track, "cloth", seconds * .04, min(.161, seconds * .17), brightness, cloth, rng)
    drag = "zipper-1" if profile.name in ("Salina", "Norte") else "cloth"
    _texture(track, drag, seconds * .43, min(.196, seconds * .21), brightness, cloth * 1.15, rng)
    _texture(track, "cloth", seconds * .79, min(.150, seconds * .17), brightness, cloth * .76, rng)

    for number, (mark, gesture) in enumerate(zip(profile.accents, profile.contacts)):
        start = seconds * mark
        detail, lead = _sample(profile.detail, speed * profile.detail.pitch, brightness)
        approach = min(seconds * (.041 + .011 * (model % 3)), .063)
        _add(track, detail, start - lead - approach, presence * profile.detail.gain * .78)
        contact, lead = _sample(gesture, speed * gesture.pitch, brightness)
        variation = rng.uniform(.94, 1.06)
        _add(track, contact, start - lead, variation * gesture.gain * presence)
        _accent(track, profile.detail, start, style, profile, number, rng)

    if model not in (2, 6):
        # A quieter secondary contact below the frame, between the two main accents.
        for delay, gain in ((0., .14), (.034, .068), (.079, .032)):
            bounce, lead = _sample(Gesture("clink2", .81, .085, .2), speed*(.83+2.7*delay), brightness)
            _add(track, bounce, seconds * .515 + delay - lead, gain * presence)
    if style == "cinema":
        track = _room(track)
    elif style == "arcade":
        track = np.tanh(track * 1.38) / 1.19
    track = _filter(track, "highpass", 39)
    return _fade(np.tanh(track * 1.1), .004, .025).astype(np.float32)
