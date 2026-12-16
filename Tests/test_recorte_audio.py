"""Regression checks for the approved Recorte 09 browser renders and cooked source assets."""
import csv
import hashlib
from pathlib import Path
import unittest
import wave

ROOT = Path(__file__).resolve().parents[1]


class RecorteBank(unittest.TestCase):
    def test_all_server_durations(self):
        durations = {'Cafe': (10, 15), 'Fonte': (10, 15), 'Conserva': (20, 25),
                     'Dobra': (15, 20, 25), 'Posto': (50, 55), 'Estiva': (60, 65),
                     'Placa': (20,), 'Colete': (20,)}
        expected = {f'{name}_{t}_{take}': t * 4800 for name, times in durations.items()
                    for t in times for take in 'ABC'}
        with (ROOT / 'Docs/Identidade/Inventario-Audio.csv').open(encoding='utf-8-sig') as file:
            rows = [r for r in csv.DictReader(file, delimiter=';') if r['Estado'] == 'Recorte 09']
        self.assertEqual(len(rows), len(expected))
        self.assertEqual({p.stem for p in (ROOT / 'Content/Shadyport/Audio/Recorte09').glob('*.uasset')}, set(expected))
        distinct = set()
        for row in rows:
            source = ROOT / row['Fonte WAV']
            package = ROOT / row['Pacote Unreal']
            self.assertEqual(package.stem, source.stem)
            self.assertEqual(hashlib.sha256(package.read_bytes()).hexdigest(), row['SHA256 do pacote'])
            with wave.open(str(source)) as clip:
                self.assertEqual(clip.getparams()[:3], (1, 2, 48000))
                self.assertEqual(clip.getnframes(), expected[source.stem])
                pcm = clip.readframes(clip.getnframes())
                self.assertEqual(pcm[:2] + pcm[-2:], bytes(4))
                self.assertTrue(any(pcm))
                distinct.add(hashlib.sha256(pcm).digest())
        self.assertEqual(len(distinct), len(expected))


if __name__ == '__main__':
    unittest.main()
