"""Verify Ecos 07 preview WAVs, alternate takes and reload timing."""
import argparse
import base64
import io
import itertools
import json
from pathlib import Path
import sys
import wave

import numpy as np


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Tools"))
import ecos_audio as audio


def read_entry(entry):
    encoded, rms = entry
    with wave.open(io.BytesIO(base64.b64decode(encoded, validate=True)), "rb") as wav:
        assert wav.getparams()[:3] == (1, 2, audio.RATE)
        pcm = np.frombuffer(wav.readframes(wav.getnframes()), dtype="<i2").astype(float) / 32768
    assert np.isclose(np.sqrt(np.mean(pcm**2)), rms, atol=1e-8, rtol=0)
    assert .012 < rms < .26, rms
    assert .05 < np.max(np.abs(pcm)) < .80
    return pcm


def difference(a, b):
    # Compare shapes at the same energy, including the duration of their tails.
    length = max(len(a), len(b))
    left = np.pad(a, (0, length - len(a))) / np.linalg.norm(a)
    right = np.pad(b, (0, length - len(b))) / np.linalg.norm(b)
    return np.sqrt(np.sum((left - right)**2))


def verify(bank):
    models = range(len(audio.MODELS))
    handling = {f"{action}{i}" for i in models for action in ("shot", "reload")}
    primary = handling | audio.SURFACES.keys()
    reference = handling | audio.LEGACY_CONTACTS.keys()
    assert set(bank) == set(audio.MIXES) | {"anterior"}
    decoded = {}
    for name, entries in bank.items():
        required = primary if name != "anterior" else reference
        assert set(entries) == {f"{key}_{take}" for key in required for take in (0, 1)}
        cues = decoded[name] = {key: read_entry(value) for key, value in entries.items()}
        for key in required:
            variation = difference(cues[f"{key}_0"], cues[f"{key}_1"])
            if name == "anterior":
                assert variation == 0, key
            else:
                assert variation > .025, (name, key, variation)
        if name == "anterior":
            continue
        shot_peak = max(np.max(np.abs(cues[f"shot{i}_{v}"])) for i in models for v in (0, 1))
        contact_peak = max(np.max(np.abs(cues[f"{key}_{v}"])) for key in audio.SURFACES for v in (0, 1))
        assert shot_peak + contact_peak < 1

    for a, b in itertools.combinations(audio.MIXES, 2):
        for key in primary:
            variation = difference(decoded[a][f"{key}_0"], decoded[b][f"{key}_0"])
            assert variation > .025, (a, b, key, variation)

    for name in audio.MIXES:
        cues = decoded[name]
        for i, (step, duration) in enumerate(audio.reload_profiles()):
            first, second = (.33, .66) if step else (.23, .71)
            for variant in (0, 1):
                reload = cues[f"reload{i}_{variant}"]
                a, b = [audio.clock(phase * duration) for phase in (first, second)]
                assert len(reload) == audio.clock(duration)
                assert np.count_nonzero(reload[:a]) == 0
                for mark in (a, b):
                    energy = np.sqrt(np.mean(reload[mark:mark + audio.clock(.065)]**2))
                    assert energy > .025, (name, i, variant, mark, energy)

    for i, model in enumerate(audio.MODELS):
        original = audio.read_wav(audio.AUDIO / "Estaleiro" / f"{model}.wav")
        assert np.array_equal(decoded["anterior"][f"shot{i}_0"], original), model
    print("Ecos 07: 246 WAVs. Chaves, RMS, picos, alternativas, referência e 70 ciclos de recarga confirmados.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bank", type=Path)
    folder = parser.parse_args().bank
    if folder:
        source = (folder / "banco.js").read_text(encoding="utf-8").strip()
        assert source.startswith("const BANK=") and source.endswith(";")
        bank = json.loads(source[len("const BANK="):-1])
        assert (folder / "creditos.txt").read_text(encoding="utf-8") == audio.CREDITS
    else:
        bank = audio.render()
    verify(bank)
