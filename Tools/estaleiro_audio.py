"""Render seven original game cues for Shadyport's Estaleiro collection."""

import argparse
import math
import random
import struct
import wave
from dataclasses import dataclass
from pathlib import Path

RATE = 48_000
SOURCE = Path(__file__).resolve().parents[1] / "Assets/Armas/Estaleiro/Audio"


@dataclass(frozen=True)
class Cue:
    duration: float
    body_hz: float
    body_ms: float
    body_gain: float
    colour_hz: float
    grain_ms: float
    grain_gain: float
    tick_ms: float
    tick_hz: float
    tick_gain: float
    room: float
    peak_db: float


CUES = {
    # Broad, balanced thump with a dry tail.
    "Vaga": Cue(.296, 135, 23, .95, 3350, 15, .95, 41, 1010, .23, .19, -4.4),
    # Bright snap and a short, warm knock.
    "Brasa": Cue(.222, 220, 12, .62, 5200, 8, 1.15, 23, 1450, .31, .12, -6.0),
    # Soft air around a front-heavy, hollow thud.
    "Salina": Cue(.335, 155, 21, .85, 2350, 25, .92, 48, 710, .19, .23, -4.8),
    # A weighted attack with a single tail accent.
    "Falesia": Cue(.480, 92, 32, 1.15, 4100, 12, 1.0, 93, 495, .26, .35, -3.2),
    # Low, textured body with audible movement in the tail.
    "Duna": Cue(.378, 106, 29, 1.04, 2950, 24, 1.13, 54, 645, .33, .28, -3.9),
    # Thin, fast attack and a close rattle.
    "Norte": Cue(.248, 188, 16, .73, 4400, 11, 1.17, 33, 1340, .32, .15, -5.3),
    # Dense low attack followed by a warm, textured decay.
    "Basalto": Cue(.421, 76, 35, 1.2, 1850, 26, 1.2, 67, 375, .38, .34, -3.4),
}


def coefficient(hz):
    return 1 - math.exp(-math.tau * hz / RATE)


def material_modes(freq, decay):
    """Partial frequencies and exponentially damped resonances."""
    for ratio, gain, damping, phase in (
        (1.0, .63, 1.0, .21),
        (1.46, .26, 1.4, 1.52),
        (2.31, .13, 1.9, -.6),
        (3.15, .07, 2.8, .38),
    ):
        yield (math.tau * freq * ratio, gain, damping / decay, phase)


def material_response(t, modes):
    return sum(
        gain * math.exp(-t * decay) * math.sin(speed * t + phase)
        for speed, gain, decay, phase in modes
    )


def render(name, cue):
    rng = random.Random("fuga-estaleiro-" + name)
    count = round(cue.duration * RATE)
    dry = []
    air, bass, sub, snap, room, dc = (0.0,) * 6
    air_co = coefficient(cue.colour_hz)
    bass_co = coefficient(415)
    sub_co = coefficient(47)
    snap_co = coefficient(8900)
    room_co = coefficient(530)
    dc_co = coefficient(26)
    body_modes = tuple(material_modes(cue.body_hz, cue.body_ms * .001))
    tick_modes = tuple(material_modes(cue.tick_hz, .006))
    tick_time = cue.tick_ms * .001
    # Slightly irregular, diffuse reflections. The game supplies spatial audio.
    reflections = tuple(
        (round((.037 + i * .013 + rng.uniform(-.003, .003)) * RATE),
         cue.room * (.59 ** i) * (-1 if i % 3 == 2 else 1))
        for i in range(5)
    )
    samples = []
    for i in range(count):
        t = i / RATE
        noise = rng.uniform(-1, 1)
        air += air_co * (noise - air)
        bass += bass_co * (noise - bass)
        sub += sub_co * (bass - sub)
        snap += snap_co * (noise - snap)
        room += room_co * (noise - room)
        body = cue.body_gain * (
            material_response(t, body_modes)
            + 1.75 * (bass - sub) * math.exp(-t * 750 / cue.body_ms)
        )
        crack = .54 * (snap - air) * math.exp(-t * 470)
        grain = cue.grain_gain * (air - bass) * math.exp(-t * 1000 / cue.grain_ms)
        grain *= 1 + .21 * math.sin(math.tau * 67 * t + .6)
        tick = 0.0
        for delay, weight in ((0.0, 1.0), (.012, .36)):
            u = t - tick_time - delay
            if u >= 0:
                tick += weight * min(1.0, 1050 * u) * (
                    material_response(u, tick_modes) + (air - bass) * math.exp(-u * 180)
                )
        onset = min(1.0, t * 2250)
        signal = onset * (body + crack + grain) + cue.tick_gain * tick
        dry.append(math.tanh(1.38 * signal))
        space = sum(dry[i - delay] * weight for delay, weight in reflections if i >= delay)
        diffuse = cue.room * 1.4 * room * (1 - math.exp(-t * 38)) * math.exp(-t * 18)
        value = dry[-1] + space + diffuse
        dc += dc_co * (value - dc)
        samples.append((value - dc) * min(1.0, (count - 1 - i) / (.018 * RATE)))

    scale = ((10 ** (cue.peak_db / 20)) * 32767) / max(map(abs, samples))
    return struct.pack(f"<{count}h", *(round(sample * scale) for sample in samples))


def generate(destination):
    destination.mkdir(parents=True, exist_ok=True)
    for name, cue in CUES.items():
        path = destination / f"{name}.wav"
        with wave.open(str(path), "wb") as file:
            file.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
            file.writeframes(render(name, cue))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=SOURCE, help="directory for the WAV cues")
    generate(parser.parse_args().out)


if __name__ == "__main__":
    main()
