import math
import struct
import sys
import tempfile
import unittest
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Tools"))
from shadyport_sfx import CUES, RATE, generate, source_file


class TestSoundCues(unittest.TestCase):
    def test_release_wavs_match_generator_and_mix_contract(self):
        artifacts = ROOT / "output"
        artifacts.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=artifacts, prefix="sfx-") as run:
            for path in generate(run):
                with self.subTest(cue=path.stem):
                    self.assertEqual(path.read_bytes(), source_file(path.stem).read_bytes())
                    duration, peak = CUES[path.stem]
                    with wave.open(str(path), "rb") as sound:
                        self.assertEqual((sound.getnchannels(), sound.getsampwidth(), sound.getframerate()), (1, 2, RATE))
                        count = sound.getnframes()
                        self.assertEqual(count, round(duration * RATE))
                        samples = struct.unpack(f"<{count}h", sound.readframes(count))
                    self.assertEqual(max(map(abs, samples)), round(peak * 32767))
                    if path.stem == "SFX_Harbour":
                        rms = math.sqrt(sum((a-b) ** 2 for a, b in zip(samples, samples[1:])) / (count-1))
                        self.assertLess(abs(samples[-1]-samples[0]), 3 * rms)
                    else:
                        self.assertEqual((samples[0], samples[-1]), (0, 0))


if __name__ == "__main__":
    unittest.main()
