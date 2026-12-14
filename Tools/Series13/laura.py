"""Render the six approved Laura 1 announcements from the archived Eleven v4 take."""
from pathlib import Path
import argparse
import io
import subprocess

import imageio_ffmpeg
import numpy as np
from scipy.io import wavfile

root = Path(__file__).resolve().parents[2] / "Assets/Interface/HUD/Series13"
rate = 48000
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--check", action="store_true")
args = parser.parse_args()
raw = subprocess.check_output([
    imageio_ffmpeg.get_ffmpeg_exe(), "-v", "error", "-i",
    str(root / "Source/ElevenLabs/Laura-1.mp3"), "-ac", "1",
    "-ar", str(rate), "-f", "f32le", "-"
])
take = np.frombuffer(raw, dtype="<f4")
# Leave consonants and decay intact. Trim only inside the five pauses.
cuts = [(0, 1.20), (1.29, 2.40), (2.50, 3.80),
        (3.94, 5.23), (5.33, 6.72), (6.86, 8.33)]
for level, (start, end) in enumerate(cuts, 1):
    x = take[round(start * rate):round(end * rate)].astype(float)
    attack = np.flatnonzero(abs(x) > .01)[0]
    x = x[max(0, attack - 720):]
    x[:96] *= np.linspace(0, 1, 96)
    x[-960:] *= np.linspace(1, 0, 960)
    # Match the previous bank's gradual RMS rise, leaving 1 dB peak headroom.
    target = 10 ** ((-18.7 + .12 * (level - 1)) / 20)
    x *= min(target / np.sqrt(np.mean(x*x)), .89 / max(abs(x)))
    dest = root / f"Series13_{level}.wav"
    buffer = io.BytesIO()
    wavfile.write(buffer, rate, np.rint(x * 32767).astype("<i2"))
    if args.check:
        if dest.read_bytes() != buffer.getvalue():
            raise ValueError(f"Unexpected mix: {dest}")
    else:
        dest.write_bytes(buffer.getvalue())
    print(dest.name, round(len(x) / rate, 3), round(10*np.log10(np.mean(x*x)), 1))
