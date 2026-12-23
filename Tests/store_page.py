"""The hard case of the store page: what the code copies from its sources must still match.

python Tests/store_page.py
"""
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / 'Assets/Interface/Menu/Basement/Store'
read = lambda path: (ROOT / path).read_text(encoding='utf-8')
pose, ink = json.loads((ART / 'pose.json').read_text()), json.loads((ART / 'ink.json').read_text(encoding='utf-8'))
scene, header, page, spots = (read(f'Source/Shadyport/UI/Shadyport{n}') for n in ('MenuSceneStore.cpp', 'StoreCase.h', 'StoreCase.cpp', 'StoreSpots.inl'))
builder, table = read('Tools/Menu/build_menu_basement.py'), read('Source/Shadyport/Core/ShadyportPortuguese.inl')
numbers = lambda name, text: [float(v) for v in re.search(name + r'\(([-\d.,\s]+)\)', text)[1].split(',')]
value = lambda name, text: float(re.search(name + r'=([-\d.]+)', text)[1])
errors = []


def same(what, a, b, slack=.002):
    if len(a) != len(b) or any(abs(x - y) > slack for x, y in zip(a, b)):
        errors.append(f'{what}: {a} is not {b}')


same('Lid, tag and struts', [n for k in ('LidHinge', 'TagRest', 'StrutFoot', 'StrutHead') for n in numbers(k, scene)],
     [*pose['lid'], *pose['tag'], *pose['strut'][0], *pose['strut'][1]])
same('Angle of the lid', [value('LidOpen', scene)], [pose['open']])
rests = re.search(r'Rests\[\]=\{(.+)\};', scene)[1]
same('Weapons', [float(v) for v in re.findall(r'-?[\d.]+', rests)], [v for one in pose['weapon'] for v in one])
place = re.search(r'BENCH, SKEW = V\(([^)]+)\), ([\d.]+)', builder)
same('Case in the level', [float(v) for v in (*place[1].split(','), place[2])], [*numbers('Bench', scene), value('Skew', scene)])
same('Written picture', [value('SheetWide', header), value('SheetHigh', header)], pose['sheet'])
# Sheets that are in the case at the same time have their own place on the picture.
tabs = {'Finishes': r'Tab\d|Plate\d|Tag', 'Offers': r'Tab\d|Offer\d|Card|Tag', 'Credits': r'Tab\d|Want|Exact|Origins|Pack\d',
        'Collection': r'Tab\d|Mini\d|Sets|Tag', 'Receipts': r'Tab\d|List|Slip'}
areas = {}
for line in re.findall(r'^\s*STORE_SPOT\((.+)\)$', spots, re.M):
    name, *rest = re.split(r',\s*', line)
    areas[name] = [int(v) for v in rest[-4:]]
for name, (x, y, w, h) in areas.items():
    if x < 0 or y < 0 or x + w > pose['sheet'][0] or y + h > pose['sheet'][1]:
        errors.append(f'{name} leaves the picture')
    if x + w > 2032 and y < 10:
        errors.append(f'{name} covers the colour of the rivets')
for tab, names in tabs.items():
    here = [n for n in areas if re.fullmatch(names, n)]
    for i, a in enumerate(here):
        x, y, w, h = areas[a]
        for b in here[i + 1:]:
            p, q, r, s = areas[b]
            if x < p + r and p < x + w and y < q + s and q < y + h:
                errors.append(f'{tab}: {a} and {b} are written on the same place')
missing = set(areas) - {n for names in tabs.values() for n in areas if re.fullmatch(names, n)}
if missing:
    errors.append(f'sheets of no page: {sorted(missing)}')
# Every piece that the menu moves is in the level, in the order of the parts.
pieces = {'Store' + name[len('SM_Store'):] for name in pose['triangles']}
tags = re.findall(r'TEXT\("(Store\w+)"\)', re.search(r'Parts\[\]=\{(.+?)\};', scene, re.S)[1])
if set(tags) != pieces or len(tags) != len(pieces):
    errors.append(f'pieces and tags: {sorted(set(tags) ^ pieces)}')
# The pencil has every note in both languages.
for note in ('payment declined', 'payment pending', 'not eligible', 'already owned', 'unavailable'):
    local = re.search(r'\{TEXT\("' + note + r'"\),TEXT\("([^"]+)"\)\}', table)
    for word in (note, local and local[1]):
        if word not in ink['words']:
            errors.append(f'the pencil cannot write {word!r}')
# The recipe of a light page: Docs/Identity/Menu.md.
if max(pose['triangles'].values()) > 5000 or max(pose['page'].values()) > 15000:
    errors.append('too many triangles')
CONTENT = ROOT / 'Content/Shadyport'
for name in [*pose['triangles'], 'T_StoreSkin', 'T_StoreArt', 'M_StoreSkin', 'M_StorePrint']:
    if not (CONTENT / f'Art/Menu/Basement/{name}.uasset').exists():
        errors.append(f'not imported and saved: {name}')
cues = set(re.findall(r'Cue\([^;]*?TEXT\("([A-Z]\w+)"\)', page)) | set(re.findall(r'\? TEXT\("(\w+)"\) : TEXT\("(Pencil)"\)', page)[0])
for name in cues:
    for take in (1, 2, 3):
        file = f'Cave_Store{name}{take}'
        if not (ART.parent / f'Audio/{file}.wav').exists() or not (CONTENT / f'Audio/Menu/{file}.uasset').exists():
            errors.append(f'sound without a file or an import: {file}')
print('\n'.join(errors) if errors else f'STORE_PAGE ok, {len(areas)} written sheets, {len(cues)} sounds, {max(pose["page"].values())} triangles at most without the weapon')
raise SystemExit(bool(errors))
