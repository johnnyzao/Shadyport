"""Render Polpa's recorded reload foley for the seven Doca 07 models."""

import argparse
from pathlib import Path
import sys

import numpy as np
from scipy.io import wavfile

ROOT = Path(__file__).resolve().parents[5]
sys.path.insert(0, str(ROOT))
from Assets.Armas.Estaleiro.Audio.Lambda import foley, rutura
from Tools.ecos_audio import reload_profiles


# Keep the mechanical accents from the animation cues. Each model gets a
# different recording beneath the metal, with enough top end for the latch.
POLPA = (
    ("polpa", .18),
    ("salpico", .11),
    ("esmagado", .23),
    ("lascas", .14),
    ("compressao", .15),
    ("rasgo", .15),
    ("pancada", .24),
)
EMPTY_RELEASE = {
    2: foley.Gesture("squeakyclick2", .84, .077, .37),
    6: foley.Gesture("mechanical2", .76, .104, .39),
}
TAIL_SECONDS = .14


def render(model: int, seconds: float, empty: bool = False) -> np.ndarray:
    profile = foley.MODELS[model]
    rng = np.random.default_rng(1284 + model)
    audio = np.zeros(round((seconds + TAIL_SECONDS) * foley.RATE))
    brightness = .86 * profile.brightness
    source, mass = POLPA[model]

    foley._texture(audio, "cloth", .026, min(.138, seconds * .21), brightness, .055, rng)
    foley._texture(audio, "cloth", .44 * seconds, min(.162, seconds * .22), brightness, .076, rng)
    foley._texture(audio, "cloth", .78 * seconds, min(.138, seconds * .18), brightness, .044, rng)
    if empty:
        release = EMPTY_RELEASE[model]
        clip, lead = foley._sample(release, release.pitch, brightness)
        foley._add(audio, clip, .098 * seconds - lead, release.gain)

    for number, (mark, gesture) in enumerate(zip(profile.accents, profile.contacts)):
        at = mark * seconds
        detail = profile.detail
        clip, lead = foley._sample(detail, detail.pitch, brightness)
        foley._add(audio, clip, at - lead - min(.048, .058 * seconds), .59 * detail.gain)

        clip, lead = foley._sample(gesture, gesture.pitch, brightness)
        foley._add(audio, clip, at - lead, gesture.gain)

        # A short, damped layer from the Impactos 02 recordings gives the
        # handling its weight. The actual recorded latch stays in front.
        weight = rutura.layer(source, 1 + .055 * number, 4, 111, 130, 1850, 57)
        foley._add(audio, weight, at + .005, mass * (1 if number == 1 else .66))

    audio = foley._fade(foley._filter(audio, "highpass", 48), .004, .024)
    peak = np.max(np.abs(audio))
    return np.round(audio * (.62 * 32767 / peak)).astype(np.int16)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True)
    out = parser.parse_args().out
    out.mkdir(parents=True, exist_ok=True)
    for model, (step, seconds) in enumerate(reload_profiles()):
        wavfile.write(out / f"Polpa_reload{model}.wav", foley.RATE, render(model, seconds))
        if step:
            wavfile.write(out / f"Polpa_reload{model}_empty.wav", foley.RATE, render(model, seconds, empty=True))


if __name__ == "__main__":
    main()
