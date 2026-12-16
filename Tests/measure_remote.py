"""Find exactly one approved Brasa Estalo take in the remote Unreal mix."""
from pathlib import Path
import re
import sys

import numpy as np
from scipy import signal

from measure_range import read_mix

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from Assets.Armas.Estaleiro.Audio.Lambda import studio


def match_takes(mix, hz):
    energy = np.linalg.norm(mix)
    if not energy or not 3 <= len(mix) / hz <= 5:
        raise ValueError("Silent or incomplete recording")

    matches = []
    for take in range(2):
        cue = studio.shot(1, "direto", take)
        if hz != studio.SR:
            cue = signal.resample(cue, round(len(cue) * hz / studio.SR))
        match = signal.correlate(mix, cue, mode="valid") / (np.linalg.norm(cue) * energy)
        matches.append(match)
    scores = np.maximum(*matches)
    first = int(scores.argmax())
    strongest = scores[first]
    take = int(np.argmax([match[first] for match in matches]))
    # Cross-correlation sidelobes from the same transient are not additional events.
    guard = round(.1 * hz)
    scores[max(0, first - guard):first + guard] = 0
    return first, strongest, scores.max(), take


def measure(folder):
    log = (folder / "motion.log").read_text(encoding="utf-8-sig")
    events = re.findall(r"client\.log .*SHADYPORT_VIEW event=.* mixElapsed=([\d.]+)", log)
    if len(events) != 1:
        raise ValueError("Expected one remote event during recording")
    hz, samples = read_mix(folder / "RemoteMix.wav")
    mix = samples.mean(axis=1)
    first, strongest, second, take = match_takes(mix, hz)
    offset = first / hz - float(events[0])
    print(f"Brasa Estalo take={take+1} match={strongest:.3f} second={second:.3f} onset={first/hz:.4f}s "
          f"offset={offset*1000:.1f}ms peak={20*np.log10(abs(samples).max()):.2f}dBFS")
    if strongest < .25 or second > strongest * .45:
        raise ValueError("Missing or repeated Estalo cue in the remote Brasa mix")


if __name__ == "__main__":
    measure(Path(sys.argv[1]))
