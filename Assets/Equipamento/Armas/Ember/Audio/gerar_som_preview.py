"""Ember · sons da preview shadyport-ember-01. Corre a partir da raiz do Shadyport.

Disparo: cinco interpretações das duas tomadas do ElevenLabs (Ember_Disparo_EL_A/B.wav, ver PROMPTS.md).
Disparo a vazio: ainda PROVISÓRIO, sintetizado (ruído filtrado e ressonâncias amortecidas). As sínteses antigas
do disparo ficam em shot_sintese() e em Provisorio/. Recarga: Direto 06 e a seleção aprovada (02-brasa).
Impactos: Estalo e Polpa aprovados (Impactos02/banco.js); contactos sem gravação própria são aproximações.
"""
import base64, io, json, re, sys, zipfile
from pathlib import Path
import numpy as np
import pyloudnorm as pyln
from scipy.io import wavfile
from scipy.signal import butter, sosfilt, resample_poly

ROOT = next(d for d in Path(__file__).resolve().parents if (d / 'Shadyport.uproject').exists())
OUT = ROOT / '.runtime/previews/shadyport-ember-01/som'
OUT.mkdir(parents=True, exist_ok=True)
SR = 48000
rng = np.random.default_rng(1218)
meter = pyln.Meter(SR, block_size=0.1)

def t(n): return np.arange(int(n * SR)) / SR
def bp(x, lo, hi, o=2): return sosfilt(butter(o, [lo, hi], 'band', fs=SR, output='sos'), x)
def lp(x, f, o=2): return sosfilt(butter(o, f, 'low', fs=SR, output='sos'), x)
def hp(x, f, o=2): return sosfilt(butter(o, f, 'high', fs=SR, output='sos'), x)
def env(n, a, d): x = t(n); return np.minimum(1, x / max(a, 1e-4)) * np.exp(-np.maximum(0, x - a) / d)
def place(buf, x, at, g=1.):
    i = int(at * SR); buf[i:i + len(x)] += g * x[:max(0, len(buf) - i)]
def click(f0, f1, dec, n=.04):
    return bp(rng.standard_normal(int(n * SR)), f0, f1, 3) * env(n, .0004, dec)
def thump(f, dec, n=.2):
    x = t(n); return np.sin(2 * np.pi * f * x * (1 + .25 * np.exp(-x / .01))) * env(n, .001, dec)
def fade(x, ms=4):
    k = int(ms * SR / 1000); x[-k:] *= np.linspace(1, 0, k); return x
def norm(x, peak_db=-3.):
    return x / (np.abs(x).max() + 1e-9) * 10 ** (peak_db / 20)

HERE = Path(__file__).resolve().parent
def take(k):
    sr, x = wavfile.read(HERE / f'Ember_Disparo_EL_{k}.wav'); return x.astype(np.float64) / 32768
def tail(x, start, end):
    """Apaga a cauda entre start e end (s): termina antes do gesto seguinte, como pede a identidade."""
    x = x[:int(end * SR)].copy(); n0 = int(start * SR); x[n0:] *= np.linspace(1, 0, len(x) - n0) ** 2; return x

def shot(kind):
    A, B = take('A'), take('B')
    if kind == 'direto':     # tomada B tal como veio: seca, ferrolho aos 50 ms; corta o tique solto dos 120 ms
        b = tail(B, .095, .200)
    elif kind == 'cinema':   # tomada A, corpo grave inteiro e primeiras reflexões curtas
        b = tail(A, .200, .320); d = b.copy()
        for dl, g in [(.011, .20), (.019, .14), (.027, .10), (.041, .07)]: place(b, lp(d, 3000), dl, g)
    elif kind == 'polpa':    # B mais redonda: graves para a frente, ferrolho abafado
        b = tail(B, .095, .200); b = lp(b, 2400, 2) + 1.2 * lp(b, 220, 2)
    elif kind == 'trinco':   # B com o metal do ferrolho em evidência (agudos somados a partir dos 40 ms)
        b = tail(B, .095, .200); h = hp(b, 2200, 2); h[:int(.04 * SR)] = 0; b = b + h
    elif kind == 'camurca':  # A suave e curta: sem o estalido agudo, cauda fora aos 180 ms
        b = tail(A, .110, .180); b = bp(b, 120, 3200, 2)
    return fade(norm(b))

