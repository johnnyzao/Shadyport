"""Compare the remote UE mix with the Brasa reference and the client event."""
from pathlib import Path
import re
import sys
import wave

import numpy as np
from scipy import signal

from measure_range import read_mix


def measure(folder):
    log = (folder / "motion.log").read_text(encoding="utf-8-sig")
    events = re.findall(r"client\.log .*FUGA_VIEW event=.* mixElapsed=([\d.]+)", log)
    if len(events) != 1:
        raise ValueError("Expected one remote event during recording")
    hz, samples = read_mix(folder / "RemoteMix.wav")
    mix = samples.mean(axis=1)
    reference = Path(__file__).resolve().parents[1] / "SourceAudio/Estaleiro/Brasa.wav"
    with wave.open(str(reference), "rb") as stream:
        if stream.getnchannels() != 1 or stream.getsampwidth() != 2:
            raise ValueError("Expected a mono PCM16 reference")
        source = np.frombuffer(stream.readframes(stream.getnframes()), "<i2").astype(float)
        ratio = hz / stream.getframerate()

    # RemotePulse randomises pitch. Search the allowed range before comparing
    # the strongest distinct arrivals, ignoring sidelobes of the same attack.
    energy = np.linalg.norm(mix)
    if not energy or not 3 <= len(mix) / hz <= 5:
        raise ValueError("Silent or incomplete recording")
    scores = np.zeros(len(mix))
    for pitch in np.linspace(.95, 1.02, 71):
        cue = signal.resample(source, round(len(source) * ratio / pitch))
        match = signal.correlate(mix, cue, mode="valid") / (np.linalg.norm(cue) * energy)
        np.maximum(scores[:len(match)], match, out=scores[:len(match)])
    first = int(scores.argmax())
    strongest = scores[first]
    guard = round(.1 * hz)
    scores[max(0, first - guard):first + guard] = 0
    second = scores.max()
    offset = first / hz - float(events[0])
    print(f"Brasa match={strongest:.3f} second={second:.3f} onset={first/hz:.4f}s "
          f"offset={offset*1000:.1f}ms peak={20*np.log10(abs(samples).max()):.2f}dBFS")
    if strongest < .25 or second > strongest * .45:
        raise ValueError("Missing or repeated Brasa cue in the remote mix")


if __name__ == "__main__":
    measure(Path(sys.argv[1]))
