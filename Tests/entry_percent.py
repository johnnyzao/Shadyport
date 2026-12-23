"""The percentage painted on the bench of the opening: it never goes back, never passes what has loaded and ends at 100 with the coin.

python Tests/entry_percent.py

The number is a copy of the one in AShadyportIntro::Step; the shader must have the same rail and the same rectangle as the code.
"""
import math
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
code = (ROOT / 'Source/Shadyport/UI/ShadyportIntro.cpp').read_text(encoding='utf-8')
recipe = (ROOT / 'Tools/Menu/import_entry.py').read_text(encoding='utf-8')
errors = []
units, cap = (float(re.search(what + r' = ([\d.]+)', code)[1]) for what in ('NameUnits', 'CapHeight'))
edge = -units * cap / 2
enter, start, finish = -.74, edge - .02, -edge + .045
for text in ('RollEnter = -.74, RollStart = NameEdge - .02, RollFinish = -NameEdge + .045',
             'FMath::Max(Count, FMath::Min(99, FMath::FloorToInt32(100 * FMath::Min<double>(Done, Way) + 1e-3)))'):
    if text not in code:
        errors.append('the code changed: ' + text)
a, b = (float(re.search(what + r'=(-?[\d.]+)', recipe[recipe.index('const float A='):])[1]) for what in ('A', 'B'))
if abs(a - start * 100) > .001 or abs(b - finish * 100) > .001:
    errors.append(f'the marks go from {a} to {b} and the coin from {start * 100:.4f} to {finish * 100:.4f}')
place = [float(v) for v in re.search(r'Paint->SetRelativeLocation\(FVector\((-?[\d.]+), 0', code).groups()]
size = [float(v) for v in re.search(r'Paint->SetRelativeScale3D\(FVector\(([\d.]+), ([\d.]+)', code).groups()]
if f'Local.x*{size[0]:.2f}'.replace('0.', '.') + f'{place[0]:g},Local.y*{size[1]:g}' not in recipe:
    errors.append('the rectangle of the shader is not the one of the code')


def play(load):
    x, v, count, t, seen = enter, 0., 0, 0., []
    while t < 60:
        done = load(t)
        full = done >= 1
        goal, pull, most = enter if t < .2 else start + (finish - start) * done, 9 if full else 5.2, 2.1 if full else 1.05
        v = max(-most, min(most, v + max(-9., min(9. if full else 5., pull * pull * (goal - x) - 2 * pull * v)) / 240))
        x += v / 240
        end = full and finish - x < .012
        count = 100 if end else max(count, min(99, math.floor(100 * min(done, (x - start) / (finish - start) + .006) + 1e-3)))
        seen.append((count, done))
        if end:
            return seen, t
        t += 1 / 240
    raise SystemExit('the coin never arrived')


loads = {'fast': lambda t: 1. if t > .6 else t, 'normal': lambda t: 1. if t > 4.9 else .98 * t / 4.9, 'slow': lambda t: 1. if t > 18 else .98 * t / 18,
         'stalled': lambda t: 1. if t > 9 else min(.75, t / 3), 'almost': lambda t: 1. if t > 12 else min(.98, t / 4), 'ready': lambda t: 1.}
for name, load in loads.items():
    seen, t = play(load)
    numbers = [n for n, _ in seen]
    if numbers != sorted(numbers):
        errors.append(name + ': the number goes back')
    if any(n > 100 * d + .01 for n, d in seen):
        errors.append(name + ': the number passes what has loaded')
    if numbers[-1] != 100 or 100 in numbers[:-1]:
        errors.append(name + ': 100 is not the arrival of the coin')
    print(f'{name}: 100 at {t:.2f} s, {len(set(numbers))} numbers, waits at {max(set(numbers), key=numbers.count)}')
print('ENTRY_PERCENT', 'OK' if not errors else '; '.join(errors))
raise SystemExit(bool(errors))
