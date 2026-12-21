"""Check the Lambda preview bank, reference, reloads and audible contact layers."""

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
sys.path.insert(0, str(ROOT))
from Assets.Weapons.Shipyard.Audio.Lambda import studio
sys.path.insert(0, str(ROOT / "Tools"))
import echoes_audio as ecos


STYLES = ("direto", "cinema", "arcade", "pop", "neon")
REFERENCE = "anterior"
CONTACTS = tuple(ecos.SURFACES)
HANDLING = tuple(f"{action}{i}" for i in range(len(ecos.MODELS)) for action in ("shot", "reload"))
KEYS = {f"{name}_{take}" for name in HANDLING + CONTACTS for take in (0, 1)}
IMPACT_START = ecos.clock(.056)
IMPACT_WINDOW = ecos.clock(.070)
BAND_EDGES = (0, 125, 250, 500, 1000, 2000, 4000, 8000, 16000, 24001)


def read_bank(folder):
    source = (folder / "bank.js").read_text(encoding="utf-8-sig").strip()
    prefix = "const BANK="
    assert source.startswith(prefix) and source.endswith(";"), folder
    return json.loads(source[len(prefix):-1])


def rms(samples):
    return float(np.sqrt(np.mean(samples ** 2)))


def read_clip(entry, label):
    encoded, declared_rms = entry
    with wave.open(io.BytesIO(base64.b64decode(encoded, validate=True)), "rb") as wav:
        assert wav.getparams()[:3] == (1, 2, ecos.RATE), (label, wav.getparams())
        frames = wav.readframes(wav.getnframes())
        assert len(frames) == wav.getnframes() * 2, (label, "truncated PCM")
    pcm = np.frombuffer(frames, dtype="<i2")
    assert len(pcm) and pcm.min() > -32768 and pcm.max() < 32767, (label, "PCM clipping or empty clip")
    samples = pcm.astype(np.float64) / 32768
    measured = rms(samples)
    assert np.isclose(measured, declared_rms, atol=1e-8, rtol=0), (label, measured, declared_rms)
    assert .006 <= measured <= .40, (label, "RMS outside useful range", measured)
    assert np.max(np.abs(samples)) >= .045, (label, "peak too low")
    return samples


def shape_distance(first, second):
    # Unit-energy waves distinguish a genuine alternate from a gain change.
    length = max(len(first), len(second))
    left = np.pad(first, (0, length - len(first))) / np.sqrt(np.sum(first ** 2))
    right = np.pad(second, (0, length - len(second))) / np.sqrt(np.sum(second ** 2))
    return float(np.sqrt(np.sum((left - right) ** 2)))


def fingerprint(samples):
    # Energy fractions retain response shape and timbre while ignoring gain and phase.
    attack_size = ecos.clock(.065)
    onset = int(np.argmax(np.abs(samples) > .02 * np.max(np.abs(samples))))
    first = samples[onset:onset + attack_size]
    attack = np.pad(first, (0, attack_size - len(first)))
    spectrum = np.abs(np.fft.rfft(attack * np.hanning(attack_size))) ** 2
    frequencies = np.fft.rfftfreq(attack_size, 1 / ecos.RATE)
    bands = np.histogram(frequencies, BAND_EDGES, weights=spectrum)[0].clip(0)
    envelope = np.array([np.sum(block ** 2) for block in np.array_split(samples, 18)])
    return np.concatenate((np.sqrt(bands / bands.sum()), np.sqrt(envelope / envelope.sum())))


def feature_distance(first, second):
    return float(np.linalg.norm(first - second))


def verify_discrimination(decoded):
    features = {
        style: {key: fingerprint(samples) for key, samples in decoded[style].items()}
        for style in STYLES
    }
    distinct_materials = []
    distinct_styles = []
    for style in STYLES:
        distances = [
            feature_distance(features[style][f"{left}_{take}"], features[style][f"{right}_{take}"])
            for left, right in itertools.combinations(CONTACTS, 2)
            for take in (0, 1)
        ]
        median = float(np.median(distances))
        assert median > .07, (style, "contact fingerprints collapse", median)
        distinct_materials.append(median)

    for left, right in itertools.combinations(STYLES, 2):
        distances = [feature_distance(features[left][key], features[right][key]) for key in KEYS]
        median = float(np.median(distances))
        assert median > .035, (left, right, "style fingerprints collapse", median)
        distinct_styles.append(median)
    return min(distinct_materials), min(distinct_styles)


