"""Movement 13 footsteps. Optionally pass the native -ShadyportAudioProbeMovement log and WAV."""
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
CUES = 'Run Sprint Crouch Jump Land Stop'.split()
FLOORS = ('Hard', 'Sand')
PROBE = sys.argv[1:] if __name__ == '__main__' else []


class Footsteps(unittest.TestCase):
    def test_inventory(self):
        with (ROOT / 'Docs/Identity/Audio-Inventory.csv').open(encoding='utf-8-sig') as file:
            rows = [r for r in csv.DictReader(file, delimiter=';') if r['Estado'] == 'Movimento 13']
        expected = {f'M13_{c}_{f}_{i}' for c, f, i in itertools.product(CUES, FLOORS, range(1, 11))}
        self.assertEqual(len(rows), len(expected))
        self.assertEqual({Path(r['Fonte WAV']).stem for r in rows}, expected)
        for row in rows:
            source, asset = ROOT / row['Fonte WAV'], ROOT / row['Pacote Unreal']
            self.assertEqual(asset.stem, source.stem)
            self.assertEqual(hashlib.sha256(asset.read_bytes()).hexdigest(), row['SHA256 do pacote'])
            with wave.open(str(source)) as clip:
                self.assertEqual(clip.getparams()[:3], (1, 2, 48000))
                self.assertLess(clip.getnframes(), 48000 * .22)
                pcm = array('h', clip.readframes(clip.getnframes()))
                self.assertEqual((pcm[0], pcm[-1]), (0, 0))
                self.assertGreater(max(map(abs, pcm)), 3000)

    def test_takes_differ(self):
        """Ten different takes per cue: identical ones sound like a machine."""
        for cue, floor in itertools.product(CUES, FLOORS):
            files = [ROOT / f'Assets/Shared/Audio/Movement13/M13_{cue}_{floor}_{i}.wav' for i in range(1, 11)]
            self.assertEqual(len({hashlib.sha256(f.read_bytes()).digest() for f in files}), 10, (cue, floor))

    def test_code_order(self):
        """The names in the bank follow the order of the enum."""
        folder = ROOT / 'Source/Shadyport/Audio'
        enum = re.search(r'enum ECue : uint8 \{(.*?), Count', (folder / 'ShadyportFootAudio.h').read_text(encoding='utf-8'))[1]
        names = re.search(r'Names\[\]=\{(.*?)\};', (folder / 'ShadyportFootAudio.cpp').read_text(encoding='utf-8'), re.S)[1]
        self.assertEqual(re.findall(r'\w+', enum), re.findall(r'"(\w+)"', names))
        self.assertEqual(re.findall(r'\w+', enum)[:6], CUES)

    @unittest.skipUnless(PROBE, 'Requires native mixer capture')
    def test_mixer(self):
        log, capture = map(Path, PROBE)
        lines = log.read_text(encoding='utf-8-sig', errors='replace')
        events = re.findall(r'SHADYPORT_MOVE M1[23]_(\w+)_(Hard|Sand)_\d+ gain=', lines)
        self.assertEqual(events, [(cue, floor) for floor in FLOORS for cue in CUES + ['Equip', 'Pack']])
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
