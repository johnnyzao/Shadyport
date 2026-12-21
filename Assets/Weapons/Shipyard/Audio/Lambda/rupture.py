"""FUGA · Impactos 02. Misturas originais de fruta, tecido e matéria quebradiça."""
from functools import lru_cache
import argparse
import json
from pathlib import Path
import sys

import numpy as np
from scipy import signal
from scipy.io import wavfile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[4]))
from Assets.Weapons.Shipyard.Audio.Lambda import impacts, studio

PAIRS = {
    'direto': ('Rutura', 'Estalo húmido e pancada curta'),
    'cinema': ('Pressão', 'Rebentamento grave, com cauda'),
    'arcade': ('Rasgo', 'Fibras a partir e tecido rasgado'),
    'pop': ('Polpa', 'Salpicos densos e som abafado'),
    'neon': ('Bruto', 'Quebra dupla e impacto pesado'),
    'anterior': ('Anterior', 'Seco da galeria anterior'),
}
SR = 48000


@lru_cache(maxsize=None)
def raw(name):
    for folder in ('Pulp', 'Fabric', 'Foley', 'Samples'):
        p = HERE / folder / (name + '.wav')
        if not p.exists():
            continue
        rate, samples = wavfile.read(p)
        x = samples.astype(float)
        if x.ndim > 1:
            x = x.mean(axis=1)
        if rate != SR:
            x = signal.resample_poly(x, SR, rate)
        return x / np.abs(x).max()
    raise ValueError(name)


def layer(name, speed, start, length, low, high, decay):
    x = raw(name)
    offset = round(48 * start)
    # Downsample only after reducing any energy above the new Nyquist frequency.
    if speed > 1:
        x = studio.filt(x, 21000 / speed)
    a = offset + np.arange(round(length * 48)) * speed
    y = np.interp(a, np.arange(len(x)), x, right=0)
    y = studio.filt(studio.filt(y, low, 'highpass'), high)
    fade = min(round(len(y) * .28), 840)
    y[:14] *= np.linspace(0, 1, 14)
    y[-fade:] *= np.linspace(1, 0, fade) ** 2
    y *= np.exp(-np.arange(len(y)) / (48 * decay))
    # Match the most energetic 12 ms of the performance, avoiding isolated spikes.
    win = 576
    sq = np.r_[0., np.cumsum(y*y)]
    level = np.sqrt(np.max(sq[win:] - sq[:-win]) / win)
    assert level > 1e-6, (name, start)
    return np.tanh(y / (level * 3.2))


