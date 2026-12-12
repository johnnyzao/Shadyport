"""FUGA · estudos de impacto. O Estalo de Lambda é a faixa fixa do ensaio."""
from functools import lru_cache
from pathlib import Path
import argparse
import json
import sys
import wave

import numpy as np
from scipy import signal
from scipy.io import wavfile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[4]))
from Assets.Armas.Estaleiro.Audio.Lambda import audicao, galeria_impactos, studio
from Tools.ecos_audio import entry

SR = 48000
STYLES = studio.STYLES
DELAY = round(.056 * SR)
ZONES = ('head', 'body')


@lru_cache(maxsize=None)
def raw(name):
    sr, pcm = wavfile.read(HERE / 'Impactos' / (name + '.wav'))
    assert sr == SR and pcm.ndim == 1
    return pcm.astype(float) / 32768


def sample_at(ms):
    return round(ms * SR / 1000)


def clip(name, speed, offset, decay, low, high):
    src = raw(name)
    axis = np.arange(sample_at(offset), len(src) - 1, speed)
    a = np.interp(axis, np.arange(len(src)), src)
    a = studio.filt(studio.filt(a, low, 'highpass'), high)
    a *= np.exp(-np.arange(len(a)) / sample_at(decay))
    a[:12] *= np.linspace(0, 1, 12)
    return studio.unit(a)


