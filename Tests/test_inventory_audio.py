from pathlib import Path
import csv, hashlib, unittest

ROOT = Path(__file__).resolve().parents[1]


class AudioInventory(unittest.TestCase):
    def test_package_paths_and_hashes(self):
        with (ROOT / 'Docs/Identidade/Inventario-Audio.csv').open(encoding='utf-8-sig') as file:
            rows = list(csv.DictReader(file, delimiter=';'))
        self.assertTrue(rows)
        for row in rows:
            package = ROOT / row['Pacote Unreal']
            with self.subTest(package=package):
                self.assertTrue(package.is_relative_to(ROOT / 'Content/Shadyport'))
                self.assertEqual(hashlib.sha256(package.read_bytes()).hexdigest(), row['SHA256 do pacote'])
                if row['Fonte WAV']:
                    self.assertTrue((ROOT / row['Fonte WAV']).is_file(), row['Fonte WAV'])


if __name__ == '__main__':
    unittest.main()
