"""Regression checks for the consumable sounds: source WAVs, packages, inventory and code table."""
import csv
import hashlib
from pathlib import Path
import unittest
import wave

ROOT = Path(__file__).resolve().parents[1]


class SliceBank(unittest.TestCase):
    def test_slice_bank_retired(self):
        """Recorte 09 is only an archive of WAVs. Every consumable has its own bank."""
        self.assertNotIn('Recorte 09;', (ROOT / 'Docs/Identity/Audio-Inventory.csv').read_text(encoding='utf-8-sig'))
        self.bank_in_table('Slice09', 0)
        for folder in ('Slice09', 'PlateKit'):
            self.assertEqual(list((ROOT / 'Content/Shadyport/Audio' / folder).glob('*.uasset')), [])

    def test_plate_and_medkit(self):
        """Clean takes for plate, medkit, pills, the ADREX/ORVEX vial and the syringe: exact length, main actions only, digital silence between them."""
        with (ROOT / 'Docs/Identity/Audio-Inventory.csv').open(encoding='utf-8-sig') as file:
            rows = [r for r in csv.DictReader(file, delimiter=';') if r['Estado'] == 'Consumíveis limpos']
        expected = {f'{name}_{t}_{take}': t * 4800 for name, t in (('Plate', 20), ('Kit', 50), ('Kit', 55), ('Pills', 20), ('Pills', 25), ('Drink', 25), ('Syringe', 40))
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
                self.assertEqual(self.sounds(pcm), {'Plate': 2, 'Kit': 4, 'Pills': 3, 'Drink': 2, 'Syringe': 2}[package.stem.split('_')[0]], package.stem)
        self.bank_in_table('Consumables', 7)
        self.bank_in_table('PlateKit', 0)

    def test_gestures_with_the_weapon(self):
        """Repair, cocaine and vests, with the stow and the draw inside the same time."""
        with (ROOT / 'Docs/Identity/Audio-Inventory.csv').open(encoding='utf-8-sig') as file:
            rows = [r for r in csv.DictReader(file, delimiter=';') if r['Estado'] == 'Gesto e arma']
        expected = {f'{name}_{t}_{take}': t * 4800 for name, t, takes in (('RepairKit', 60, 'ABC'), ('RepairKit', 65, 'ABC'),
                    ('Vest', 20, 'ABC'), ('Cocaine', 32, 'AB')) for take in takes}
        self.assertEqual({Path(r['Fonte WAV']).stem for r in rows}, set(expected))
        for row in rows:
            package = ROOT / row['Pacote Unreal']
            self.assertEqual(hashlib.sha256(package.read_bytes()).hexdigest(), row['SHA256 do pacote'])
            with wave.open(str(ROOT / row['Fonte WAV'])) as clip:
                self.assertEqual(clip.getparams()[:3], (1, 2, 48000))
                self.assertEqual(clip.getnframes(), expected[package.stem])
        self.bank_in_table('WeaponGesture', 4)

    def test_drawer_opening(self):
        """One slide per take, matching its package and reachable from the code."""
        with (ROOT / 'Docs/Identity/Audio-Inventory.csv').open(encoding='utf-8-sig') as file:
            rows = [r for r in csv.DictReader(file, delimiter=';') if r['Estado'] == 'Mobiliário']
        self.assertEqual({Path(r['Fonte WAV']).stem for r in rows}, {'Drawer_A', 'Drawer_B'})
        for row in rows:
            package = ROOT / row['Pacote Unreal']
            self.assertEqual(hashlib.sha256(package.read_bytes()).hexdigest(), row['SHA256 do pacote'])
            with wave.open(str(ROOT / row['Fonte WAV'])) as clip:
                self.assertEqual(clip.getparams()[:3], (1, 2, 48000))
                self.assertEqual(clip.getnframes(), 38400)
                self.assertEqual(self.sounds(clip.readframes(38400)), 1)
        self.assertIn('Audio/Furniture/', (ROOT / 'Source/Shadyport/Audio/ShadyportSfx.cpp').read_text(encoding='utf-8'))

    def test_kill_cue(self):
        """Two stereo takes of the knock and of the kill, matching their packages and reachable from the code."""
        with (ROOT / 'Docs/Identity/Audio-Inventory.csv').open(encoding='utf-8-sig') as file:
            rows = [r for r in csv.DictReader(file, delimiter=';') if r['Estado'] == 'Kill cue']
        names = {f'Series13_{cue}_{take}' for cue in ('Knock', 'Kill') for take in 'AB'}
        self.assertEqual({Path(r['Fonte WAV']).stem for r in rows}, names)
        for row in rows:
            package = ROOT / row['Pacote Unreal']
            self.assertEqual(hashlib.sha256(package.read_bytes()).hexdigest(), row['SHA256 do pacote'])
            with wave.open(str(ROOT / row['Fonte WAV'])) as clip:
                self.assertEqual(clip.getparams()[:3], (2, 2, 48000))
                self.assertEqual(clip.getnframes(), 62400)
                pcm = clip.readframes(clip.getnframes())
                self.assertEqual(pcm[:4] + pcm[-4:], bytes(8))
                self.assertLess(max(abs(v) for v in memoryview(pcm).cast('h')), 32000)
                self.assertNotEqual(pcm[0::4], pcm[2::4], 'both sides are the same')
        feedback = (ROOT / 'Source/Shadyport/UI/ShadyportHitFeedback.cpp').read_text(encoding='utf-8')
        for name in names:
            self.assertIn(f'TEXT("{name}")', feedback)
        self.assertIn('Audio/KnockKill/', (ROOT / 'Source/Shadyport/Audio/ShadyportSfx.cpp').read_text(encoding='utf-8'))

    def test_hit_taken(self):
        """The three sounds of damage taken: one hit each, matching their packages and reachable from the code."""
        with (ROOT / 'Docs/Identity/Audio-Inventory.csv').open(encoding='utf-8-sig') as file:
            rows = [r for r in csv.DictReader(file, delimiter=';') if r['Estado'] == 'Dano recebido']
        names = {'Hurt_Bone', 'Hurt_Vest', 'Hurt_Punch'}
        self.assertEqual({Path(r['Fonte WAV']).stem for r in rows}, names)
        rig = (ROOT / 'Source/Shadyport/Visuals/Characters/ShadyportRig.cpp').read_text(encoding='utf-8')
        for row in rows:
            package = ROOT / row['Pacote Unreal']
            self.assertEqual(hashlib.sha256(package.read_bytes()).hexdigest(), row['SHA256 do pacote'])
            self.assertIn(f'TEXT("{package.stem}")', rig)
            with wave.open(str(ROOT / row['Fonte WAV'])) as clip:
                self.assertEqual(clip.getparams()[:3], (1, 2, 48000))
                self.assertLess(clip.getnframes(), 4800)
                self.assertEqual(self.sounds(clip.readframes(clip.getnframes())), 1)
        self.assertIn('Audio/HitTaken/', (ROOT / 'Source/Shadyport/Audio/ShadyportSfx.cpp').read_text(encoding='utf-8'))

    def test_glass(self):
        """The glass that cracks and the glass that breaks: one sound per take, matching their packages."""
        with (ROOT / 'Docs/Identity/Audio-Inventory.csv').open(encoding='utf-8-sig') as file:
            rows = [r for r in csv.DictReader(file, delimiter=';') if r['Estado'] == 'Partir vidro']
        self.assertEqual({Path(r['Fonte WAV']).stem for r in rows}, {f'Glass_{name}_{take}' for name in ('Crack', 'Break') for take in range(1, 4)})
        for row in rows:
            package = ROOT / row['Pacote Unreal']
            self.assertEqual(hashlib.sha256(package.read_bytes()).hexdigest(), row['SHA256 do pacote'])
            with wave.open(str(ROOT / row['Fonte WAV'])) as clip:
                self.assertEqual(clip.getparams()[:3], (1, 2, 48000))
                self.assertEqual(self.sounds(clip.readframes(clip.getnframes())), 1)

    def test_unlock(self):
        """Lock pins, the pick that breaks and the lock that gives: one sound per take, matching their packages."""
        with (ROOT / 'Docs/Identity/Audio-Inventory.csv').open(encoding='utf-8-sig') as file:
            rows = [r for r in csv.DictReader(file, delimiter=';') if r['Estado'] == 'Destrancar loot']
        names = {f'Unlock_{name}_{take}' for name, takes in (('Pin', 4), ('Snap', 3), ('Open', 3)) for take in range(1, takes + 1)}
        self.assertEqual({Path(r['Fonte WAV']).stem for r in rows}, names)
        for row in rows:
            package = ROOT / row['Pacote Unreal']
            self.assertEqual(hashlib.sha256(package.read_bytes()).hexdigest(), row['SHA256 do pacote'])
            with wave.open(str(ROOT / row['Fonte WAV'])) as clip:
                self.assertEqual(clip.getparams()[:3], (1, 2, 48000))
                self.assertEqual(self.sounds(clip.readframes(clip.getnframes())), 1)

    def test_loot_drag(self):
        """One bed and one close for the notes and for the gold, matching their packages."""
        with (ROOT / 'Docs/Identity/Audio-Inventory.csv').open(encoding='utf-8-sig') as file:
            rows = [r for r in csv.DictReader(file, delimiter=';') if r['Estado'] == 'Arrastar loot']
        self.assertEqual({Path(r['Fonte WAV']).stem for r in rows},
                         {'LootDrag_Notes', 'LootDrag_Notes_Close', 'LootDrag_Gold', 'LootDrag_Gold_Close'})
        for row in rows:
            package = ROOT / row['Pacote Unreal']
            self.assertEqual(hashlib.sha256(package.read_bytes()).hexdigest(), row['SHA256 do pacote'])
            with wave.open(str(ROOT / row['Fonte WAV'])) as clip:
                self.assertEqual(clip.getparams()[:3], (1, 2, 48000))
                # The longest drag is heard for 3.35 s.
                self.assertGreater(clip.getnframes(), 0 if row['Fonte WAV'].endswith('_Close.wav') else 3.35 * 48000)

    @staticmethod
    def sounds(pcm, gap=1440):
        """Separate sounds, split wherever at least 30 ms are true zeros."""
        found, quiet = 0, gap
        for sample in memoryview(pcm).cast('h'):
            if sample:
                found += quiet >= gap
                quiet = 0
            else:
                quiet += 1
        return found

    def bank_in_table(self, bank, count):
        table = (ROOT / 'Source/Shadyport/Audio/ShadyportConsumeAudio.cpp').read_text(encoding='utf-8')
        self.assertEqual(table.count(f'TEXT("{bank}")'), count)


if __name__ == '__main__':
    unittest.main()
