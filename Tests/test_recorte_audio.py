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
                     'Posto': (50, 55), 'Estiva': (60, 65),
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

    def test_plate_and_medkit(self):
        """The generated bank that replaces the plate and medkit takes in the game."""
        with (ROOT / 'Docs/Identidade/Inventario-Audio.csv').open(encoding='utf-8-sig') as file:
            rows = [r for r in csv.DictReader(file, delimiter=';') if r['Estado'] == 'Placa e kit']
        expected = {f'{name}_{t}_{take}': t * 4800 for name, t in (('Placa', 20), ('Kit', 50), ('Kit', 55))
                    for take in 'ABC'}
        self.assertEqual({Path(r['Fonte WAV']).stem for r in rows}, set(expected))
        for row in rows:
            package = ROOT / row['Pacote Unreal']
            self.assertEqual(hashlib.sha256(package.read_bytes()).hexdigest(), row['SHA256 do pacote'])
            with wave.open(str(ROOT / row['Fonte WAV'])) as clip:
                self.assertEqual(clip.getparams()[:3], (1, 2, 48000))
                self.assertEqual(clip.getnframes(), expected[package.stem])
                pcm = clip.readframes(clip.getnframes())
                self.assertEqual(pcm[:2] + pcm[-2:], bytes(4))
        self.bank_in_table('PlacaKit', 3)

    def test_gestures_with_the_weapon(self):
        """Repair, cocaine and vests, with the stow and the draw inside the same time."""
        with (ROOT / 'Docs/Identidade/Inventario-Audio.csv').open(encoding='utf-8-sig') as file:
            rows = [r for r in csv.DictReader(file, delimiter=';') if r['Estado'] == 'Gesto e arma']
        expected = {f'{name}_{t}_{take}': t * 4800 for name, t, takes in (('RepairKit', 60, 'ABC'), ('RepairKit', 65, 'ABC'),
                    ('Colete', 20, 'ABC'), ('Cocaine', 32, 'AB')) for take in takes}
        self.assertEqual({Path(r['Fonte WAV']).stem for r in rows}, set(expected))
        for row in rows:
            package = ROOT / row['Pacote Unreal']
            self.assertEqual(hashlib.sha256(package.read_bytes()).hexdigest(), row['SHA256 do pacote'])
            with wave.open(str(ROOT / row['Fonte WAV'])) as clip:
                self.assertEqual(clip.getparams()[:3], (1, 2, 48000))
                self.assertEqual(clip.getnframes(), expected[package.stem])
        self.bank_in_table('GestoArma', 4)

    def bank_in_table(self, bank, count):
        table = (ROOT / 'Source/Shadyport/Audio/ShadyportConsumeAudio.cpp').read_text(encoding='utf-8')
        self.assertEqual(table.count(f'TEXT("{bank}")'), count)


if __name__ == '__main__':
    unittest.main()