def make(style, zone, take):
    """Individual performances. Times and decay constants in milliseconds."""
    head = zone == 'head'
    length = (295, 430, 300, 360, 325)[style]
    x = np.zeros(sample_at(length))
    rng = np.random.default_rng(76300 + 100 * style + 10 * take + int(head))
    pitch = 1.019 if not take else .971

    def add(ms, samples, gain):
        studio.layer(x, ms / 1000, samples, gain)

    def hit(ms, name, rate, weight, decay, start=0, low=95, high=14600):
        jitter = rng.uniform(-.7, .7) if ms > 2 else 0
        add(ms + jitter, clip(name, pitch * rate, start, decay, low, high), weight)

    def weight(ms, start, end, fall, duration, level):
        # A soft, non-stationary membrane with short, inharmonic modes.
        y = studio.glide(start * pitch, end * pitch, fall / 1000, duration / 1000, .00042)
        z = studio.glide(start * 1.617, end * 1.49, fall * .00068, duration / 1000, .00038)
        add(ms, np.tanh(1.7 * (y + .24 * z)), level)

    def grains(ms, count, gap, gain, bright):
        for i in range(count):
            size = sample_at(rng.uniform(3, 10))
            noise = rng.normal(size=size)
            y = studio.filt(noise, rng.uniform(3400, 9200) if bright else rng.uniform(1200, 3400))
            y *= np.exp(-np.arange(size) / (size * .24))
            add(ms, studio.unit(y), gain * rng.uniform(.68, 1.1))
            ms += gap * rng.uniform(.3, 1.65)
            gain *= .81

    if style == 0:  # Seco
        if head:
            hit(0, 'fibre', 1.39, .87, 30, 8, 820)
            hit(1, 'snap', 1.14, .91, 24, 0, 510)
            hit(4, 'burst', 1.23, .72, 26, 6)
            weight(1, 890, 215, 3.8, 13, .32)
            hit(12, 'rip', 1.64, .50, 23, 3, 1400)
            grains(21, 5, 6, .30, True)
        else:
            hit(0, 'book', .90, .85, 37, 1, 60, 5700)
            hit(1, 'skin', .78, .68, 33, 0, 240, 5600)
            hit(9, 'rip', .96, .41, 28, 4, 570, 6050)
            weight(1, 280, 102, 8, 24, .45)
            grains(8, 4, 6, .16, False)
    elif style == 1:  # Peso
        if head:
            hit(0, 'spine', 1.78, .78, 40)
            hit(1, 'burst', .74, 1, 62, 9)
            hit(3, 'paper', 1.28, .71, 62, 42, 720)
            hit(18, 'rattle', .89, .55, 72, 37, 1400)
            hit(37, 'blade', .73, .20, 84, 19, 1100, 6200)
            weight(1, 510, 93, 7, 29, .45)
            grains(14, 7, 10, .35, True)
        else:
            hit(0, 'skin', .62, .83, 46, 1, 60, 5400)
            hit(3, 'thud', .71, 1, 64, 24, 55, 3900)
            hit(14, 'paper', .61, .32, 54, 46, 260, 3900)
            weight(2, 222, 68, 13, 39, .69)
            hit(38, 'book', .64, .32, 38, 0, 70, 2600)
    elif style == 2:  # Corte
        if head:
            hit(0, 'flick', 1.42, 1, 23, 15, 810)
            hit(0, 'skin', 1.46, .71, 23)
            hit(2, 'cut', 1.98, .62, 18, 163, 1180)
            hit(6, 'blade', 2.31, .45, 37, 5, 1260)
            weight(1, 1570, 258, 3.1, 9, .40)
            hit(34, 'tick', 1.59, .87, 18, 43, 1070)
            weight(34, 1280, 403, 2, 8, .26)
        else:
            hit(0, 'spine', 1.10, .99, 34, 0, 100, 5200)
            hit(2, 'blade', 1.28, .73, 24, 10, 340, 6200)
            weight(0, 440, 145, 5, 14, .47)
            hit(27, 'skin', .88, .53, 26, 1, 190, 4800)
            hit(29, 'drop', .88, .39, 35, 29, 100, 2800)
    elif style == 3:  # Crosta
        if head:
            hit(0, 'pocket', 1.18, .83, 67, 296, 590)
            hit(0, 'rip', 1.11, .83, 48, 4, 240)
            hit(2, 'tick', .93, .77, 34, 43, 500)
            hit(16, 'spin', 1.65, .60, 60, 19, 880)
            weight(0, 685, 168, 4, 16, .34)
            grains(2, 14, 6, .83, True)
            hit(36, 'pocket', 1.84, .64, 54, 242, 1680)
            grains(47, 9, 8, .47, True)
        else:
            hit(0, 'burst', .67, .83, 48, 10, 72, 4700)
            hit(1, 'spin', .80, .38, 74, 18, 320, 4200)
            hit(7, 'pocket', .71, .58, 44, 297, 150, 4600)
            weight(0, 343, 94, 6, 25, .48)
            grains(4, 10, 7, .47, False)
            hit(31, 'rattle', .79, .37, 38, 42, 460, 4100)
    else:  # Pulso
        if head:
            hit(0, 'tick', 1.83, .91, 22, 43)
            hit(1, 'paper', 2.18, .56, 23, 47, 1800)
            weight(0, 1100, 167, 3, 19, .40)
            t = studio.tline(.125)
            phase = 2*np.pi*(710*t + 19*(1 - np.exp(-t/.005)))
            zap = np.sin(phase + 2.2*np.sin(phase*1.52)) * np.exp(-t/.018)
            add(3, zap * (1 - np.exp(-t/.0004)), .35)
            hit(14, 'flick', 1.68, .47, 28, 15, 1350)
            grains(5, 6, 5, .45, True)
            add(22, studio.glide(2900, 1260, .0037, .017, .0011), .15)
            add(34, studio.glide(1440, 1840, .009, .019, .0025), .082)
        else:
            hit(0, 'drop', 1.22, .73, 30, 28, 80, 4600)
            hit(2, 'snap', .72, .46, 30, 1, 150, 3600)
            weight(0, 736, 95, 4.5, 24, .50)
            weight(11, 536, 121, 3.5, 10, .24)
            hit(11, 'blade', 1.32, .36, 34, 20, 200, 4700)
            grains(6, 5, 5, .24, False)
            weight(31, 354, 124, 6, 11, .26)

    studio.room(x, (.014, .029, .012, .018, .020)[style],
                (.086, .37, .07, .138, .163)[style], .075)
    return studio.master(x, .70 if head else .63, .164 if head else .135, 1.34)