def make(style, zone, take):
    head = zone == 'head'
    seconds = (.49, .60, .46, .55, .54)[style] if head else (.32, .42, .30, .36, .39)[style]
    dst = np.zeros(round(seconds * SR))
    rng = np.random.default_rng(128 + style * 7 + 2 * take + int(head))

    def put(ms, name, rate, level, decay, low=65, high=15500, start=0, length=None):
        if take and ms > 3:
            ms += rng.uniform(-1.5, 2.8)
        speed = rate * rng.uniform(.98, 1.025) * (1 if take == 0 else .954)
        size = min(len(dst)/48 - ms, length or decay * 3.5)
        y = layer(name, speed, start, size, low, high, decay)
        studio.layer(dst, ms / 1000, y, level)

    def spatter(begin, end, amount, gain, speed=1):
        # Slice the recorded liquid into uneven clusters, with a different rhythm on take 2.
        for j in range(amount):
            f = (j + rng.random()) / amount
            ms = begin + (end - begin) * f**1.5
            name = rng.choice(['splash','chips','squirt','paste','pulp','juicy'])
            put(ms, name, speed*rng.uniform(.72, 1.81), gain*(1-f*.82)*rng.uniform(.65, 1),
                rng.uniform(10, 27), 420, 13600, rng.uniform(0, 90), rng.uniform(23, 58))

    def bass(ms, name, pitch, level, duration, cutoff):
        put(ms, name, pitch, level, duration, 47, cutoff)

    if head:
        if style == 0:
            # Close pop, simultaneous fracture, then a clearly separate spray.
            put(0, 'cloth2', 1.23, .79, 16, 580)
            put(1, 'chips', .91, 1.07, 56, 240)
            put(3, 'burst', 1.15, 1.05, 78, 105)
            put(8, 'rip', 1.76, .78, 67, 490)
            bass(0, 'thump', .75, .88, 34, 660)
            put(25, 'pulp', 1.29, .81, 103, 390)
            put(40, 'squirt', 1.58, .50, 93, 560)
            spatter(30, 233, 13, .52)
        elif style == 1:
            # Slower and wider. Keep an edge above the compressed low-mid layer.
            put(0, 'cloth34', .84, .85, 38)
            bass(1, 'cloth4', .49, .92, 63, 710)
            put(0, 'compression', 1.15, .95, 31, 470)
            put(9, 'burst', .63, 1.23, 122)
            put(11, 'bubble', .84, .75, 96, 235)
            put(36, 'crushed', .90, .64, 149, 430)
            put(62, 'rip', .84, .38, 148, 230)
            spatter(44, 315, 13, .54, .82)
        elif style == 2:
            put(0, 'cloth7', 1.15, .54, 17, 1000)
            put(0, 'rip', 1.47, 1.11, 64, 310)
            put(2, 'compression', 1.66, .90, 39)
            put(3, 'chips', 1.47, .77, 41)
            bass(0, 'cloth6', .91, .69, 26, 860)
            put(18, 'crushed', 1.79, .84, 76, 1950)
            put(23, 'squirt', 1.11, .75, 60, 260)
            put(53, 'splash', .96, .54, 68, 960)
            put(38, 'pulp', 1.09, .66, 76, 550)
            spatter(18, 190, 11, .48, 1.17)
        elif style == 3:
            put(0, 'thump', 1.56, .89, 32)
            put(0, 'juicy', 1.07, .97, 88, 145)
            put(2, 'burst', 1.46, 1.11, 71)
            put(4, 'paste', .91, 1.14, 123, 195)
            put(9, 'pulp', 1.37, .88, 132, 330)
            put(33, 'bubble', 1.15, .63, 110, 340)
            put(68, 'splash', .85, .58, 114, 1100)
            spatter(15, 265, 22, .60)
        else:
            put(0, 'cloth37', 1.12, .68, 21, 230)
            put(0, 'chips', 1.20, .86, 37, 220)
            put(1, 'squirt', 1.72, .87, 42, 640)
            bass(1, 'cloth5', .60, .90, 42, 690)
            put(21, 'cloth40', .78, .67, 33, 325)
            put(24, 'burst', .92, 1.28, 94)
            put(29, 'crushed', 1.32, .71, 86, 880)
            put(52, 'paste', 1.45, .60, 104, 170)
            put(44, 'compression', 1.28, .62, 76, 315)
            spatter(27, 242, 14, .50, .9)
    else:
        # Keep the trunk recognisable on small speakers through cloth and low midrange.
        cloth = ('cloth5','cloth26','cloth24','cloth27','cloth6')[style]
        bass(0, cloth, (.83, .69, 1.08, .68, .74)[style], (.89, .60, .87, .92, .57)[style],
             (38, 66, 27, 46, 49)[style], (1400, 1000, 2250, 880, 1160)[style])
        if style == 0:
            put(0, 'thump', .82, .76, 28, 80, 3800)
            put(2, 'compression', .87, .73, 47, 300, 6100)
            put(11, 'crushed', 1.24, .45, 54, 660, 6100)
            put(20, 'cloth', 1.6, .30, 47, 520, 4600)
        elif style == 1:
            put(1, 'cloth4', .94, .36, 27, 275, 3020)
            put(3, 'compression', .62, .68, 51, 60, 2670)
            put(5, 'juicy', .80, .83, 87, 136, 3700)
            put(16, 'crushed', .82, .45, 86, 540, 3970)
            bass(11, 'thump', .61, .61, 43, 510)
            put(28, 'cloth', .90, .28, 57, 380, 2400)
        elif style == 2:
            put(0, 'cloth24', .91, .78, 23, 255, 6350)
            put(2, 'rip', 1.83, .81, 33, 350, 7100)
            put(6, 'thump', 1.07, .69, 24, 58, 2950)
            put(14, 'crushed', 1.69, .66, 50, 450, 5500)
            put(10, 'paste', 1.51, .38, 33, 155, 4850)
        elif style == 3:
            put(1, 'juicy', .85, .78, 60, 105, 4300)
            put(3, 'compression', .89, .64, 43, 210, 5100)
            put(12, 'paste', 1.04, .52, 63, 230, 4500)
            put(30, 'squirt', .96, .28, 38, 670, 4400)
        else:
            put(0, 'cloth34', 1.01, .59, 18, 300, 4100)
            put(3, 'thump', .75, .92, 44, 60, 2030)
            put(6, 'burst', .68, .89, 49, 142, 4250)
            put(21, 'rip', 1.20, .58, 60, 365, 4160)
            put(24, 'cloth27', .77, .31, 26, 82, 2800)
            put(33, 'cloth', 1.16, .40, 51, 340, 4800)

    studio.room(dst, (.014,.034,.010,.017,.024)[style], (.10,.30 if head else .125,.065,.09,.18 if head else .095)[style], .082)
    return studio.master(dst, .70 if head else .64, .163 if head else .144, 1.32)


def publish(out, base):
    if out.resolve() == base.resolve():
        raise ValueError('Preserva a galeria anterior.')
    ref = base / 'bank.js'
    if ref.is_file():
        lines = ref.read_text(encoding='utf-8-sig').splitlines()
        fixed, previous = [json.loads(line.split('=', 1)[1][:-1]) for line in lines[:2]]
        seco = previous['direto']
    else:
        fixed = studio.render()['direto']
        seco = impacts.bank_from(fixed)['direto']
    bank = impacts.bank_from(fixed, mixer=make)
    bank['anterior'] = {**fixed, **seco}
    impacts.write_gallery(out, fixed, bank, PAIRS, ('Pulp', 'Fabric'))
    with (out / 'echoes.css').open('a', encoding='utf-8') as sheet:
        sheet.write("""
#playlist button{grid-template-columns:37px 70px minmax(0,1fr) 16px}
#playlist span{line-height:1.15}
#duo select{font-family:inherit}
@media(max-width:415px){
 #playlist button{grid-template-columns:29px 59px minmax(0,1fr) 13px;gap:4px;padding:8px 6px}
 #playlist span{font-size:12px}
 #listen{max-height:92dvh;overflow-y:auto}
}
""")
    for name in ('index.html', 'gallery.js'):
        path = out / name
        contents = path.read_text(encoding='utf-8')
        for old, new in (('FUGA · Impactos', 'FUGA · Impactos 02'),
                         ('<small>Impactos</small>', '<small>Rutura</small>'),
                         ('Fibra e rasgo curto', PAIRS['direto'][1]),
                         ('recupera os impactos originais do Estalo', 'recupera o par Seco do primeiro estudo'),
                         ('FUGA-Impactos-', 'FUGA-Impactos-02-')):
            contents = contents.replace(old, new)
        path.write_text(contents, encoding='utf-8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--base', type=Path, default=HERE.parents[4] / 'output/impactos-1212/galeria')
    parser.add_argument('--out', type=Path, default=HERE.parents[4] / 'output/ruptura-1212/galeria')
    args = parser.parse_args()
    publish(args.out, args.base)
