"""The phone of the menu: what the code copies from its sources must still match.

python Tests/phone_page.py
"""
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / 'Assets/Interface/Menu/Basement/Phone'
read = lambda path: (ROOT / path).read_text(encoding='utf-8')
pose = json.loads((ART / 'pose.json').read_text())
scene, rules, page = read('Source/Shadyport/UI/ShadyportMenuScene.cpp'), read('Source/Shadyport/Gameplay/Heists/Missions/MissionRules.h'), read('Source/Shadyport/UI/ShadyportPhone.cpp')
numbers = lambda name: [float(v) for v in re.search(name + r'\(([-\d.,]+)\)', scene)[1].split(',')]
errors = []


def same(what, a, b, slack=.002):
    if len(a) != len(b) or any(abs(x - y) > slack for x, y in zip(a, b)):
        errors.append(f'{what}: {a} is not {b}')


same('Hook', numbers('Hook'), pose['hook'])
same('HookWay', numbers('HookWay'), [c - a - b for a, b, c in zip(pose['handset'], pose['hook'], pose['hook_lifted'])], .003)
same('Press', numbers('Press'), pose['press'])
same('Turned', numbers('Turned'), pose['turn_xyzw'])
pay = [int(v) for v in re.search(r'Credits\[\]=\{([\d,]+)\}', rules)[1].split(',')]
ink = json.loads((ART / 'ink.json').read_text())
same('Prizes written on the page', ink['pay'], [pay[i] for i in (1, 3, 2)])
same('Lockpicks written on the page', [ink['picks']], [int(re.search(r'Picks=(\d+)', rules)[1])])
# The recipe of a light page: Docs/Identity/Menu.md.
if pose['total'] > 15000 or max(pose['triangles'].values()) > 5000:
    errors.append(f"too many triangles: {pose['triangles']}")
CONTENT = ROOT / 'Content/Shadyport'
for name in [*pose['triangles'], *(f.stem for f in ART.glob('T_*.png'))]:
    if not (CONTENT / f'Art/Menu/Basement/{name}.uasset').exists():
        errors.append(f'not imported and saved: {name}')
for file in (ART.parent / 'Audio').glob('Cave_*.wav'):
    if not (CONTENT / f'Audio/Menu/{file.stem}.uasset').exists():
        errors.append(f'not imported and saved: {file.stem}')
imports = read('Tools/Menu/import_menu_sounds.py')
for name in set(re.findall(r'"(Cave_\w+)"', page)):
    if f'"{name}"' not in imports or not (ART.parent / 'Audio' / f'{name}.wav').exists():
        errors.append(f'sound without a file or an import: {name}')
print('\n'.join(errors) if errors else f"PHONE_PAGE ok, {pose['total']} triangles")
raise SystemExit(bool(errors))
