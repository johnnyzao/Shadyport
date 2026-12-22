"""Movimento 12: Equip and Pack are still in use, the footsteps moved to Movement 13."""
from pathlib import Path
import csv
import hashlib
import itertools
import unittest
import wave
from array import array

ROOT = Path(__file__).resolve().parents[1]
CUES = 'Walk Run Crouch Jump Land Equip Pack Stop'.split()
FLOORS = ('Hard', 'Sand')


class MovementAudio(unittest.TestCase):
    def test_inventory(self):
        with (ROOT / 'Docs/Identity/Audio-Inventory.csv').open(encoding='utf-8-sig') as file:
            rows = [r for r in csv.DictReader(file, delimiter=';') if r['Estado'] == 'Movimento 12']
        expected = {f'M12_{c}_{f}_{i}' for c, f, i in itertools.product(CUES, FLOORS, range(1, 5))}
        self.assertEqual(len(rows), len(expected))
        self.assertEqual({Path(r['Fonte WAV']).stem for r in rows}, expected)
        for row in rows:
            source = ROOT / row['Fonte WAV']
            asset = ROOT / row['Pacote Unreal']
            self.assertEqual(asset.stem, source.stem)
            self.assertEqual(hashlib.sha256(asset.read_bytes()).hexdigest(), row['SHA256 do pacote'])
            with wave.open(str(source)) as clip:
                self.assertEqual(clip.getparams()[:3], (1, 2, 24000))
                self.assertAlmostEqual(clip.getnframes()/24000, float(row['Segundos']))
                pcm = array('h', clip.readframes(clip.getnframes()))
                self.assertTrue(any(pcm))
                self.assertEqual((pcm[0], pcm[-1]), (0, 0))

if __name__ == '__main__':
    unittest.main()