def shot_sintese(kind):
    b = np.zeros(int(.30 * SR))
    puff = rng.standard_normal(int(.08 * SR)) * env(.08, .0006, .012)
    if kind == 'direto':
        place(b, lp(puff, 2600, 3), 0); place(b, thump(118, .035), 0, .55)
        place(b, click(1800, 4200, .006), .021, .55); place(b, click(1500, 3500, .007), .068, .35)
    elif kind == 'cinema':
        place(b, lp(puff, 2200, 3), 0); place(b, thump(62, .09, .3), 0, .9); place(b, thump(118, .035), 0, .5)
        place(b, click(1600, 3800, .007), .021, .45); place(b, click(1400, 3200, .008), .068, .3)
        dry = b.copy()
        for d, g in [(.011, .22), (.019, .16), (.027, .12), (.041, .08)]: place(b, lp(dry, 3000), d, g)
    elif kind == 'polpa':
        place(b, lp(puff, 900, 4) * 1.6, 0); place(b, thump(96, .05), 0, .8)
        place(b, lp(click(900, 2600, .010), 2000), .022, .45); place(b, lp(click(800, 2200, .010), 1800), .07, .3)
    elif kind == 'trinco':
        place(b, lp(puff, 2400, 3), 0, .7); place(b, thump(130, .025), 0, .4)
        place(b, click(2200, 5200, .005), .019, .9); place(b, click(2600, 5600, .003), .031, .45)
        place(b, click(1900, 4600, .006), .066, .7)
    elif kind == 'camurca':
        place(b, bp(puff, 300, 1800, 2) * 1.4, 0); place(b, thump(105, .03), 0, .45)
        place(b, lp(click(1200, 3000, .009), 2400), .024, .4)
        place(b, bp(rng.standard_normal(int(.05 * SR)), 500, 2000) * env(.05, .004, .012) * .25, .03)
    return fade(norm(b))

def dry(kind):
    b = np.zeros(int(.22 * SR))
    tick = {'direto': (1600, 3800, .005, .55), 'cinema': (1300, 3200, .007, .5), 'polpa': (800, 2200, .009, .6),
            'trinco': (2400, 5600, .004, .8), 'camurca': (1000, 2600, .008, .45)}[kind]
    place(b, click(700, 1800, .006) * .25, 0)                     # dedo e gatilho
    place(b, click(*tick[:3]), .045, tick[3])                    # martelo
    place(b, thump(220 if kind != 'cinema' else 150, .012, .08), .045, .25)
    if kind == 'cinema':
        d0 = b.copy(); place(b, lp(d0, 2500), .013, .18)
    return fade(norm(b, -6.))

def write(name, x):
    x = np.clip(x, -1, 1); wavfile.write(OUT / name, SR, (x * 32767).astype('<i2'))
    return {'file': 'som/' + name, 'samples': len(x), 'ms': round(len(x) / SR * 1000), 'peak_db': round(20 * np.log10(np.abs(x).max() + 1e-9), 1),
            'lufs': round(float(meter.integrated_loudness(np.r_[x, np.zeros(int(.4 * SR))])), 1)}

def read_wav(data):
    sr, x = wavfile.read(io.BytesIO(data)); x = x.astype(np.float64) / 32768
    if x.ndim > 1: x = x.mean(1)
    if sr != SR: x = resample_poly(x, SR, sr)
    return x

