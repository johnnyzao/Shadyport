"""Rebuild the four weapon swap clicks from raw/. Run from the project root."""
import os, sys
import numpy as np, soundfile as sf
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '../../../../.agents/skills/shadyport-sound/scripts'))
from clean_sound import SR, read, hit, loudness, game_mix

GAIN, TARGET, AT = .30, -28., .012  # Loudness reference only. The game plays at the gain in ShadyportFootAudio.cpp.
for k, tone in enumerate((0, -.4, .4, -.2), 1):
    s, p = hit(read(f'{HERE}/raw/tecla{k}.mp3'), .010, .08, tone, 0, 90)
    y = np.zeros(round(.16 * SR))
    a = round(AT * SR) - p
    s, a = s[max(0, -a):], max(0, a)
    y[a:a + len(s)] += s[:len(y) - a]
    y *= .3 / abs(y).max()
    for _ in range(12):
        m = game_mix(np.pad(y, (0, SR // 5)), GAIN)
        y *= 10 ** ((TARGET - loudness(np.pad(m, (0, SR // 10)))) / 20)
    y[:2] = y[-240:] = 0
    sf.write(f'{HERE}/Swap_Key_{k}.wav', y, SR, subtype='PCM_16')
