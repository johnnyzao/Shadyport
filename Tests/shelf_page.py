"""The shelf of the menu: what the code copies from its sources must still match.

python Tests/shelf_page.py
"""
import json
import re
from pathlib import Path

from PIL import ImageFont

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / 'Assets/Interface/Menu/Basement/Shelf'
CONTENT = ROOT / 'Content/Shadyport'
read = lambda path: (ROOT / path).read_text(encoding='utf-8')
pose = json.loads((ART / 'pose.json').read_text())
scene, page, table = read('Source/Shadyport/UI/ShadyportMenuSceneShelf.cpp'), read('Source/Shadyport/UI/ShadyportShelf.cpp'), read('Source/Shadyport/Core/ShadyportPortuguese.inl')
builder, art, rules = read('Tools/Menu/build_menu_basement.py'), (ART / 'build.py').read_text(encoding='utf-8'), read('Source/Shadyport/Core/ShadyportRecordRules.h')
errors = []

# Every object is where Blender left it.
order = re.findall(r'\w+', re.search(r'enum ETrophy : int \{(.*?)TrophyCount', rules)[1])
fixed = {'SM_ShelfBoards', 'SM_ShelfLabels', 'SM_ShelfMark'}
found = {}
for which, tag, at, long in re.findall(r'\{(\w+),TEXT\("(Shelf\w+)"\),\{([^}]+)\},([\d.]+),', scene):
    name = 'SM_' + tag
    found[which] = name
    if [float(v) for v in at.split(',')] != pose['at'].get(name):
        errors.append(f"{name} is at {at} and not at {pose['at'].get(name)}")
    if abs(float(long) - max(pose['size'].get(name, [0]))) > .01:
        errors.append(f'{name} has another size')
if {*found.values()} != {*pose['triangles']} - fixed or not {*found} <= {*order}:
    errors.append(f'objects of the scene: {sorted(found.values())}')
wall = [re.search(pattern, text)[1].replace(' ', '') for pattern, text in ((r'Wall\(([^)]+)\)', scene), (r'SHELF = V\(([^)]+)\)', builder))]
if wall[0] != wall[1]:
    errors.append(f'the wall is {wall}')
# One entry of the page for each object, in the saved order. Only the ones with a model have a name and a label.
entries = re.findall(r'^        \{(?:TEXT\("([^"]+)"\)|(nullptr)),', re.search(r'const FPiece Pieces\[\]=\{(.*?)\n    static_assert', page, re.S)[1], re.M)
if len(entries) != len(order):
    errors.append(f'{len(entries)} entries for {len(order)} objects')
named = {order[i] for i, (name, _) in enumerate(entries) if name}
if named != {*found}:
    errors.append(f'with a name and no model, or the other way round: {sorted(named ^ {*found})}')
labels = {int(i) for i in re.findall(r'(\d+): \(', re.search(r'TAPE = \{(.*?)\}\n', art)[1])} | {2}
if {order[i] for i in labels} != named:
    errors.append('the labels are not those of the objects')
# Everything written on the page has a translation.
portuguese = dict(re.findall(r'^\{TEXT\("(.*?)"\),TEXT\("(.*?)"\)\},', table, re.M))
skip = r'Cave_\w+|Drum_\w+|SHADYPORT.*|RenderOffscreen|Seen|Shelf|PoliceFile|Page|, |[ |]|%d %s|A D|[EF]|Esc'
for text in {*re.findall(r'TEXT\("(.+?)"\)', page), 'SHELF', 'Burn the file'}:
    if not re.fullmatch(skip, text) and text not in portuguese:
        errors.append(f'not translated: {text}')
    if text in portuguese and text.count('|') != portuguese[text].count('|'):
        errors.append(f'other lines in the translation: {text}')
# The names of the bar fit in both languages.
menu = read('Source/Shadyport/UI/ShadyportMenu.h')
value = lambda name: float(re.search(r'\b' + name + r' = ([\d.]+)', menu)[1])
rows = re.findall(r'TEXT\("(.+?)"\)', re.search(r'Names\[Count\] = \{(.*?)\};', menu, re.S)[1])
fonts = ROOT / 'Content/Slate/Fonts'
title, label = (ImageFont.truetype(str(fonts / file), 1000) for file in ('ArchivoBlack.ttf', 'BarlowCondensed-Bold.ttf'))
for words in (rows, [portuguese.get(row, row) for row in rows]):
    wide = value('BarGap') * (len(words) - 1) + title.getlength(words[0]) * value('FirstPx') / 1000 + sum(label.getlength(w) for w in words[1:]) * value('RowPx') * 1.12 / 1000
    if wide > value('Right') - value('Edge'):
        errors.append(f'the bar is {wide:.0f} wide: {words}')
# The recipe of a light page: Docs/Identity/Menu.md.
if pose['total'] > 15000 or max(pose['triangles'].values()) > 5000:
    errors.append(f"too many triangles: {pose['total']}")
for name in (*pose['triangles'], 'T_ShelfThings', 'T_ShelfThingsRelief', 'T_ShelfBoards', 'T_ShelfBoardsRelief', 'T_ShelfMark', 'M_ShelfThings', 'M_ShelfBoards', 'M_ShelfLabels', 'M_ShelfMark'):
    if not (CONTENT / f'Art/Menu/Basement/{name}.uasset').exists():
        errors.append(f'not imported and saved: {name}')
for name in ('Take', 'Glass', 'Metal', 'Wood', 'Lighter'):
    name = 'Cave_Shelf' + name
    if name not in page or not (ART.parent / f'Audio/{name}.wav').exists() or not (CONTENT / f'Audio/Menu/{name}.uasset').exists():
        errors.append(f'sound without a file, an import or a use: {name}')
print('\n'.join(errors) if errors else f"SHELF_PAGE ok, {len(found)} objects, {pose['total']} triangles, bar {wide:.0f}")
raise SystemExit(bool(errors))