man = {'proposals': {}, 'reference': {}, 'impacts': {}}
NAMES = {'direto': 'Direto', 'cinema': 'Cinema', 'polpa': 'Polpa', 'trinco': 'Trinco', 'camurca': 'Camurça'}
sel = zipfile.ZipFile(ROOT / 'Docs/Identidade/SomArmas/FUGA-Recargas-Selecao.zip')
dire = zipfile.ZipFile(ROOT / 'Docs/Identidade/SomArmas/FUGA-Recargas-Direto.zip')
selnames = {n.split('/')[0].lower().replace('ç', 'c').replace('+�', 'c'): n for n in sel.namelist() if n.endswith('02-brasa.wav')}
for k, title in NAMES.items():
    if k == 'direto': rel = dire.read('02-brasa.wav')
    else: rel = sel.read([n for key, n in selnames.items() if key.startswith(k[:4])][0])
    man['proposals'][k] = {'title': title, 'shot': write(f'disparo-{k}.wav', shot(k)), 'dry': write(f'vazio-{k}.wav', dry(k)),
                           'reload': write(f'recarga-{k}.wav', read_wav(rel))}
    if k == 'direto': (OUT / 'recarga-direto.wav').write_bytes(rel)  # Direto 06 aprovado: bytes originais, amostra a amostra

# Banco aprovado do Impactos02: disparo Estalo da Brasa (versão anterior) e impactos.
s = (ROOT / 'Docs/Identidade/Impactos02/banco.js').read_text(encoding='utf-8')
a, b = s.index('const PARES'), s.index('const BANK')
EST = json.loads(s[s.index('{'):a].rstrip().rstrip(';'))
PAR = json.loads(s[s.index('{', a):b].rstrip().rstrip(';'))['pop']   # pop = Polpa (impactos de cabeça e corpo)
dec = lambda v: read_wav(base64.b64decode(v[0]))
man['reference'] = {'title': 'Brasa atual', 'shot': write('anterior-disparo.wav', dec(EST['shot1_0'])),
                    'reload': write('anterior-recarga.wav', read_wav(dire.read('02-brasa.wav')))}

def mix(a, b):
    n = max(len(a), len(b)); return np.r_[a, np.zeros(n - len(a))] + np.r_[b, np.zeros(n - len(b))]
def pitch(x, r): return resample_poly(x, 100, int(100 * r))
IMP = {  # contacto: (fonte, transformação, aproximação?)
    'personagem': (EST['person_0'], None, False), 'cabeca': (PAR['head_0'], None, False), 'corpo': (PAR['body_0'], None, False),
    'protecao': (EST['metal_0'], lambda x: mix(.6 * lp(x, 1400), .7 * dec(EST['person_0'])), True),
    'parede': (EST['wall_0'], None, False), 'metal': (EST['metal_0'], None, False), 'madeira': (EST['wood_0'], None, False),
    'vidro': (EST['glass_0'], None, False),
    'pedra': (EST['wall_0'], lambda x: hp(pitch(x, .86), 120), True),
    'desconhecido': (EST['wall_0'], lambda x: lp(x, 1800), True),
    'chapa': (EST['metal_0'], lambda x: pitch(x, .8), True),
    'janela': (EST['glass_0'], lambda x: lp(x, 3500) * np.exp(-np.arange(len(x)) / (.06 * SR)), True),
    'pneu': (EST['person_0'], lambda x: lp(pitch(x, .7), 900), True),
    'farol': (EST['glass_0'], lambda x: hp(pitch(x, 1.15), 400), True),
}
for k, (src, fx, approx) in IMP.items():
    x = dec(src)
    if fx: x = fx(x)
    x = fade(norm(x, -3.))
    man['impacts'][k] = {**write(f'impacto-{k}.wav', x), 'approx': approx}
(OUT / 'manifesto.json').write_text(json.dumps(man, ensure_ascii=False, indent=1), encoding='utf-8')
print(json.dumps({k: {g: v[g]['lufs'] for g in ('shot', 'dry', 'reload')} for k, v in man['proposals'].items()}))
print('ref', man['reference']['shot'], 'impacts', len(man['impacts']))
