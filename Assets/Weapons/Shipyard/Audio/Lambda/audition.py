"""Assembles a 25-second Lambda audition from the gallery's bank.js."""

import argparse
import base64
from binascii import Error as Base64Error
import io
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import wave

import numpy as np


RATE = 48000
SEGMENT = 5 * RATE
CONTACT_DELAY = round(.056 * RATE)
STYLES = {"direto", "cinema", "arcade", "pop", "neon"}
SCORE = (
    (.10, (("shot0_0", 0),)),
    (.95, (("shot0_0", 0), ("body_0", CONTACT_DELAY))),
    (1.80, (("shot0_0", 0), ("head_0", CONTACT_DELAY))),
    (2.65, (("head_0", 0),)),
    (3.50, (("reload0_0", 0),)),
)
CLIP_KEYS = tuple(dict.fromkeys(key for _, layers in SCORE for key, _ in layers))


def read_bank(folder):
    source = (folder / "bank.js").read_text(encoding="utf-8-sig").strip()
    declaration, _, data = source.partition("=")
    if declaration.strip() != "const BANK" or not data.endswith(";"):
        raise ValueError("Expected a const BANK declaration in bank.js.")
    bank = json.loads(data[:-1])
    if not isinstance(bank, dict) or not STYLES.issubset(bank):
        raise ValueError("The bank must include Direto, Cinema, Arcade, Pop and Neon.")
    return bank


def read_clip(entries, key, style):
    label = f"{style}/{key}"
    if not isinstance(entries, dict) or key not in entries:
        raise ValueError(f"Falta a entrada {label}.")
    entry = entries[key]
    if not isinstance(entry, list) or len(entry) != 2 or not isinstance(entry[0], str):
        raise ValueError(f"Invalid entry in {label}.")
    try:
        with wave.open(io.BytesIO(base64.b64decode(entry[0], validate=True)), "rb") as wav:
            if wav.getparams()[:3] != (1, 2, RATE) or wav.getcomptype() != "NONE":
                raise ValueError(f"Formato inesperado em {label}. Esperava PCM 16 bits mono a 48 kHz.")
            frames = wav.getnframes()
            pcm = wav.readframes(frames)
    except (Base64Error, EOFError, wave.Error) as error:
        raise ValueError(f"Invalid WAV in {label}.") from error
    if not frames or len(pcm) != frames * 2:
        raise ValueError(f"Empty or incomplete WAV in {label}.")
    return np.frombuffer(pcm, dtype="<i2").astype(np.float64) / 32768


def render_segment(style, entries):
    clips = {key: read_clip(entries, key, style) for key in CLIP_KEYS}
    segment = np.zeros(SEGMENT)
    starts = [round(when * RATE) for when, _ in SCORE] + [SEGMENT]
    for (start, stop), (_, layers) in zip(zip(starts, starts[1:]), SCORE):
        for key, delay in layers:
            offset = start + delay
            end = offset + len(clips[key])
            if end >= stop:
                raise ValueError(f"{style}/{key} exceeds the space planned between actions.")
            segment[offset:end] += clips[key]
    return segment


def write_audition(folder, out):
    bank = read_bank(folder)
    mix = np.concatenate([render_segment(style, entries) for style, entries in bank.items() if style in STYLES])
    peak = float(np.max(np.abs(mix)))
    # A single adjustment preserves the relationship between actions and between styles.
    gain = .98 / peak if peak > .98 else 1.0
    pcm = np.rint(mix * (32768 * gain)).astype("<i2")
    out.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="lambda-", dir=out.parent) as temp:
        pending = Path(temp) / out.name
        with wave.open(str(pending), "wb") as wav:
            wav.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
            wav.writeframes(pcm.tobytes())
        pending.replace(out)
    return len(pcm) / RATE, peak * gain, gain


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bank", required=True, type=Path, help="Folder of bank.js")
    parser.add_argument("--out", required=True, type=Path, help="Output WAV file")
    args = parser.parse_args()
    try:
        duration, peak, gain = write_audition(args.bank, args.out)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Lambda audition · {error}\n")
    print(f"{args.out} · {duration:.3f} s · pico {peak:.4f} FS · ganho comum {gain:.4f}")


if __name__ == "__main__":
    main()
