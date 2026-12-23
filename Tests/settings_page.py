"""The electrical panel of the Settings: what the code copies from its sources must still match.

python Tests/settings_page.py
"""
import json
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / 'Assets/Interface/Menu/Basement/Settings'
CONTENT = ROOT / 'Content/Shadyport'
read = lambda path: (ROOT / path).read_text(encoding='utf-8')
pose = json.loads((ART / 'pose.json').read_text())
scene, wall, panel, parts = (read(f'Source/Shadyport/UI/Shadyport{n}') for n in ('MenuSceneSettings.cpp', 'SettingsWall.cpp', 'SettingsPanel.cpp', 'SettingsParts.inl'))
header, builder = read('Source/Shadyport/UI/ShadyportSettingsWall.h'), read('Tools/Menu/build_menu_basement.py')
numbers = lambda name, text: [float(v) for v in re.search(r'\b' + name + r'\(([-\d.,\s]+)\)', text)[1].split(',')]
value = lambda name, text: float(re.search(r'\b' + name + r'=([-\d.]+)', text)[1])
errors = []


def same(what, a, b, slack=.002):
    if len(a) != len(b) or any(abs(x - y) > slack for x, y in zip(a, b)):
        errors.append(f'{what}: {a} is not {b}')


same('Hinge', numbers('Hinge', scene), pose['hinge'])
same('Latch', numbers('Latch', scene), pose['latch'])
same('Unit', [value('Unit', scene)], [pose['unit']])
same('Door', [180 - value('DoorOpen', header)], [pose['open']])
same('Panel in the level', numbers('Panel', scene), [float(v) for v in re.search(r'PLATE = V\(([^)]+)\)', builder)[1].split(',')])
if set(re.findall(r'TEXT\("Settings(\w+)"\)', scene)) != {'Lid', 'Latch', 'Page'}:
    errors.append('the menu does not find every moving piece')
# Pictures: size, and every piece inside its own.
sheets = {n: (int(w), int(h)) for n, w, h in re.findall(r'^PANEL_SHEET\((\w+),\s*(\d+),(\d+)\)', parts, re.M)}
for name, size in sheets.items():
    if struct.unpack('>II', (ART / f'T_Panel{name}.png').read_bytes()[16:24]) != size:
        errors.append(f'T_Panel{name} is not {size}')
pieces = re.findall(r'^PANEL_PART\((\w+),(\w+), (\d+),(\d+),(\d+),(\d+), (.+)\)', parts, re.M)
for name, sheet, x, y, w, h, _ in pieces:
    if int(x) + int(w) > sheets[sheet][0] or int(y) + int(h) > sheets[sheet][1]:
        errors.append(f'{name} leaves T_Panel{sheet}')
if len(re.findall(r'^\d+,', parts, re.M)) != 28:
    errors.append('the table of light is not 2 by 14 lines')
# The recipe of a light page: Docs/Identity/Menu.md.
if pose['total'] > 5000:
    errors.append(f"too many triangles: {pose['total']}")
for name in ['Basement/' + n for n in (*pose['triangles'], 'M_SettingsPage')] + [f'Settings/T_Panel{n}' for n in sheets]:
    if not (CONTENT / f'Art/Menu/{name}.uasset').exists():
        errors.append(f'not imported and saved: {name}')
sounds = set(re.findall(r'\{TEXT\("(\w+)"\),', wall))
for name, rest in re.findall(r'Play\(Owner,TEXT\("(\w+)"\)([^;]*);', panel):
    sounds |= {f'{name}{take}' for take in (1, 2, 3)} if rest.endswith(',3)') else {name}
if len(sounds) != 15:
    errors.append(f'sounds: {sorted(sounds)}')
for name in sounds:
    if not (ART.parent / f'Audio/Cave_Panel{name}.wav').exists() or not (CONTENT / f'Audio/Menu/Cave_Panel{name}.uasset').exists():
        errors.append(f'sound without a file or an import: {name}')
print('\n'.join(errors) if errors else f"SETTINGS_PAGE ok, {len(pieces)} pictures, {len(sounds)} sounds, {pose['total']} triangles")
raise SystemExit(bool(errors))
