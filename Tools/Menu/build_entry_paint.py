"""Stencil figures of the loading percentage on the bench: T_EntryPaint.png, 0 to 9 and % in cells of a 4 x 4 grid.

    python Tools/Menu/build_entry_paint.py

figures.json: outlines of Archivo Black in units of the capital height. Red is the paint, green the dark soft edge around it.
The numbers are those of M_EntryPaint in import_entry.py: a cell is 460 units, the figure starts at 40 and stands on 360.5.
"""
import json
from pathlib import Path

import cv2
import numpy as np

FOLDER = Path(__file__).resolve().parents[2] / 'Assets/Interface/Menu/Entry'
CELL, UNITS, CAP, LEFT, BASE, FINE = 256, 460, 380 * .688, 40, 360.5, 8
rng = np.random.default_rng(7)
sheet = np.zeros((4 * CELL, 4 * CELL, 3), np.uint8)
for index, (sign, q) in enumerate(json.loads((FOLDER / 'figures.json').read_text()).items()):
    big, scale = CELL * FINE, CELL * FINE / UNITS
    paint = np.zeros((big, big), np.uint8)
    cv2.fillPoly(paint, [np.round([((LEFT + x * CAP) * scale, (BASE - y * CAP) * scale) for x, y in ring]).astype(np.int32) for ring in q['c']], 255)
    if sign in '0689':    # the bridge that holds the middle of a stencil; this 4 is open already
        middle = (LEFT + q['w'] * CAP / 2) * scale
        paint[:, round(middle - 9 * scale):round(middle + 9 * scale)] = 0
    small = cv2.resize(paint, (CELL, CELL), interpolation=cv2.INTER_AREA).astype(np.float32) / 255
    edge = np.clip(cv2.GaussianBlur(small, (0, 0), 13 * CELL / UNITS) * 1.5, 0, 1) * .85
    wear = np.zeros((big // 2, big // 2), np.float32)
    for _ in range(380):
        x, y = rng.random(2) * big / 2
        cv2.circle(wear, (int(x), int(y)), int((.6 + rng.random() * rng.random() * 5) * scale / 2), float(rng.random() * .55), -1)
    small *= 1 - cv2.resize(wear, (CELL, CELL), interpolation=cv2.INTER_AREA)
    y, x = divmod(index, 4)
    sheet[y * CELL:(y + 1) * CELL, x * CELL:(x + 1) * CELL, 2] = np.round(small * 255)
    sheet[y * CELL:(y + 1) * CELL, x * CELL:(x + 1) * CELL, 1] = np.round(edge * 255)
cv2.imwrite(str(FOLDER / 'T_EntryPaint.png'), sheet)
print('ENTRY_PAINT', sheet.shape)
