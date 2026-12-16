"""Prepara as fontes Contentor para o jogo. Precisa de fonttools e brotli.

O Slate não liga funções OpenType nem tem setas no Barlow. Aqui os algarismos
passam a ter todos a mesma largura, as setas são desenhadas e a altura da linha
fica centrada nas maiúsculas, para o texto assentar a meio dos botões.

    python Tools/build_fonts.py
"""
from pathlib import Path
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont

ROOT = Path(__file__).resolve().parent.parent
IN, OUT = ROOT / "Assets/Interface/Fontes", ROOT / "Content/Slate/Fonts"


def build(source, target, stroke):
    font = TTFont(IN / source)
    font.flavor = None
    gsub = font["GSUB"].table
    swaps = {}
    for record in gsub.FeatureList.FeatureRecord:
        if record.FeatureTag == "tnum":
            for index in record.Feature.LookupListIndex:
                for sub in gsub.LookupList.Lookup[index].SubTable:
                    swaps.update(getattr(sub, "ExtSubTable", sub).mapping)
    cmap = font.getBestCmap()
    digits = {code: swaps.get(cmap[code], cmap[code]) for code in map(ord, "0123456789")}

    # Arrow pointing right, centred on the capitals. The others are its turns.
    w, h, mid, half = 560, 230, 350, stroke / 2
    right = [(0, mid - half), (w - h, mid - half), (w - h, mid - h), (w, mid), (w - h, mid + h), (w - h, mid + half), (0, mid + half)]
    turns = {
        0x2192: lambda x, y: (x, y), 0x2190: lambda x, y: (w - x, 2 * mid - y),
        0x2191: lambda x, y: (w / 2 - (y - mid), mid - w / 2 + x), 0x2193: lambda x, y: (w / 2 + (y - mid), mid + w / 2 - x)}
    order = font.getGlyphOrder()
    for code, turn in turns.items():
        pen, name = TTGlyphPen(None), f"uni{code:04X}"
        points = [tuple(round(v) for v in turn(*p)) for p in reversed(right)]
        pen.moveTo(points[0])
        for point in points[1:]:
            pen.lineTo(point)
        pen.closePath()
        glyph = pen.glyph()
        if name not in order:
            order.append(name)
        font.setGlyphOrder(order)
        font["glyf"][name] = glyph
        glyph.recalcBounds(font["glyf"])
        font["hmtx"][name] = (w + 80, glyph.xMin)
        digits[code] = name
    for table in font["cmap"].tables:
        if table.isUnicode():
            table.cmap.update(digits)

    unit = font["head"].unitsPerEm
    cap = font["OS/2"].sCapHeight
    ascent, descent = round(unit * .6 + cap / 2), round(unit * .6 - cap / 2)
    font["hhea"].ascent, font["hhea"].descent, font["hhea"].lineGap = ascent, -descent, 0
    os2 = font["OS/2"]
    os2.sTypoAscender, os2.sTypoDescender, os2.sTypoLineGap = ascent, -descent, 0
    os2.usWinAscent, os2.usWinDescent = ascent, descent
    font.save(OUT / target)

    check = TTFont(OUT / target)
    cmap, widths = check.getBestCmap(), check["hmtx"]
    assert len({widths[cmap[ord(c)]][0] for c in "0123456789"}) == 1, "algarismos com larguras diferentes"
    missing = [c for c in "ãçéõâêôàáíóúÁÇÉÍÓÕÚÃ·—−×«»…ªº°‹›←→↑↓€" if ord(c) not in cmap]
    assert not missing, missing
    print(target, ascent, -descent, widths[cmap[ord("0")]][0])


build("Barlow-Medium.woff2", "Barlow-Medium.ttf", 84)
build("BarlowCondensed-Bold.ttf", "BarlowCondensed-Bold.ttf", 130)