def bank_from(approved, mixer=make):
    bank = {}
    for i, style in enumerate(STYLES):
        clips = bank[style] = approved.copy()
        for zone in ZONES:
            for take in (0, 1):
                clips[f'{zone}_{take}'] = entry(mixer(i, zone, take))
    bank['anterior'] = approved
    return bank


def export_wav(path, source):
    assert abs(source).max() < 1, path
    with wave.open(str(path), 'wb') as out:
        out.setparams((1, 2, SR, 0, 'NONE', 'not compressed'))
        out.writeframes(np.rint(source * 32768).astype('<i2').tobytes())


def audition(bank, out):
    montage = np.zeros(25 * SR)
    singles = {z: np.zeros(5 * SR) for z in ZONES}
    for i, style in enumerate(STYLES):
        def place(ms, name, take=0):
            p = 5 * i * SR + sample_at(ms)
            if name in ZONES:
                p += DELAY
            data = audicao.read_clip(bank[style], f'{name}_{take}', style)
            montage[p:p+len(data)] += data

        for zone, ms in zip(ZONES, [60, 790]):
            data = audicao.read_clip(bank[style], f'{zone}_0', style)
            p = i * SR + sample_at(65)
            singles[zone][p:p+len(data)] = data
            place(ms, zone)
        for ms, zone, take in ((1550, 'head', 0), (2390, 'body', 0),
                               (3440, 'body', 1), (3850, 'head', 1)):
            place(ms, 'shot0', take)
            place(ms, zone, take)
    export_wav(out / 'Impactos-25s.wav', montage)
    for z, label in zip(ZONES, ['Cabeca', 'Corpo']):
        export_wav(out / f'Impactos-{label}-5s.wav', singles[z])


def publish(base, out):
    if base and base.resolve() == out.resolve():
        raise ValueError('Usa uma cópia da galeria para preservar Lambda.')
    approved = (audicao.read_bank(base) if base else studio.render())['direto']
    write_gallery(out, approved, bank_from(approved), galeria_impactos.PROPOSTAS)


def write_gallery(out, approved, bank, proposals, more_sources=()):
    out.mkdir(parents=True, exist_ok=True)
    # Share the fixed takes once, including in file:// mode.
    changes = {style: {k: v for k, v in bank[style].items() if v != approved[k]}
               for style in STYLES}
    previous = {k: v for k, v in bank['anterior'].items() if v != approved[k]}
    js = ('const ESTALO=' + json.dumps(approved, separators=(',', ':')) +
          ';\nconst PARES=' + json.dumps(changes, separators=(',', ':')) +
          ';\nconst BANK=Object.fromEntries(Object.entries(PARES).map(([id,z])=>[id,{...ESTALO,...z}]));'
          '\nBANK.anterior={...ESTALO,...' + json.dumps(previous, separators=(',', ':')) + '};\n')
    (out / 'banco.js').write_text(js, encoding='utf-8')
    audition(bank, out)
    credits = ['FUGA · Impactos   /   48 kHz · PCM 16 bits · mono',
               'Os disparos, recargas e materiais são os do Estalo aprovado.',
               'Em cada par mudam head_0, head_1, body_0 e body_1. ' + proposals['anterior'][1] + '.',
               ' · '.join(f'{5*i} s {proposals[k][0]}' for i, k in enumerate(STYLES)) + '.',
               'Criação e mistura no estúdio Lambda do FUGA.']
    credits.extend((HERE / folder / 'README.md').read_text(encoding='utf-8-sig')
                   for folder in (*more_sources, 'Impactos', 'Samples', 'Foley'))
    text = '\n\n'.join(credits)
    (out / 'creditos.txt').write_text(text, encoding='utf-8')
    zip_js = (HERE / 'Galeria' / 'wavzip.js').read_text(encoding='utf-8')
    (out / 'wavzip.js').write_text('const zipInfo=' + json.dumps({'CREDITOS.txt': text})
                                  + ';\n' + zip_js, encoding='utf-8')
    galeria_impactos.montar(out, proposals)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--base', type=Path, help='Pasta opcional do banco Lambda original')
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    publish(args.base, args.out)
