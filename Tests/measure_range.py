"""Check the UE master captures from Gallery.ps1 -Range -WithAudio.

Run with one capture directory. Requires NumPy and pyloudnorm, as does the
audio preparation tool. Technical regression only, no artistic scoring.
"""
import argparse
import csv
import math
from pathlib import Path
import wave

import numpy as np
import pyloudnorm as pyln


def read_mix(path):
    with wave.open(str(path), "rb") as stream:
        if stream.getsampwidth() != 2 or stream.getnchannels() != 2:
            raise ValueError(f"{path}: expected a stereo PCM16 Unreal capture")
        hz = stream.getframerate()
        samples = np.frombuffer(stream.readframes(stream.getnframes()), "<i2")
        return hz, samples.reshape(-1, 2).astype(float) / 32768


def measure(path):
    hz, samples = read_mix(path)
    peak = np.max(abs(samples))
    if len(samples) < 4.5 * hz or not 0.001 < peak < 0.999:
        raise ValueError(f"{path}: incomplete, silent or clipped recording")
    # L follows the equip cue at 0.85 s. Align the first BS.1770 block to the
    # dominant transient, allowing for the mixer buffer and the render tick.
    search = abs(samples[round(.55 * hz):round(1.25 * hz)]).max(axis=1)
    onset = int(search.argmax()) + round(.55 * hz)
    start = onset - round(.035 * hz)
    action = samples[start:start + round(1.25 * hz)]
    meter = pyln.Meter(hz)
    isolated = meter.integrated_loudness(action)
    total = meter.integrated_loudness(samples)
    if not math.isfinite(isolated) or not math.isfinite(total):
        raise ValueError(f"{path}: missing action")
    return [path.name, round(onset / hz, 3), round(float(isolated), 2), round(float(total), 2),
            round(20 * math.log10(peak), 2)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    folder = parser.parse_args().folder
    rows = []
    issues = []
    for model in ("Vaga", "Salina"):
        for room in ("In", "Out"):
            takes = [measure(folder / f"{model}-{name}-{room}.wav") for name in ("Ref", "A", "B")]
            rows.extend(takes)
            levels = [row[2] for row in takes]
            print(model, room, "isolated Ref/A/B LUFS", levels)
            if max(levels) - min(levels) > 1.5:
                issues.append(f"{model}-{room}: spread exceeds 1.5 LU")
    with (folder / "mix.csv").open("w", newline="", encoding="utf-8") as output:
        writer = csv.writer(output)
        writer.writerow(["file", "peak_at_s", "isolated_lufs", "sequence_lufs", "sample_peak_dbfs"])
        writer.writerows(rows)
    if issues:
        raise SystemExit("\n".join(issues))


if __name__ == "__main__":
    main()
