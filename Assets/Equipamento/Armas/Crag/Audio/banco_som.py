"""Banco de som da preview Crag 01. Fontes aprovadas (Estalo, Polpa, Direto 06) + interpretações de comparação.
Uso: python -B banco_som.py <raiz Shadyport> <pasta audio da preview>"""
import base64, io, json, re, sys, wave, zipfile
from pathlib import Path
import numpy as np
from scipy import signal

root, out = Path(sys.argv[1]), Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
SR = 48000

def read_bytes(b):
    w = wave.open(io.BytesIO(b))
    assert w.getframerate() == SR and w.getsampwidth() == 2
    x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).astype(np.float64) / 32768
    return x.reshape(-1, w.getnchannels()).mean(1)

def write(name, x):
    x = np.clip(x, -1, 1)
    peak = np.abs(x).max()
    if peak > 0.94: x = x * (0.94 / peak)
    with wave.open(str(out / (name + '.wav')), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes((x * 32767).astype('<i2').tobytes())
    act = x[np.abs(x) > 10 ** (-40 / 20)]
    rms = 20 * np.log10(np.sqrt(np.mean(act ** 2)) + 1e-9) if len(act) else -90
    return {'file': 'audio/' + name + '.wav', 'seconds': round(len(x) / SR, 3), 'peak_db': round(20 * np.log10(np.abs(x).max() + 1e-9), 1), 'rms_db': round(float(rms), 1)}

# ---------- fontes ----------
bank = (root / 'Docs/Identidade/Impactos02/banco.js').read_text(encoding='utf-8')
def b64(block, key):
    i = bank.index(block)
    m = re.compile(r'"' + key + r'":\["(UklG[A-Za-z0-9+/=]+)"').search(bank, i)
    return read_bytes(base64.b64decode(m.group(1)))
E = 'const ESTALO='
src = {k: b64(E, k) for k in ['shot3_0', 'shot3_1', 'person_0', 'wall_0', 'wall_1', 'metal_0', 'metal_1', 'wood_0', 'wood_1', 'glass_0', 'glass_1']}
P = bank.index('"pop":{')
src['head_0'] = b64('"pop":{', 'head_0'); src['body_0'] = b64('"pop":{', 'body_0')
with zipfile.ZipFile(root / 'Docs/Identidade/SomArmas/FUGA-Recargas-Direto.zip') as z:
    name = [n for n in z.namelist() if n.endswith('05-falesia.wav')][0]
    reload = read_bytes(z.read(name))
assert len(reload) == 78240, len(reload)
F = 2000  # amostras por fotograma (24 fps)

def bp(x, lo, hi, order=2):
    sos = signal.butter(order, [lo, hi], 'bandpass', fs=SR, output='sos'); return signal.sosfilt(sos, x)
def lp(x, f, order=2):
    return signal.sosfilt(signal.butter(order, f, 'lowpass', fs=SR, output='sos'), x)
def hp(x, f, order=2):
    return signal.sosfilt(signal.butter(order, f, 'highpass', fs=SR, output='sos'), x)
def shelf(x, f, db, low=True):
    # prateleira simples: soma da banda filtrada
    band = lp(x, f) if low else hp(x, f)
    return x + band * (10 ** (db / 20) - 1)
def peak_eq(x, f, db, q=1.0):
    return x + bp(x, f / (1 + 1 / (2 * q)), f * (1 + 1 / (2 * q))) * (10 ** (db / 20) - 1)
def pitch(x, r):  # r>1 sobe
    n = int(len(x) / r); return signal.resample(x, n)
def pad(x, n): return np.concatenate([x, np.zeros(max(0, n - len(x)))])[:n]
def fade(x, ms=4):
    n = int(SR * ms / 1000); x = x.copy(); x[:n] *= np.linspace(0, 1, n); x[-n:] *= np.linspace(1, 0, n); return x
def taps(x, spec):
    y = x.copy()
    for ms, db in spec:
        d = int(SR * ms / 1000); y[d:] += lp(x, 4500)[:len(x) - d] * 10 ** (db / 20)
    return y
def env_gate(x, start_s, tau_s):
    t = np.arange(len(x)) / SR; g = np.where(t < start_s, 1, np.exp(-(t - start_s) / tau_s)); return x * g
def soften(x, ms=6):
    a = int(SR * ms / 1000); w = np.minimum(1, np.arange(len(x)) / a) ** 0.5
    onset = np.argmax(np.abs(x) > 0.05 * np.abs(x).max()); g = np.ones(len(x))
    g[onset:onset + a] = 0.55 + 0.45 * np.linspace(0, 1, a); return x * g

# ---------- gestos ----------
el = read_bytes((root / 'Assets/Equipamento/Armas/Crag/Audio/Crag_Disparo_EL_A.wav').read_bytes())  # ElevenLabs SFX v3, tomada A
fire = pad(el * (0.89 / np.abs(el).max()), int(SR * 0.62))
fire_old = pad(src['shot3_0'], int(SR * 0.62))                  # disparo atual do jogo (Estalo shot3_0)
# Disparo a vazio provisório: o toque metálico do fecho (marca 33) recortado e afinado, até haver tomada ElevenLabs.
c = 33 * F; seg = reload[c - 600:c + 4200]
k = np.argmax(np.abs(seg)); click = seg[max(0, k - 120):k + 3600]
dry = fade(pad(hp(pitch(click, 1.18), 900), int(SR * 0.22)), 3) * 0.9
bolt = reload[int(26.5 * F):]                                   # marcas 29 e 33 (ciclo do ferrolho)
gestures = {'disparo': fire, 'vazio': dry, 'ferrolho': bolt, 'recarga': reload}
marks = {'disparo': [0], 'vazio': [0], 'ferrolho': [round((29 - 26.5) / 24, 4), round((33 - 26.5) / 24, 4)],
         'recarga': [round(m / 24, 4) for m in (8, 25, 29, 33)]}

def proposal(name, g, x):
    n = len(x)
    if name in ('direto', 'anterior'): return x
    if name == 'cinema':
        y = shelf(x, 140, 4.5); y = taps(y, [(19, -13), (31, -16), (47, -19), (71, -23)]); return pad(y, n + (int(SR * .08) if g == 'disparo' else 0))
    if name == 'rochedo':   # mais grave e pesado, cauda grave um pouco mais longa
        y = shelf(x, 220, 3.5)
        if g == 'disparo':
            t = np.arange(int(SR * .32)) / SR; thump = np.sin(2 * np.pi * (62 - 30 * t) * t) * np.exp(-t / .07) * .55
            y = pad(y, n + int(SR * .06)); y[:len(thump)] += thump
        return np.tanh(y * 1.3) / np.tanh(1.3)
    if name == 'maresia':   # mais escuro e distante, ataque macio
        y = lp(soften(x), 5200); y = taps(y, [(11, -18), (23, -21)]); return y * 1.05
    if name == 'aco':       # mais brilho e presença, cauda curta
        y = shelf(peak_eq(x, 1800, 2.5), 3600, 3.0, low=False)
        if g == 'disparo': y = env_gate(y, .16, .09)
        return y
    raise KeyError(name)

PROPS = ['direto', 'cinema', 'rochedo', 'maresia', 'aco', 'anterior']
manifest = {'gestures': {}, 'contacts': {}, 'marks': marks, 'sr': SR}
for p in PROPS:
    for g, x in gestures.items():
        if p == 'anterior' and g == 'disparo': x = fire_old
        manifest['gestures'].setdefault(p, {})[g] = write(f'{p}-{g}', fade(proposal(p, g, x), 2))

# ---------- contactos (impacto do projétil) ----------
C = {
 'ar': None,
 'personagem': src['person_0'],
 'cabeca': src['head_0'],
 'corpo': src['body_0'],
 'protecao': lp(src['metal_0'], 2600) * .7 + pad(src['body_0'], len(src['metal_0'])) * .55,
 'parede': src['wall_0'],
 'metal': src['metal_0'],
 'madeira': src['wood_0'],
 'vidro': src['glass_0'],
 'pedra': hp(pitch(src['wall_1'], .9), 160) * 1.1,
 'desconhecido': lp(pad(src['wall_0'], len(src['wood_0'])) * .6 + src['wood_0'] * .5, 3800),
 'chapa': env_gate(hp(pitch(src['metal_1'], 1.22), 500), .05, .06),
 'janela': lp(src['glass_1'], 3200) * .8 + pad(lp(src['person_0'], 900), len(src['glass_1'])) * .35,
 'pneu': lp(pitch(src['person_0'], .72), 700) * 1.3,
 'farol': env_gate(hp(pitch(src['glass_0'], 1.3), 1500), .03, .05) + pad(hp(pitch(src['wood_1'], 1.5), 1200), len(pitch(src['glass_0'], 1.3))) * .4,
}
ORIGIN = {'personagem': 'Estalo · person_0', 'cabeca': 'Polpa · head_0', 'corpo': 'Polpa · body_0', 'parede': 'Estalo · wall_0',
          'metal': 'Estalo · metal_0', 'madeira': 'Estalo · wood_0', 'vidro': 'Estalo · glass_0'}
for k, x in C.items():
    if x is None: manifest['contacts'][k] = None; continue
    m = write('impacto-' + k, fade(x, 2)); m['origem'] = ORIGIN.get(k, 'Derivado provisório (não aprovado)')
    manifest['contacts'][k] = m
(out / 'banco.json').write_text(json.dumps(manifest, indent=1, ensure_ascii=False), encoding='utf-8')
print('OK', len(list(out.glob('*.wav'))), 'wav')
