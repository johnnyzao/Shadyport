"""Farol regression. Pass the probe log and WAV as arguments for a real device run."""
from array import array
from datetime import datetime
import math
from pathlib import Path
import re
import sys
import unittest
import wave


ROOT = Path(__file__).resolve().parents[1]
BANK = ROOT / 'Content/Shadyport/Audio'
PROBE = None


class LighthouseAudio(unittest.TestCase):
    def test_selected_banks(self):
        names = {p.stem for p in BANK.glob('*.uasset')}
        self.assertTrue({'Direto11_body_01', 'Cinema10_head_01', 'Series13_First'} <= names)
        self.assertTrue({f'Lambda0_shot{i}_{j}' for i in range(7) for j in range(2)} <= names)
        self.assertTrue({f'Polpa_reload{i}' for i in range(7)} |
                        {'Polpa_reload2_empty', 'Polpa_reload6_empty'} <= names)
        for folder, count in [('Laura1', 6), ('Recorte09', 45), ('Materiais11', 19)]:
            self.assertEqual(len(list((BANK / folder).glob('*.uasset'))), count)
        for stem in ('Glass', 'Tyre'):
            self.assertEqual(len(list((BANK / 'PaineisV4').glob(stem + '*.uasset'))), 4)

    def test_master(self):
        source = (ROOT / 'Source/Shadyport/Audio/ShadyportSfx.cpp').read_text(encoding='utf-8')
        for key, value in {'Glue.Ratio': 2.4, 'Glue.ThresholdDb': -18, 'Glue.AttackTimeMsec': 3,
                           'Glue.ReleaseTimeMsec': 95, 'Glue.LookAheadMsec': 3,
                           'Limit.ThresholdDb': -1.5, 'Limit.ReleaseTimeMsec': 70}.items():
            match = re.search(re.escape(key) + r'\s*=\s*([-\d.]+)f;', source)
            self.assertIsNotNone(match, key)
            self.assertEqual(float(match[1]), value, key)

    def test_probe(self):
        if not PROBE:
            self.skipTest('Pass the -ShadyportAudioProbeLighthouse log and ShadyportAudioProbe.wav')
        log, capture = PROBE
        text = log.read_text(encoding='utf-8-sig', errors='replace')
        self.assertIn('profile=Farol', text)
        self.assertIn('SHADYPORT_AUDIO_PROBE done', text)
        cues = set(re.findall(r'SHADYPORT_LIGHTHOUSE cue=(\S+)', text))
        expected = {'EngineLoop', 'Direto11_body_01', 'SFX_MenuConfirm', 'Lambda0_shot0_0',
                    'Cinema10_head_01', 'Series13_1', 'GT_Crash', 'SFX_CaseBounce', 'Hard1', 'Equip'}
        self.assertFalse(expected - cues, expected - cues)
        edges = [(float(db), float(t)) for db, t in
                 re.findall(r'SHADYPORT_LIGHTHOUSE motor_db=([-\d.]+) clock=([\d.]+)', text)]
        # A local HUD cue, a menu click and the combined voice/impact must each
        # clear the motor once. Recovery can land a fraction of a dB early.
        self.assertGreaterEqual(len(edges), 6, edges)
        self.assertEqual(len(edges) % 2, 0, edges)
        holds = []
        for (down, t0), (up, t1) in zip(edges[::2], edges[1::2]):
            self.assertAlmostEqual(down, -15, delta=.13)
            self.assertAlmostEqual(up, -3, delta=.13)
            self.assertGreater(t1, t0)
            holds.append(t1 - t0)
        self.assertGreater(max(holds), 1.0, holds)
        self.assertLess(min(holds), .45, holds)
        with wave.open(str(capture), 'rb') as wav:
            self.assertEqual(wav.getsampwidth(), 2)
            # The world timer starts during map loading. The mixer can already
            # be rendering while the world is blocked on shader compilation.
            times = [datetime.strptime(t, '%Y.%m.%d-%H.%M.%S:%f') for t in
                     re.findall(r'\[([\d.\-:]+)\].*SHADYPORT_AUDIO_PROBE (?:start|done) ', text)]
            self.assertEqual(len(times), 2)
            duration = wav.getnframes() / wav.getframerate()
            self.assertGreater(duration, 4.5)
            self.assertAlmostEqual(duration, (times[1] - times[0]).total_seconds(), delta=.8)
            samples = array('h', wav.readframes(wav.getnframes()))
        peak = max(map(abs, samples))
        self.assertGreater(peak, 0)
        self.assertLess(peak, 32767)
        print(f'Farol: {len(cues)} cues, duck windows {holds}, peak {20*math.log10(peak/32768):.2f} dBFS')


if __name__ == '__main__':
    if len(sys.argv) == 3 and not sys.argv[1].startswith('-'):
        PROBE = tuple(map(Path, sys.argv[1:]))
        del sys.argv[1:]
    unittest.main()
