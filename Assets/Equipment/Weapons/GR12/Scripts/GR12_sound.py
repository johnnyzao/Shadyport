# GR12 · montagem das propostas de som (Direto, Cinema, Tambor, Seco, Mola) + Anterior + contactos.
# python -B som.py <raiz Shadyport> <pasta raw> <preview som/> <Assets Audio/>
import sys, os, json, wave, glob
import numpy as np
from scipy import signal

ROOT, RAW, OUT, AUD = sys.argv[1:5]
SR = 48000
REF = os.path.join(ROOT, 'output/GR12-1218/ref')
IMP = os.path.join(OUT, 'impactos')

def rd(p):
    w = wave.open(p); a = np.frombuffer(w.readframes(w.getnframes()), np.int16).astype(np.float64) / 32768
    assert w.getframerate() == SR and w.getnchannels() == 1, p
    return a
def wr(p, a):
    os.makedirs(os.path.dirname(p), exist_ok=True)
    a = np.asarray(a, np.float64); pk = np.abs(a).max()
    if pk > .98: a = a * (.98 / pk)  # só protege contra saturação; não normaliza
    w = wave.open(p, 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
    w.writeframes((np.clip(a, -1, 1) * 32767).astype('<i2').tobytes()); w.close()
def mp3(p):
    import av
    c = av.open(p); fr = []; rate = None
    for f in c.decode(audio=0):
        x = f.to_ndarray().astype(np.float64); rate = f.sample_rate
        x = x.mean(0) if x.ndim > 1 and x.shape[0] < 8 else x.ravel()
        fr.append(x)
    a = np.concatenate(fr)
    if np.abs(a).max() > 2: a = a / 32768
    if rate != SR:
        g = np.gcd(SR, rate); a = signal.resample_poly(a, SR // g, rate // g)
    return a
S = lambda t: int(round(t * SR))
def fade(a, i=.002, o=.03):
    a = a.copy(); n = min(len(a), S(i)); a[:n] *= np.linspace(0, 1, n)
    n = min(len(a), S(o)); a[-n:] *= np.linspace(1, 0, n) ** 2; return a
def peak_at(a):
    env = np.convolve(np.abs(a), np.ones(96) / 96, 'same'); return int(np.argmax(env))
def place(n, parts):
    out = np.zeros(n)
    for seg, t in parts:
        i0 = S(t) - peak_at(seg); s0 = max(0, -i0); i0 = max(0, i0)
        m = min(len(seg) - s0, n - i0); out[i0:i0 + m] += seg[s0:s0 + m]
    return out

# --- Fontes
MK4A, b08, b09 = rd(f'{REF}/01-MK4A.wav'), rd(f'{REF}/08-GR12.wav'), rd(f'{REF}/09-GR12-vazio.wav')
src = {
    'tambor_fora': fade(MK4A[S(.18):S(.62)]),      # saída do carregador da MK4A (Direto 06)
    'tambor_dentro': fade(MK4A[S(.74):S(1.25)]),   # encaixe da MK4A (fecho de caixa aprovado)
    'manivela_tras': fade(b08[S(.19):S(.40)]),     # ferrolho atrás do GR12 (Direto 06)
    'manivela_frente': fade(b08[S(.40):S(.85)]),   # ferrolho à frente
    'toque': fade(b09[S(.0):S(.15)]),              # toque de entrada a vazio do GR12
}
# Tomadas ElevenLabs disponíveis (convertidas e guardadas como originais em Audio/).
def english(key):
    """File name of a gesture. The study keeps its own keys."""
    for pt, en in (('disparo', 'shot'), ('vazio', 'empty'), ('recarga', 'reload'), ('manivela', 'crank'), ('tambor', 'drum'), ('dentro', 'inside'), ('fora', 'outside')):
        key = key.replace(pt, en)
    return key


takes = {}
for p in sorted(glob.glob(os.path.join(RAW, '*.mp3'))):
    k = os.path.splitext(os.path.basename(p))[0]; a = mp3(p); takes[k] = a
    wr(os.path.join(AUD, 'Originals', f'GR12_{english(k)}_EL.wav'), a)
# Tomadas escolhidas (ouvidas e medidas: pico único, cauda curta, ruído de fundo baixo).
PICK = {'toque': 'vazio_t1', 'tambor_fora': 'tambor_fora_t1', 'tambor_dentro': 'tambor_dentro_t2'}
def around(a, pre, post, o=.06):
    pk = peak_at(a); return fade(a[max(0, pk - S(pre)):pk + S(post)], o=o)
for g, k in PICK.items():
    if k in takes: src[g] = around(takes[k], .03 if g == 'toque' else .06, .12 if g == 'toque' else .30)
if 'manivela_t2' in takes:  # dois contactos: atrás (~0,57 s) e frente (~1,14 s) da mesma tomada
    m = takes['manivela_t2']; h = S(.85)
    src['manivela_tras'] = around(m[:h], .05, .16); src['manivela_frente'] = around(m[h:], .05, .22)
shot_raw = takes.get('disparo_t3')
on = int(np.argmax(np.abs(shot_raw) > .05 * np.abs(shot_raw).max()))
shot = shot_raw[max(0, on - S(.002)):on + S(.9)].copy()
env = np.ones(len(shot)); t0 = S(.35); env[t0:] = np.exp(-(np.arange(len(shot) - t0)) / S(.11)); shot = fade(shot * env, o=.05)
src['disparo'] = shot
src['vazio'] = src['toque']

# --- Linhas do tempo (24 fps · 1,15 s ativos + 0,14 s de folga = 1,29 s, como a MK4A)
A, N = 1.15, S(1.29)
TL = {
    'recarga': [('tambor_fora', .23), ('tambor_dentro', .71)],
    'recarga_vazio': [('toque', .03), ('tambor_fora', .20), ('tambor_dentro', .62), ('manivela_tras', .75), ('manivela_frente', .86)],
}
def gestures(s):
    g = {k: place(N, [(s[a], t * A) for a, t in v]) for k, v in TL.items()}
    g['disparo'] = s['disparo']; g['vazio'] = place(S(.4), [(s['vazio'], .05)])
    g['tambor_fora'] = place(S(.6), [(s['tambor_fora'], .12)])
    g['tambor_dentro'] = place(S(.7), [(s['tambor_dentro'], .12)])
    g['manivela'] = place(S(.6), [(s['manivela_tras'], .08), (s['manivela_frente'], .08 + .11 * A / .9)])
    return g

# --- Interpretações (processamento aplicado a cada contacto antes da montagem)
def peq(a, f, db, q=1.0):
    A_ = 10 ** (db / 40); w = 2 * np.pi * f / SR; al = np.sin(w) / (2 * q)
    b = [1 + al * A_, -2 * np.cos(w), 1 - al * A_]; c = [1 + al / A_, -2 * np.cos(w), 1 - al / A_]
    return signal.lfilter(b, c, a)
def shelf(a, f, db, high=False):
    A_ = 10 ** (db / 40); w = 2 * np.pi * f / SR; cs = np.cos(w); al = np.sin(w) / 2 * np.sqrt(2); s = 1 if high else -1
    b = [A_ * ((A_ + 1) + s * (A_ - 1) * cs + 2 * np.sqrt(A_) * al), -2 * s * A_ * ((A_ - 1) + s * (A_ + 1) * cs), A_ * ((A_ + 1) + s * (A_ - 1) * cs - 2 * np.sqrt(A_) * al)]
    c = [(A_ + 1) - s * (A_ - 1) * cs + 2 * np.sqrt(A_) * al, 2 * s * ((A_ - 1) - s * (A_ + 1) * cs), (A_ + 1) - s * (A_ - 1) * cs - 2 * np.sqrt(A_) * al]
    return signal.lfilter(b, c, a)
def lp(a, f): b, c = signal.butter(2, f / (SR / 2)); return signal.lfilter(b, c, a)
def hp(a, f): b, c = signal.butter(2, f / (SR / 2), 'high'); return signal.lfilter(b, c, a)
def pad(a, t): return np.concatenate([a, np.zeros(S(t))])
def room(a):
    a = pad(a, .12); r = np.zeros_like(a)
    for d, g in ((.023, .2), (.037, .14), (.061, .08)): r[S(d):] += lp(a, 4000)[:len(a) - S(d)] * g
    return a + r
def tighten(a):
    e = np.convolve(np.abs(a), np.ones(48) / 48, 'same'); pk = np.maximum.accumulate(e)
    gate = np.clip(e / (pk + 1e-9) * 3, 0, 1) ** .6
    return peq(a * gate, 3000, 2, .8)
def spring(a):
    t = hp(a, 900) * .3; o = np.zeros(len(a) + S(.016)); o[:len(a)] += a; o[S(.016):] += t
    return peq(o, 1800, 3, 1.2)
PROC = {
    'direto': lambda a, k: a,
    'cinema': lambda a, k: room(shelf(a, 150, 4.5)),
    'tambor': lambda a, k: shelf(peq(a, 320, 5 if k.startswith('tambor') else 2.5, 1.0), 5000, -3, True),
    'seco': lambda a, k: tighten(a),
    'mola': lambda a, k: spring(a) if k not in ('disparo',) else peq(a, 1800, 2, 1.2),
}
FOLDERS = {'direto': 'Direct', 'cinema': 'Cinema', 'tambor': 'Drum', 'seco': 'Dry', 'mola': 'Spring'}
NAMES = {'direto': 'Direto', 'cinema': 'Cinema', 'tambor': 'Tambor', 'seco': 'Seco', 'mola': 'Mola'}
def lufs(a):
    try:
        import pyloudnorm as pl; m = pl.Meter(SR, block_size=.1)
        return float(m.integrated_loudness(np.concatenate([a, np.zeros(S(.4))])))
    except Exception:
        return float(20 * np.log10(np.sqrt(np.mean(a ** 2)) + 1e-9))

bank = {'propostas': {}, 'contactos': {}, 'marcas': {k: [t * A for _, t in v] for k, v in TL.items()}}
for key, fn in PROC.items():
    s2 = {k: fn(v, k) for k, v in src.items()}
    g = gestures(s2); bank['propostas'][key] = {'nome': NAMES[key], 'gestos': {}}
    for gk, a in g.items():
        rel = f'{key}/{gk}.wav'; wr(os.path.join(OUT, rel), a); wr(os.path.join(AUD, 'Proposals', FOLDERS[key], f'GR12_{english(gk)}.wav'), a)
        bank['propostas'][key]['gestos'][gk] = {'f': rel, 'lufs': round(lufs(a), 2), 'dur': round(len(a) / SR, 3)}
# Anterior (fora das cinco): o GR12 aprovado.
ant = {'disparo': rd(f'{IMP}/shot6_0.wav'), 'vazio': place(S(.4), [(src['toque'], .05)]), 'recarga': b08, 'recarga_vazio': b09}
bank['propostas']['anterior'] = {'nome': 'Anterior', 'gestos': {}}
for gk, a in ant.items():
    rel = f'anterior/{gk}.wav'; wr(os.path.join(OUT, rel), a)
    bank['propostas']['anterior']['gestos'][gk] = {'f': rel, 'lufs': round(lufs(a), 2), 'dur': round(len(a) / SR, 3)}

# --- Contactos do disparo. Aprovados: Estalo (materiais) e Polpa (cabeça e corpo). Os restantes são derivados provisórios.
I = {k: rd(f'{IMP}/{k}_0.wav') for k in ('wall', 'metal', 'wood', 'glass', 'person', 'head', 'body')}
def pitch(a, r): return signal.resample(a, int(len(a) / r))
def short(a, t): n = S(t); b = a[:n].copy(); b[-S(.03):] *= np.linspace(1, 0, S(.03)); return b
def mixl(*xs):
    n = max(len(x) for x in xs); o = np.zeros(n)
    for x in xs: o[:len(x)] += x
    return o
C = [
    ('ar', 'Ar', None, 'aprovado'), ('personagem', 'Personagem', I['person'], 'Estalo'), ('parede', 'Parede', I['wall'], 'Estalo'),
    ('metal', 'Metal', I['metal'], 'Estalo'), ('madeira', 'Madeira', I['wood'], 'Estalo'), ('vidro', 'Vidro', I['glass'], 'Estalo'),
    ('cabeca', 'Cabeça', I['head'], 'Polpa'), ('corpo', 'Corpo', I['body'], 'Polpa'),
    ('protecao', 'Proteção', mixl(lp(I['metal'], 2500) * .8, I['body'] * .4), 'derivado'),
    ('pedra', 'Pedra', fade(peq(pitch(I['wall'], .85), 2500, 3)), 'derivado'),
    ('desconhecido', 'Desconhecido', lp(I['wall'], 1500) * .63, 'derivado'),
    ('chapa', 'Chapa', hp(pitch(I['metal'], 1.15), 300), 'derivado'),
    ('janela', 'Janela', mixl(short(lp(I['glass'], 3000), .12), I['wood'] * .3), 'derivado'),
    ('pneu', 'Pneu', lp(pitch(I['person'], .8), 900) * 1.2, 'derivado'),
    ('farol', 'Farol', hp(pitch(I['glass'], 1.25), 1500) * .7, 'derivado'),
]
for k, nome, a, origem in C:
    e = {'nome': nome, 'origem': origem}
    if a is not None:
        rel = f'contactos/{k}.wav'; wr(os.path.join(OUT, rel), a); e.update(f=rel, lufs=round(lufs(a), 2))
    bank['contactos'][k] = e
with open(os.path.join(OUT, 'banco.json'), 'w', encoding='utf-8') as fh: json.dump(bank, fh, ensure_ascii=False, indent=1)
print('OK', {k: len(v['gestos']) for k, v in bank['propostas'].items()}, len(bank['contactos']))
