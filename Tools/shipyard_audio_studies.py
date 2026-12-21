"""Prepare A/B Estaleiro FPS WAVs from licensed, recorded source audio.

Run with Python that provides PyAV, NumPy and pyloudnorm:
    python -B Tools/shipyard_audio_studies.py

Output is stereo PCM at 48 kHz. In variants use short,
filtered reflections derived from the recorded shot. Out variants retain the
recorded open-air decay. Neither direction contains generated noise.
"""

from __future__ import annotations

import csv
import math
import wave
from pathlib import Path

import av
import numpy as np
import pyloudnorm as pyln


ROOT = Path(__file__).resolve().parents[1]
STUDY_ROOT = ROOT / "Assets/Weapons/Shipyard/Audio" / "StudiesFPS"
SOURCE_ROOT = STUDY_ROOT / "Sources"
PREPARED_ROOT = SOURCE_ROOT / "Prepared SFX Library"
OUTPUT_ROOT = STUDY_ROOT / "Exports"
RATE = 48_000
OUTPUT_PEAK_LIMIT = 0.94
LOCAL_MIX_GAIN = .38  # .76 cue, centre stereo compensation and the default master mix.
# Some of the quiet decays cross the absolute BS.1770 gate at playback level.
# Lift only the recorded early reflections, leaving the leading transient intact.
DECAY_DB = {
    ("A", "MK4A", "Out", 2): 1.0,
    ("B", "MK4A", "In", 1): .5,
    ("B", "MK4A", "In", 2): .5,
    ("B", "MK4A", "Out", 2): 1.5,
    ("B", "MK4A", "Out", 3): 2.0,
}

# Each recording is selected only as a timbral reference. These source classes
# do not assign an in-game weapon class to MK4A, R880, or any other model.
SHOT_RECORDINGS = {
    ("A", "MK4A"): (
        "Prepared SFX Library/AR-15/D_24P.wav",
        "Prepared SFX Library/AR-15/D_32P.wav",
        "Prepared SFX Library/Marlin 336/I_17P.wav",
    ),
    ("B", "MK4A"): (
        "Prepared SFX Library/AK-47/C_28P.wav",
        "Prepared SFX Library/PPSh/P_30P.wav",
        "Prepared SFX Library/Carl Gustav M45/G_31P.wav",
    ),
    ("A", "R880"): (
        "Prepared SFX Library/Model 12/K_17P.wav",
        "Prepared SFX Library/Model 12/K_22P.wav",
        "Prepared SFX Library/Mossberg/N_26P.wav",
    ),
    ("B", "R880"): (
        "Prepared SFX Library/Nova/O_17P.wav",
        "Prepared SFX Library/Nova/O_21P.wav",
        "Prepared SFX Library/CD/H_21P.wav",
    ),
}


def decode_stereo(path: Path) -> np.ndarray:
    container = av.open(str(path))
    stream = container.streams.audio[0]
    resampler = av.AudioResampler(format="fltp", layout="stereo", rate=RATE)
    frames = []
    for frame in container.decode(stream):
        frames.extend(resampler.resample(frame))
    frames.extend(resampler.resample(None))
    container.close()
    return np.concatenate([frame.to_ndarray() for frame in frames], axis=1).T.astype(np.float32)


def find_recording_onset(audio: np.ndarray) -> float:
    # DesertHawk to the actual global sample peak, not rough source-note timing.
    if not len(audio):
        raise RuntimeError("The recording contains no samples.")
    peak_frame = int(np.unravel_index(np.argmax(np.abs(audio)), audio.shape)[0])
    return peak_frame / RATE


def filtered_reflection(audio: np.ndarray, delay_seconds: float, gain: float) -> np.ndarray:
    delay = round(delay_seconds * RATE)
    reflected = np.zeros_like(audio)
    reflected[delay:] = audio[:-delay] if delay else audio
    # Each reflection loses high-frequency energy as sound reaches a surface.
    filtered = np.empty_like(reflected)
    previous = np.zeros(2, dtype=np.float32)
    coefficient = 0.43
    for index, sample in enumerate(reflected):
        previous += coefficient * (sample - previous)
        filtered[index] = previous
    return filtered * gain


def acoustic_context(audio: np.ndarray, context: str, event: str = "Shot") -> np.ndarray:
    if context == "Out":
        return audio
    result = audio.copy()
    if event == "Shot":
        reflections = ((0.047, 0.23), (0.091, 0.14), (0.158, 0.075), (0.241, 0.035))
    elif event == "Reload":
        reflections = ((0.035, 0.12), (0.070, 0.07), (0.105, 0.035))
    else:
        reflections = ((0.018, 0.12), (0.036, 0.07), (0.055, 0.035))
    for delay, gain in reflections:
        result += filtered_reflection(audio, delay, gain)
    return result


