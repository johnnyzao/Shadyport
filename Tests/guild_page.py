"""The key cabinet of the guild page: what the code copies from its sources must still match.

python Tests/guild_page.py
"""
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / 'Assets/Interface/Menu/Basement/Guild'
read = lambda path: (ROOT / path).read_text(encoding='utf-8')
pose = json.loads((ART / 'pose.json').read_text())
scene, page, spots = (read(f'Source/Shadyport/UI/Shadyport{n}') for n in ('MenuScene.cpp', 'GuildCabinet.cpp', 'GuildSpots.inl'))
builder = read('Tools/Menu/build_menu_basement.py')
numbers = lambda name, text: [float(v) for v in re.search(name + r'\(([-\d.,\s]+)\)', text)[1].split(',')]
value = lambda name, text: float(re.search(name + r'=([-\d.]+)', text)[1])
errors = []


def same(what, a, b, slack=.002):
    if len(a) != len(b) or any(abs(x - y) > slack for x, y in zip(a, b)):
        errors.append(f'{what}: {a} is not {b}')


same('Hinge', numbers('Hinge', scene), pose['hinge'])
same('Door and reach', [value('DoorOpen', scene), value('Reach', scene)], [pose['open'], pose['reach']])
place = re.search(r'CABINET, HINGE = V\(([^)]+)\), V\(([^)]+)\)', builder)
same('Cabinet in the level', numbers('Cabinet', scene), [float(v) for v in place[1].split(',')])
same('Hinge in the level', numbers('Hinge', scene), [float(v) for v in place[2].split(',')])
header = read('Source/Shadyport/UI/ShadyportGuildCabinet.h')
same('Written picture', [value('SheetWide', header), value('SheetHigh', header)], pose['sheet'])
# Pieces that can be written at the same time have their own place on the picture.
turns = [re.compile(p) for p in (r'(Invite|Squad|S\d|Note|Sent|Env|Blocked)$', r'(Start|NoteN|EnvN|BlockedN|F\d+)$', r'(E\d|Go|Bad)$', r'(Service|X\d)$')]
areas = {}
for name, frame, *_, x, y, w, h in (re.split(r',\s*', v) for v in re.findall(r'^GUILD_SPOT\((.+)\)$', spots, re.M)):
    areas[name] = [int(v) for v in (x, y, w, h)]
kind = lambda name: next((i for i, t in enumerate(turns) if t.match(name)), None)
names = list(areas)
for i, a in enumerate(names):
    x, y, w, h = areas[a]
    if x < 0 or y < 0 or x + w > pose['sheet'][0] or y + h > pose['sheet'][1]:
        errors.append(f'{a} leaves the picture')
    for b in names[i + 1:]:
        p, q, r, s = areas[b]
        if (kind(a) is None or kind(b) is None or kind(a) == kind(b)) and x < p + r and p < x + w and y < q + s and q < y + h:
            errors.append(f'{a} and {b} are written on the same place')
# Every piece that the menu moves is in the level, and every piece of the level is moved or stays.
tags = set(re.findall(r'TEXT\("Guild(\w+)"\)', scene)) | {'Body'}
pieces = {name[len('SM_Guild'):] for name in pose['triangles']}
if tags - {'Print'} != pieces:
    errors.append(f'pieces and tags: {sorted(tags ^ pieces)}')
# The recipe of a light page: Docs/Identity/Menu.md.
keys = pose['triangles']
hung = max(v for k, v in keys.items() if re.match(r'SM_Guild(Key|Officer)', k))
alone = ('Key', 'Officer', 'Leader', 'Blank', 'Fob')
fixed = lambda left_out: sum(v for k, v in keys.items() if not k[8:].startswith((*alone, 'PrintShut', *left_out)))
hub = fixed(('DoorNone', 'CardTape', 'PrintCard', 'PrintNone', 'PrintFobs', 'PrintEdit')) + keys['SM_GuildLeader'] + 4 * keys['SM_GuildBlank']
usual = hub + 3 * hung + 17 * keys['SM_GuildKey1']
if usual > 15000 or max(keys.values()) > 5000:
    errors.append(f'too many triangles: {usual} with a full panel')
CONTENT = ROOT / 'Content/Shadyport'
for name in [*keys, 'T_GuildSkin', 'T_GuildGrain', 'M_GuildSkin', 'M_GuildPrint', 'M_GuildPaint']:
    if not (CONTENT / f'Art/Menu/Basement/{name}.uasset').exists():
        errors.append(f'not imported and saved: {name}')
for name in set(re.findall(r'"(Cave_Guild\w+)"', page)):
    for take in (1, 2, 3):
        if not (ART.parent / f'Audio/{name}{take}.wav').exists() or not (CONTENT / f'Audio/Menu/{name}{take}.uasset').exists():
            errors.append(f'sound without a file or an import: {name}{take}')
print('\n'.join(errors) if errors else f'GUILD_PAGE ok, {len(areas)} written pieces, {usual} triangles with a full panel')
raise SystemExit(bool(errors))
