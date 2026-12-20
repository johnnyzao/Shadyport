"""Check the generated base sounds."""
import sys
import tempfile
import unittest
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Tools"))
from sounds import generate


class BaseSounds(unittest.TestCase):
    def test_sounds(self):
        output = ROOT / "output"
        output.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=output, prefix="sounds-") as folder:
            cues=generate(folder)
            self.assertEqual([p.stem for p in cues],["Tap","Snap","Ping","Chime","Latch","Slide","Stone","Metal","Glass","Wood"])
            for p in cues:
                with wave.open(str(p),"rb") as sound:
                    self.assertEqual(sound.getframerate(),44100)
                    self.assertEqual(sound.getnchannels(),1)
                    self.assertTrue(any(sound.readframes(sound.getnframes())))


if __name__ == "__main__":
    unittest.main()
