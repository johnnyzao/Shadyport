"""Regression checks for the support bank, including its Unreal playback paths."""
import csv
from pathlib import Path
import re
import unittest
import wave

ROOT = Path(__file__).resolve().parents[1]


class SupportBank(unittest.TestCase):
    def test_inventory_and_routing(self):
        with (ROOT / 'Docs/Identity/Audio-Inventory.csv').open(encoding='utf-8-sig') as file:
            rows = list(csv.DictReader(file, delimiter=';'))
        new = [r for r in rows if r['Estado'] in ('Apoio V2', 'Arquivo V2')]
        self.assertEqual(len(new), 28)
        self.assertEqual(len({r['Pacote Unreal'] for r in rows}), len(rows))
        bank = ROOT / 'Assets/Shared/Audio/SupportV2'
        self.assertEqual({ROOT / r['Fonte WAV'] for r in new}, set(bank.glob('*.wav')))
        routing = (ROOT / 'Source/Shadyport/Audio/ShadyportSfx.cpp').read_text(encoding='utf-8')
        v3 = [r for r in rows if r['Estado'] == 'Apoio V3']
        self.assertEqual(len(v3), 9)
        self.assertEqual({ROOT / r['Fonte WAV'] for r in v3}, set(bank.with_name('SupportV3').glob('*.wav')))
        route3 = routing.split('SupportV3={', 1)[1].split('};', 1)[0]
        self.assertEqual(set(re.findall(r'TEXT\("([^"]+)"\)', route3)),
                         {Path(r['Fonte WAV']).stem for r in v3})
        self.assertTrue(all('/SupportV3/' in r['Pacote Unreal'] for r in v3))
        table = routing.split('Replacements={', 1)[1].split('};', 1)[0]
        self.assertEqual(set(re.findall(r'TEXT\("([^"]+)"\)', table)),
                         {Path(r['Fonte WAV']).stem for r in new if '/SupportV2/' in r['Pacote Unreal']})
        panels = [r for r in rows if r['Estado'] == 'Painéis V4']
        self.assertEqual(len(panels), 12)
        self.assertEqual({Path(r['Fonte WAV']).stem for r in panels},
                         {f'{material}{i}' for material in ('Glass', 'Panel', 'Tyre') for i in range(1, 5)})
        self.assertTrue(all('/PanelsV4/' in r['Pacote Unreal'] for r in panels))
        panel_folder = ROOT / 'Assets/Vehicles/Audio/PanelsV4'
        self.assertEqual({ROOT / r['Fonte WAV'] for r in panels}, set(panel_folder.glob('*.wav')))
        panel_player = (ROOT / 'Source/Shadyport/Audio/ShadyportPanelAudio.cpp').read_text(encoding='utf-8')
        self.assertIn('/Game/Shadyport/Audio/PanelsV4/', panel_player)
        self.assertEqual(len({(ROOT / r['Fonte WAV']).read_bytes() for r in panels}), 12)
        lamps = [r for r in rows if '/HeadlightsV1/' in r['Pacote Unreal']]
        self.assertEqual({Path(r['Fonte WAV']).stem for r in lamps}, {f'Lamp{i}' for i in range(1, 5)})
        self.assertNotIn('/Game/Shadyport/Audio/HeadlightsV1/', panel_player)
        self.assertIn('/Game/Shadyport/Audio/Materials11/', panel_player)
        self.assertIn('TEXT("Lamp"),4,.78f,false', panel_player)
        self.assertEqual(len({(ROOT / r['Fonte WAV']).read_bytes() for r in panels + lamps}), 16)
        for row in new + v3 + panels + lamps:
            path = ROOT / row['Fonte WAV']
            package = ROOT / row['Pacote Unreal']
            self.assertTrue(package.is_file(), package)
            self.assertEqual(package.stem, path.stem)
            with wave.open(str(path)) as clip:
                self.assertEqual(clip.getparams()[:3], (1, 2, 48000))
                self.assertAlmostEqual(clip.getnframes()/48000, float(row['Segundos']), delta=.000006)
        self.assertEqual({Path(r['Fonte WAV']).stem for r in new if r['Ciclo'] == 'Sim'},
                         {'GT_Skid', 'EngineLoop', 'SFX_Harbour'})


if __name__ == '__main__':
    unittest.main()