def write_wave(path: Path, audio: np.ndarray) -> tuple[float, float]:
    path.parent.mkdir(parents=True, exist_ok=True)
    clipped = np.clip(audio, -OUTPUT_PEAK_LIMIT, OUTPUT_PEAK_LIMIT)
    pcm = np.round(clipped * 32767).astype("<i2")
    with wave.open(str(path), "wb") as output:
        output.setnchannels(2)
        output.setsampwidth(2)
        output.setframerate(RATE)
        output.writeframes(pcm.tobytes())
    peak_dbfs = 20 * math.log10(max(float(np.max(np.abs(clipped))), 1e-8))
    rms_dbfs = 20 * math.log10(max(float(np.sqrt(np.mean(clipped.astype(np.float64) ** 2))), 1e-8))
    return peak_dbfs, rms_dbfs


def fade_out(audio: np.ndarray, seconds: float) -> np.ndarray:
    result = audio.copy()
    count = min(len(result), round(seconds * RATE))
    if count > 1:
        result[-count:] *= np.linspace(1.0, 0.0, count, dtype=np.float32)[:, None]
    return result


def normalized_limited(audio: np.ndarray, target_lufs: float, meter: pyln.Meter) -> tuple[np.ndarray, int]:
    """Match measured LUFS, using a smooth knee only when the peak requires it."""
    ceiling = 10 ** (-1.1 / 20)
    knee = 10 ** (-4.0 / 20)

    def apply(gain: float) -> tuple[np.ndarray, bool]:
        result = audio * gain
        peak = float(np.max(np.abs(result)))
        if peak <= ceiling:
            return result, False
        magnitude = np.abs(result)
        over = magnitude > knee
        limited = magnitude.copy()
        limited[over] = knee + (ceiling-knee) * np.tanh((magnitude[over]-knee)/(ceiling-knee))
        return np.sign(result) * limited, True

    gain = 10 ** ((target_lufs - meter.integrated_loudness(audio)) / 20)
    limited_any = False
    result = audio
    for _ in range(24):
        result, limited = apply(gain)
        limited_any |= limited
        measured = meter.integrated_loudness(result)
        error = target_lufs - measured
        if abs(error) <= 0.04:
            break
        gain *= 10 ** (error / 20)
    else:
        raise RuntimeError(f"Could not reach common LUFS target {target_lufs}: reached {measured}")
    return result, int(limited_any)


