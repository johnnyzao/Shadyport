"""The opening: the letters in the code must match the ones that were built, and the title must match its picture.

python Tests/entry_name.py
"""
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
code = (ROOT / 'Source/Shadyport/UI/ShadyportIntro.cpp').read_text(encoding='utf-8')
head = (ROOT / 'Source/Shadyport/UI/ShadyportIntro.h').read_text(encoding='utf-8')
name = json.loads((ROOT / 'Assets/Interface/Menu/Entry/letters.json').read_text())
row = lambda what: [float(v) for v in re.search(what + r'\[[^]]*\] = \{([^}]+)\}', code)[1].split(',')]
number = lambda what, text: float(re.search(what + r' = ([\d.]+)', text)[1])
errors = []
for what, mine, built in (('left edges', row('LetterX'), [q['x'] for q in name['l']]), ('widths', row('LetterW'), [q['w'] for q in name['l']]),
                          ('length', [number('NameUnits', code)], [name['w']])):
    if len(mine) != len(built) or any(abs(a - b) > .0002 for a, b in zip(mine, built)):
        errors.append(f'{what}: {mine} is not {built}')
art = (ROOT / 'Assets/Interface/Menu/Entry/T_EntryName.png').read_bytes()
size = [int.from_bytes(art[i:i + 4], 'big') for i in (16, 20)]
if size != [number('ArtWidth', head), number('ArtHeight', head)]:
    errors.append(f'title picture is {size}')
# The picture has 100 pixels per capital height.
if abs(size[0] - 2 * number('ArtMargin', head) - name['w'] * 100) > 1:
    errors.append('the title picture and the pieces have different lengths')
print('ENTRY_NAME', 'OK' if not errors else '; '.join(errors))
raise SystemExit(bool(errors))
