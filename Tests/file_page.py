"""The police file of the menu: what the code copies from its sources must still match.

python Tests/file_page.py
"""
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / 'Assets/Interface/Menu/Basement/File'
CONTENT = ROOT / 'Content/Shadyport'
read = lambda path: (ROOT / path).read_text(encoding='utf-8')
pose = json.loads((ART / 'pose.json').read_text())
scene, page, table = read('Source/Shadyport/UI/ShadyportMenuSceneFile.cpp'), read('Source/Shadyport/UI/ShadyportPoliceFile.cpp'), read('Source/Shadyport/Core/ShadyportPortuguese.inl')
builder, rules = read('Tools/Menu/build_menu_basement.py'), read('Source/Shadyport/Core/ShadyportRecordRules.h')
numbers = lambda name, text: [float(v) for v in re.search(r'\b' + name + r'\(([-\d.,\s]+)\)', text)[1].split(',')]
value = lambda name, text: float(re.search(r'\b' + name + r'=([-\d.]+)', text)[1])
errors = []


def same(what, a, b, slack=.002):
    if len(a) != len(b) or any(abs(x - y) > slack for x, y in zip(a, b)):
        errors.append(f'{what}: {a} is not {b}')


same('Hinge', numbers('Hinge', scene), pose['hinge'])
same('Sheet', numbers('Sheet', scene), pose['sheet'])
same('Turn of the sheet', [value('SheetTurn', scene)], [pose['sheet_turn']])
lean = re.search(r'FOLDER, LEAN = V\(([^)]+)\), ([\d.]+)', builder)
same('Folder in the level', numbers('Folder', scene) + [value('Lean', scene)], [float(v) for v in lean[1].split(',')] + [float(lean[2])])
moving = set(re.findall(r'TEXT\("File(\w+)"\)', re.search(r'Tags\[\]=\{(.*?)\};', scene, re.S)[1]))
if moving != {n[len('SM_File'):] for n in pose['triangles']} - {'Back', 'Lighter'} | {'Under'}:
    errors.append(f'the menu does not find every moving piece: {sorted(moving)}')
# Paper and pictures have the same shape, so no letter is stretched.
sizes = [tuple(map(int, s)) for s in re.findall(r'\{(\d+),(\d+)\}', re.search(r'Sizes\[PictureCount\]=\{(.*)\};', page)[1])]
for name, (w, h), real in (('sheet', sizes[0], pose['sheet_size']), ('stamp', sizes[3], pose['stamp']), ('photo', sizes[4], pose['photo'])):
    if abs(w / h / (real[0] / real[1]) - 1) > .01:
        errors.append(f'the picture of the {name} has another shape')
# The 24 charges, in both languages, hiding something and nothing left open.
charges = re.findall(r'TEXT\("(.+?)"\)', re.search(r'Charges\[\]=\{(.*?)\};', page, re.S)[1])
order = re.search(r'enum ECharge : int\s*\{(.*?)ChargeCount', rules, re.S)[1]
if len(charges) != 24 or len(re.findall(r'\w+', order)) != 24:
    errors.append(f'{len(charges)} charges')
portuguese = dict(re.findall(r'^\{TEXT\("(.*?)"\),TEXT\("(.*?)"\)\},', table, re.M))
for text in charges:
    for words in (text, portuguese.get(text, '')):
        if not re.fullmatch(r'[^\[\]]*(\[[^\[\]]+\][^\[\]]*)+', words):
            errors.append(f'brackets or translation: {text!r} -> {words!r}')
for text in {*re.findall(r'Show\(TEXT\("(.+?)"\)\)', page), *re.findall(r'^\s+\{TEXT\("(.+?)"\),[A-Z]', page, re.M), *re.findall(r'TEXT\("(\w{3}##month)"\)', page), 'POLICE FILE', 'Previous sheet', 'Next sheet', 'Close'}:
    if text not in portuguese:
        errors.append(f'not translated: {text}')
# The typewriter and its licence travel together.
for name in ('CourierPrime-Bold.ttf', 'CourierPrime-LICENSE.txt'):
    if not (ROOT / 'Content/Slate/Fonts' / name).exists():
        errors.append(f'missing: {name}')
# The recipe of a light page: Docs/Identity/Menu.md.
if pose['total'] > 5000:
    errors.append(f"too many triangles: {pose['total']}")
for name in (*pose['triangles'], 'T_File', 'M_File', 'M_FileSteel', 'M_FilePage', 'M_FileSheet', 'M_FilePhoto', 'M_FileStamp'):
    if not (CONTENT / f'Art/Menu/Basement/{name}.uasset').exists():
        errors.append(f'not imported and saved: {name}')
for name in ('Cave_FileOpen', 'Cave_FileShut', 'Cave_FilePage'):
    if name not in page or not (ART.parent / f'Audio/{name}.wav').exists() or not (CONTENT / f'Audio/Menu/{name}.uasset').exists():
        errors.append(f'sound without a file, an import or a use: {name}')
print('\n'.join(errors) if errors else f"FILE_PAGE ok, {len(charges)} charges, {pose['total']} triangles")
raise SystemExit(bool(errors))
