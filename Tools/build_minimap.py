"""Recolours the city charts for the minimap: python Tools/build_minimap.py [PortoGaia] [Marina].

Reads Assets/Interface/HUD/<City>Chart.png and writes <City>Mini.png beside it, in the greys of the hotbar.
Water stays transparent. Run it again after redoing a chart and import with Tools/import_hud.py -CityMini.
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter
from scipy import ndimage as nd

HUD = Path(__file__).resolve().parents[1] / 'Assets/Interface/HUD'
SCALE = 1.5
LAND, HOUSE, ROAD = ((92, 88, 92), .92), ((134, 129, 131), .95), ((232, 231, 228), 1)


def large(mask, least):
    labels, _ = nd.label(mask)
    size = np.bincount(labels.ravel())
    size[0] = 0
    return np.isin(labels, np.where(size > least)[0])


def build(city):
    hsv = np.asarray(Image.open(HUD / f'{city}Chart.png').convert('RGB').convert('HSV')).astype(float)
    hue, sat, val = hsv[..., 0] * 360 / 255, hsv[..., 1] / 255, hsv[..., 2] / 255
    water = large((hue > 172) & (hue < 200) & (sat > .42) & (val > .55), 20000)
    road = ~water & (hue > 222) & (hue < 262) & (sat > .06) & (sat < .36) & (val > .5)
    road = large(nd.binary_closing(nd.binary_opening(road, iterations=2), iterations=3), 1500)
    land = nd.binary_opening(~water, iterations=2)
    sand = (hue > 20) & (hue < 60) & (sat < .3) & (val > .6)
    green = (hue > 60) & (hue < 175) & (sat > .25)
    house = nd.binary_opening(land & ~nd.binary_dilation(road, iterations=2) & ~sand & ~green, iterations=2)
    height, width = water.shape
    size = (round(width * SCALE / 4) * 4, round(height * SCALE / 4) * 4)
    colour, alpha = np.zeros((size[1], size[0], 3)), np.zeros((size[1], size[0], 1))
    for mask, (rgb, opacity) in ((land, LAND), (house, HOUSE), (road, ROAD)):
        soft = Image.fromarray((mask * 255).astype('uint8')).resize(size, Image.BICUBIC).filter(ImageFilter.GaussianBlur(1.8))
        cover = np.clip((np.asarray(soft) / 255 - .5) * 4 + .5, 0, 1)[..., None] * opacity
        total = cover + alpha * (1 - cover)
        colour = (np.array(rgb) * cover + colour * alpha * (1 - cover)) / np.maximum(total, 1e-6)
        alpha = total
    # Land colour under the transparent water keeps the shore free of a dark fringe.
    colour = np.where(alpha > 0, colour, LAND[0])
    Image.fromarray(np.concatenate([colour, alpha * 255], 2).clip(0, 255).astype('uint8')).save(HUD / f'{city}Mini.png', optimize=True)
    print(city, size)


for name in sys.argv[1:] or ('PortoGaia', 'Marina'):
    build(name)