def mix_clip(shot, impact, shot_gain=1.0, impact_gain=1.0):
    # Same offset, gain and peak ceiling as the preview's renderAudio.
    combined = np.zeros(max(len(shot), IMPACT_START + len(impact)))
    combined[:len(shot)] = shot * shot_gain
    combined[IMPACT_START:IMPACT_START + len(impact)] += impact * impact_gain
    ceiling_gain = min(1.0, .98 / np.max(np.abs(combined)))
    return combined * ceiling_gain, ceiling_gain


def verify_combined(decoded, levels):
    weakest = np.inf
    least_relative = np.inf
    floor = {key: min(values[key] for values in levels.values()) for key in KEYS}
    for style, clips in decoded.items():
        for model, material, take, match in itertools.product(
            range(len(ecos.MODELS)), CONTACTS, (0, 1), (False, True)
        ):
            shot_key, impact_key = f"shot{model}_{take}", f"{material}_{take}"
            shot, impact = clips[shot_key], clips[impact_key]
            shot_gain = floor[shot_key] / levels[style][shot_key] if match else 1.0
            impact_gain = floor[impact_key] / levels[style][impact_key] if match else 1.0
            combined, ceiling_gain = mix_clip(shot, impact, shot_gain, impact_gain)
            dry = np.pad(shot, (0, len(combined) - len(shot))) * (shot_gain * ceiling_gain)
            change = combined - dry
            assert np.max(np.abs(combined)) <= .980001, (style, shot_key, impact_key, "combined clipping")
            assert np.allclose(change[:IMPACT_START], 0, atol=1e-12, rtol=0), (style, impact_key)
            early = slice(IMPACT_START, IMPACT_START + IMPACT_WINDOW)
            impact_rms = rms(change[early])
            ratio = impact_rms / max(rms(dry[early]), .006)
            assert impact_rms >= .006 and ratio >= .10, (
                style, shot_key, impact_key, match, "weak 56 ms contact", impact_rms, ratio
            )
            weakest = min(weakest, impact_rms)
            least_relative = min(least_relative, ratio)
    return weakest, least_relative


def verify(bank, reference):
    assert set(bank) == set(STYLES) | {REFERENCE}, ("unexpected mixes", set(bank))
    assert set(reference) == KEYS, ("unexpected Ecos 07 Direto keys", set(reference) ^ KEYS)
    decoded = {}
    levels = {}
    profiles = ecos.reload_profiles()
    for style, entries in bank.items():
        assert set(entries) == KEYS, (style, "unexpected keys", set(entries) ^ KEYS)
        clips = decoded[style] = {key: read_clip(entry, (style, key)) for key, entry in entries.items()}
        levels[style] = {key: entry[1] for key, entry in entries.items()}
        if style == REFERENCE:
            for key, entry in entries.items():
                assert entry == reference[key], (key, "Anterior differs from Ecos 07 Direto")
        else:
            for key in HANDLING + CONTACTS:
                variation = shape_distance(clips[f"{key}_0"], clips[f"{key}_1"])
                assert variation > .025, (style, key, "indistinguishable takes", variation)

        for model, (_, duration) in enumerate(profiles):
            minimum, maximum = ecos.clock(duration), ecos.clock(duration + .14)
            for take in (0, 1):
                key = f"reload{model}_{take}"
                assert minimum - 1 <= len(clips[key]) <= maximum + 1, (
                    style, key, len(clips[key]) / ecos.RATE, duration
                )

    material_distance, style_distance = verify_discrimination(decoded)
    impact_rms, impact_ratio = verify_combined(decoded, levels)
    print("Lambda: 252 WAVs, seis misturas, dois takes e 84 durações de recarga confirmados.")
    print("Anterior coincide com as 42 entradas de Direto do Ecos 07.")
    print(f"Distância mediana mínima entre contactos {material_distance:.3f}, entre estilos {style_distance:.3f}.")
    print(f"Impacto aos 56 ms: RMS mínimo {20*np.log10(impact_rms):.1f} dBFS, "
          f"{20*np.log10(impact_ratio):.1f} dB face ao disparo na mesma janela.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bank", type=Path, help="pasta do bank.js")
    folder = parser.parse_args().bank
    old = ecos.render()
    new = read_bank(folder) if folder else studio.render()
    verify(new, old["direto"])
    # Compare raw PCM rather than file names or metadata.
    def raw(banks):
        return [base64.b64decode(value[0])[44:] for name, items in banks.items()
                if name != REFERENCE for value in items.values()]
    stems = raw(new)
    assert len(set(stems)) == len(stems) == 210
    assert set(stems).isdisjoint(raw(old)), "O mesmo áudio aparece no banco antigo."
    print("210 sons distintos, sem PCM repetido de Ecos 07.")
