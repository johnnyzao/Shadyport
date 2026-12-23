"""Cuts the single hits of the unlock gesture from raw/ with the tools of the shadyport-sound skill.

    python Assets/Shared/Audio/Unlock/build.py
"""
import importlib.util
import sys
from pathlib import Path

import numpy as np
import soundfile as sf

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("clean_sound", HERE.parents[3] / ".agents/skills/shadyport-sound/scripts/clean_sound.py")
clean = importlib.util.module_from_spec(spec)
spec.loader.exec_module(clean)
# Cue: takes, seconds after the peak, loudness. The pins repeat, so they sit well under the lock.
CUES = {"Pin": (("pick1", "pick2", "pick3", "pick4"), .06, -28), "Snap": (("snap2", "snap3", "snap4"), .10, -22),
        "Open": (("lock2", "lock3", "lock4"), .16, -20)}
for cue, (takes, post, level) in CUES.items():
    for i, take in enumerate(takes, 1):
        # Every file has its peak at 12 ms, so the game plays it at the contact.
        y, peak = clean.hit(clean.read(str(HERE / f"raw/{take}.mp3")), .012, post, 0, 0, 90)
        for _ in range(4):
            y = y * 10 ** ((level - clean.loudness(y)) / 20)
            y = np.clip(y, -.62, .62)
        y = np.concatenate([y, np.zeros(480)])
        y[:2] = 0
        sf.write(HERE / f"Unlock_{cue}_{i}.wav", y, clean.SR, subtype="PCM_16")
        print(cue, i, f"{len(y) / clean.SR:.3f} s peak at {abs(y).argmax() / clean.SR * 1000:.0f} ms, {abs(y).max():.2f}, {clean.loudness(y):.1f} dB")