def gunshot_cues() -> list[dict[str, str]]:
    measurements = []
    meter = pyln.Meter(RATE)
    for (direction, model), recordings in SHOT_RECORDINGS.items():
        reference = decode_stereo(STUDY_ROOT.parent / f"{model}.wav")
        if len(reference) < round(1.25 * RATE):
            reference = np.pad(reference, ((0, round(1.25 * RATE) - len(reference)), (0, 0)))
        reference_lufs = meter.integrated_loudness(reference[:round(1.25 * RATE)])
        for index, relative_path in enumerate(recordings, start=1):
            source = PREPARED_ROOT / relative_path.removeprefix("Prepared SFX Library/")
            if not source.is_file():
                raise FileNotFoundError(source)
            recorded = decode_stereo(source)
            onset = find_recording_onset(recorded)
            start = max(0, round((onset - 0.035) * RATE))
            end = min(len(recorded), start + round(1.25 * RATE))
            dry = recorded[start:end]
            attack_sample = round((onset * RATE) - start)
            if len(dry) < round(1.25 * RATE):
                dry = np.pad(dry, ((0, round(1.25 * RATE) - len(dry)), (0, 0)))
            # Reject accidental second attacks in the selected take before processing.
            frame = RATE // 100
            levels = np.sqrt(np.mean(dry[:len(dry)//frame*frame].reshape(-1, frame, 2).astype(np.float64)**2, axis=(1, 2)))
            strongest = int(np.argmax(levels))
            other_attacks = [i for i, level in enumerate(levels) if i != strongest and abs(i-strongest) > 18 and level >= 0.30 * levels[strongest]]
            if other_attacks:
                raise RuntimeError(f"More than one attack in selected take: {relative_path}")
            dry = fade_out(dry, 0.075)
            for context in ("In", "Out"):
                rendered = acoustic_context(dry, context)
                rendered = fade_out(rendered, 0.075)
                source_peak = float(np.max(np.abs(recorded)))
                selected_attack_peak = float(np.max(np.abs(recorded[max(0, attack_sample + start):min(len(recorded), attack_sample + start + round(.10 * RATE))])))
                if selected_attack_peak < source_peak * .75:
                    raise RuntimeError(f"Selected onset does not contain the recording's main attack: {relative_path}")
                target_lufs = -23.5
                rendered, limited = normalized_limited(rendered, target_lufs, meter)
                name = f"Estaleiro_{direction}_{model}_{context}_Shot{index}"
                decay = DECAY_DB.get((direction, model, context, index), 0.)
                if decay:
                    seconds = np.arange(len(rendered)) / RATE
                    envelope = np.interp(seconds, [.055, .100, .350, .650], [0., decay, decay, 0.])
                    rendered *= 10 ** (envelope[:, None] / 20)
                post_gain = meter.integrated_loudness(rendered * LOCAL_MIX_GAIN)
                if abs(post_gain - (target_lufs + 20 * math.log10(LOCAL_MIX_GAIN))) > .2:
                    raise ValueError(f"{name}: check loudness at local mix level {post_gain:.2f}")
                peak_dbfs, rms_dbfs = write_wave(OUTPUT_ROOT / f"{name}.wav", rendered)
                measurements.append({
                    "asset": name,
                    "source": relative_path,
                    "source_onset_seconds": f"{onset:.3f}",
                    "source_global_peak_dbfs": f"{20 * math.log10(max(source_peak, 1e-8)):.2f}",
                    "selected_attack_peak_dbfs": f"{20 * math.log10(max(selected_attack_peak, 1e-8)):.2f}",
                    "room_reflections": "short filtered delays" if context == "In" else "none added",
                    "early_decay_gain_db": f"{decay:.1f}",
                    "expected_local_lufs": f"{post_gain:.2f}",
                    "reference_lufs_1p25s": f"{reference_lufs:.2f}",
                    "common_target_lufs_1p25s": f"{target_lufs:.2f}",
                    "soft_peak_limiter": str(bool(limited)).lower(),
                    "render_lufs_1p25s": f"{meter.integrated_loudness(rendered):.2f}",
                    "delta_lufs": f"{meter.integrated_loudness(rendered) - target_lufs:.2f}",
                    "reference_delta_lufs": f"{meter.integrated_loudness(rendered) - reference_lufs:.2f}",
                    "peak_dbfs": f"{peak_dbfs:.2f}",
                    "clip_rms_dbfs": f"{rms_dbfs:.2f}",
                })
    return measurements


def decode_foley(path: Path, event: str) -> np.ndarray:
    audio = decode_stereo(path)
    onset = find_recording_onset(audio)
    duration = 0.55 if event == "Reload" else 0.28
    start = max(0, round((onset - .015) * RATE))
    end = min(len(audio), start + round(duration * RATE))
    excerpt = audio[start:end]
    excerpt = np.pad(excerpt, ((0, max(0, round(duration * RATE) - len(excerpt))), (0, 0)))
    return fade_out(excerpt, min(0.035, duration / 5))


def foley_cues() -> list[dict[str, str]]:
    ratchet = {event: decode_foley(SOURCE_ROOT / "Tools_Ratchet.ogg", event) for event in ("Reload", "Equip")}
    buckle = {event: decode_foley(SOURCE_ROOT / "Buckling_on_seatbelt_clattering.ogg", event) for event in ("Reload", "Equip")}
    measurements = []
    sources = {"A": {"Reload": ratchet, "Equip": buckle},
               "B": {"Reload": buckle, "Equip": ratchet}}
    for direction, events in sources.items():
        for model in ("MK4A", "R880"):
            for context in ("In", "Out"):
                for event, source_by_event in events.items():
                    dry = source_by_event[event]
                    rendered = acoustic_context(dry, context, event)
                    meter = pyln.Meter(RATE)
                    target_lufs = -26.0 if event == "Reload" else -29.0
                    meter_window = round(0.55 * RATE)
                    loudness_audio = rendered if len(rendered) >= meter_window else np.pad(rendered, ((0, meter_window-len(rendered)), (0, 0)))
                    clip_lufs = meter.integrated_loudness(loudness_audio)
                    gain = 10 ** ((target_lufs - clip_lufs) / 20)
                    gain = min(gain, OUTPUT_PEAK_LIMIT / max(float(np.max(np.abs(rendered))), 1e-8))
                    rendered *= gain
                    name = f"Estaleiro_{direction}_{model}_{context}_{event}"
                    peak_dbfs, rms_dbfs = write_wave(OUTPUT_ROOT / f"{name}.wav", rendered)
                    measurements.append({
                        "asset": name,
                        "source": "Tools_Ratchet.ogg" if source_by_event is ratchet else "Buckling_on_seatbelt_clattering.ogg",
                        "source_onset_seconds": "selected excerpt",
                        "room_reflections": "short filtered delays" if context == "In" else "none added",
                        "target_lufs": f"{target_lufs:.2f}",
                        "render_lufs_0p55s_meter_window": f"{meter.integrated_loudness(rendered if len(rendered) >= round(.55 * RATE) else np.pad(rendered, ((0, round(.55 * RATE)-len(rendered)), (0, 0)))):.2f}",
                        "peak_dbfs": f"{peak_dbfs:.2f}",
                        "clip_rms_dbfs": f"{rms_dbfs:.2f}",
                    })
    return measurements


def write_manifest(rows: list[dict[str, str]]) -> None:
    manifest = STUDY_ROOT / "measurement.csv"
    with manifest.open("w", newline="", encoding="utf-8") as output:
        writer = csv.DictWriter(output, fieldnames=list(dict.fromkeys(key for row in rows for key in row)))
        writer.writeheader()
        writer.writerows(rows)


def main() -> None:
    OUTPUT_ROOT.mkdir(parents=True, exist_ok=True)
    measurements = gunshot_cues() + foley_cues()
    write_manifest(measurements)
    if len(measurements) != 40:
        raise RuntimeError(f"Expected 40 WAVs, generated {len(measurements)}")
    print(f"ESTALEIRO_STUDIES_OK count={len(measurements)} output={OUTPUT_ROOT}")


if __name__ == "__main__":
    main()
