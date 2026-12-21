"""Verifica o banco exportado, a separação dos impactos e a audição de referência."""
import argparse
import itertools
import json
import sys
from pathlib import Path
import wave

import numpy as np

from test_lambda_audio import STYLES, KEYS, fingerprint, read_bank, read_clip, rms, ROOT

sys.path.insert(0, str(ROOT))
from Assets.Weapons.Shipyard.Audio.Lambda import impacts, studio

RATE = 48000
GAP = round(.056 * RATE)
WINDOW = round(.07 * RATE)
ZONES = ('head', 'body')


def check(folder, base):
    lines = (folder / 'bank.js').read_text(encoding='utf-8').splitlines()
    snap_take, changes = [json.loads(line.split('=', 1)[1].removesuffix(';')) for line in lines[:2]]
    original = read_bank(base) if base else studio.render()
    assert snap_take == original['direto'] and set(snap_take) == KEYS
    assert tuple(changes) == STYLES
    old = {item[0] for kind in original.values() for item in kind.values()}
    new = {item[0] for kind in changes.values() for item in kind.values()}
    assert len(new) == 20 and new.isdisjoint(old)
    if any(line.startswith("BANK.anterior={...ESTALO,...{\"") for line in lines):
        before = impacts.bank_from(snap_take)
        rejected = {data[0] for group in before.values() for data in group.values()}
        assert new.isdisjoint(rejected), "Foi reutilizado um impacto da primeira galeria."
        reference = next(line for line in lines if line.startswith("BANK.anterior="))
        overrides = json.loads(reference.removeprefix("BANK.anterior={...ESTALO,...").removesuffix("};"))
        assert {**snap_take, **overrides} == before['direto']
        print('Anterior coincide com Seco · sem repetições da primeira galeria de impactos')
    fixed = {name: read_clip(item, name) for name, item in snap_take.items()}
    perceptual, levels, peaks = {}, [], []
    for style, group in changes.items():
        assert set(group) == {f'{zone}_{t}' for zone in ZONES for t in (0, 1)}
        for name, data in group.items():
            x = read_clip(data, name)
            perceptual[style, name] = fingerprint(x)
            assert abs(x[-1]) < 1e-4 and np.max(np.abs(x[:480])) > .1
            for i in range(7):
                shot = fixed[f'shot{i}_{name[-1]}']
                levels.append(20*np.log10(rms(x[:WINDOW]) / rms(shot[GAP:GAP+WINDOW])))
                mixed = np.zeros(max(len(shot), len(x)+GAP))
                mixed[:len(shot)] += shot
                mixed[GAP:GAP+len(x)] += x
                peaks.append(abs(mixed).max())
    separation = min(np.linalg.norm(perceptual[a, key]-perceptual[b, key])
                     for key in changes['direto'] for a, b in itertools.combinations(STYLES, 2))
    zones = min(np.linalg.norm(perceptual[s, f'head_{t}']-perceptual[s, f'body_{t}'])
                for s in STYLES for t in (0, 1))
    print(f'{len(peaks)} misturas · pico máximo {max(peaks):.3f} FS · mínimo relativo {min(levels):.1f} dB')
    print(f'Distâncias mínimas entre propostas {separation:.3f} e entre zonas {zones:.3f}')
    assert min(levels) > -6 and max(peaks) < .98
    assert separation > .10 and zones > .28
    for label, key in [('Head-5s', 'head_0'), ('Body-5s', 'body_0'), ('25s', None)]:
        with wave.open(str(folder / f'Impacts-{label}.wav'), 'rb') as f:
            assert f.getparams()[:3] == (1, 2, RATE)
            src = np.frombuffer(f.readframes(f.getnframes()), '<i2').astype(float) / 32768
        expected = np.zeros((5 if key else 25)*RATE)
        for i, style in enumerate(STYLES):
            group = changes[style]
            def place(start, name):
                cue = read_clip(group.get(name, snap_take[name]), name)
                expected[start:start+len(cue)] += cue
            if key:
                place(i*RATE + 3120, key)
            else:
                for ms, zone, take in ((60,'head',0),(790,'body',0),(1550,'head',0),
                                       (2390,'body',0),(3440,'body',1),(3850,'head',1)):
                    position = 5*i*RATE + ms*48
                    if ms > 1000:
                        place(position, f'shot0_{take}')
                    place(position + GAP, f'{zone}_{take}')
        assert np.array_equal(expected, src), label
    print('PASS · Estalo preservado · 20 impactos inéditos · 3 audições PCM confirmadas')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out', type=Path, default=ROOT / 'Docs/Identity/Impacts02')
    parser.add_argument('--base', type=Path)
    args = parser.parse_args()
    check(args.out, args.base)
