"""Regression checks for the approved Materiais 11 recordings and UE packages."""
import csv
import hashlib
from pathlib import Path
import unittest
import wave

ROOT = Path(__file__).resolve().parents[1]
BANK = ROOT / "Assets/Partilhados/Audio/Materiais11"


class MaterialsTest(unittest.TestCase):
    def test_approved(self):
        with (ROOT / "Docs/Identidade/Inventario-Audio.csv").open(encoding="utf-8-sig") as f:
            inventory = list(csv.DictReader(f, delimiter=";"))
        with (BANK / "aprovados.csv").open(encoding="utf-8-sig") as f:
            approved = list(csv.DictReader(f, delimiter=";"))
        self.assertEqual(len({r["Fonte"] for r in approved}), 27)
        self.assertEqual(sum(r["Estado"] == "Materiais 11" for r in inventory), 19)
        for item in approved:
            name = item["Fonte"]
            with self.subTest(name=name):
                row, = [r for r in inventory if r["Fonte WAV"] == name]
                with wave.open(str(ROOT / name)) as sound:
                    self.assertEqual((sound.getnchannels(), sound.getsampwidth(), sound.getframerate()), (1, 2, 48000))
                    duration = sound.getnframes() / sound.getframerate()
                    self.assertAlmostEqual(duration, float(row["Segundos"]), delta=.00001)
                    data = sound.readframes(sound.getnframes())
                    self.assertEqual(hashlib.sha256(data).hexdigest(), item["SHA256 PCM"])
                package = ROOT / row["Pacote Unreal"]
                self.assertEqual(package.stem, Path(name).stem)
                self.assertEqual(hashlib.sha256(package.read_bytes()).hexdigest(), row["SHA256 do pacote"])


if __name__ == "__main__":
    unittest.main()
