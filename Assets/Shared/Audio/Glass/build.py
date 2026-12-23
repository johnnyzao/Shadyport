"""Cuts the two hits of the broken display glass from raw/ with the tools of the shadyport-sound skill.

    python Assets/Shared/Audio/Glass/build.py
"""
import importlib.util
from pathlib import Path

import numpy as np
import soundfile as sf

HERE = Path(__file__).resolve().parent
ROOT = next(p for p in HERE.parents if (p / "Shadyport.uproject").is_file())
spec = importlib.util.spec_from_file_location("clean_sound", ROOT / ".agents/skills/shadyport-sound/scripts/clean_sound.py")
clean = importlib.util.module_from_spec(spec)
spec.loader.exec_module(clean)
# Cue: seconds before and after the contact, loudness, highest peak. The glass that falls belongs to the break, so its tail is longer.
CUES = {"Crack": (.012, .13, -22, .62), "Break": (.03, .6, -14.5, .92)}
for cue, (pre, post, level, top) in CUES.items():
    for i in range(1, 4):
        y, contact = clean.hit(clean.read(str(HERE / f"raw/{cue}_{i}.mp3")), pre, post, 0, 0, 90)
        for _ in range(4):
            y = np.clip(y * 10 ** ((level - clean.loudness(y)) / 20), -top, top)
        y = np.concatenate([y, np.zeros(480)])
        y[:2] = 0
        sf.write(HERE / f"Glass_{cue}_{i}.wav", y, clean.SR, subtype="PCM_16")
        print(cue, i, f"{len(y) / clean.SR:.3f} s peak at {abs(y).argmax() / clean.SR * 1000:.0f} ms, {abs(y).max():.2f}, {clean.loudness(y):.1f} dB")
