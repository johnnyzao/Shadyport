"""Movimento 12. Optionally pass the native -ShadyportAudioProbeMovement log and WAV."""
from pathlib import Path
import csv
import hashlib
import itertools
import re
import sys
import unittest
import wave
from array import array

ROOT = Path(__file__).resolve().parents[1]
CUES = 'Walk Run Crouch Jump Land Slide Equip Pack Stop'.split()
FLOORS = ('Hard', 'Sand')
PROBE = sys.argv[1:] if __name__ == '__main__' else []


class MovementAudio(unittest.TestCase):
    def test_inventory(self):
        with (ROOT / 'Docs/Identidade/Inventario-Audio.csv').open(encoding='utf-8-sig') as file:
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

    @unittest.skipUnless(PROBE, 'Requires native mixer capture')
    def test_mixer(self):
        log, capture = map(Path, PROBE)
        lines = log.read_text(encoding='utf-8-sig', errors='replace')
        events = re.findall(r'SHADYPORT_MOVE M12_(\w+)_(Hard|Sand)_[1-4] gain=', lines)
        self.assertEqual(events, [(cue, floor) for floor in FLOORS for cue in CUES])
        self.assertIn('SHADYPORT_AUDIO_PROBE done', lines)
        with wave.open(str(capture)) as clip:
            hz, channels = clip.getframerate(), clip.getnchannels()
            frames = array('h', clip.readframes(clip.getnframes()))
            self.assertLess(max(map(abs, frames)), 32767)
            for i, event in enumerate(events):
                start = int((1 + i*.72)*hz)*channels
                self.assertGreater(max(map(abs, frames[start:start+int(.7*hz)*channels])), 100, event)


if __name__ == '__main__':
    unittest.main(argv=sys.argv[:1])
