"""Shadyport · Breaker (Vaga) · prepara os sons da preview e da entrega.

Uso, na raiz do Shadyport:
    python -B Assets/Equipamento/Armas/Breaker/Audio/preparar_audio.py <pasta temporária> <pasta de som da preview>

- Converte a tomada ElevenLabs do disparo a vazio (MP3) para WAV PCM 16 bits, mono, 48 kHz, sem ganho nem
  normalização, só com o corte do silêncio inicial (2 ms de folga) e um fade de 8 ms no fim.
- Recargas: copia sem alterações o 01-vaga.wav do Direto 06 e das quatro misturas da seleção, mais a Anterior.
- Disparos: o Estalo aprovado (shot0_0 e shot0_1 da Vaga em Docs/Identidade/Impactos02/banco.js) fica como Direto, sem
  alterações. Cinema é uma mistura derivada do Estalo. As quatro tomadas ElevenLabs (EL01–EL04) passam a WAV sem ganho
  nem normalização: corte do silêncio inicial (2 ms de folga) e da cauda aos 470 ms (a duração do Estalo), com fade
  quadrático de 40 ms, porque a geração tem 3 s e a cauda tem de se apagar antes do gesto seguinte.
- Impactos: Estalo para parede, metal, madeira, vidro e personagem; Polpa (chave «pop» de PARES) para cabeça e corpo.
"""
import sys, shutil, zipfile, wave
from pathlib import Path
import numpy as np
from scipy import signal
import av

ROOT = Path(__file__).resolve().parents[5]
TMP, OUT = Path(sys.argv[1]), Path(sys.argv[2])
AUDIO = Path(__file__).resolve().parent
SR = 48000
OUT.mkdir(parents=True, exist_ok=True)


def read_wav(p):
    with wave.open(str(p)) as w:
        assert w.getsampwidth() == 2 and w.getframerate() == SR and w.getnchannels() == 1, p
        return np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(np.float64) / 32768


def write_wav(p, x):
    x = np.clip(np.round(x * 32767), -32768, 32767).astype('<i2')
    with wave.open(str(p), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes(x.tobytes())


def decode(p):
    c = av.open(str(p))
    r = av.AudioResampler(format='s16', layout='mono', rate=SR)
    out = []
    for f in c.decode(audio=0):
        for g in r.resample(f): out.append(g.to_ndarray().reshape(-1))
    for g in r.resample(None): out.append(g.to_ndarray().reshape(-1))
    return np.concatenate(out).astype(np.float64) / 32768


# --- Disparo a vazio · ElevenLabs ------------------------------------------------------------
mp3 = AUDIO / 'Breaker_Vazio_EL01.mp3'
if not mp3.exists(): shutil.copy(TMP / 'el' / 'vazio_take1.mp3', mp3)
x = decode(mp3)
on = np.argmax(np.abs(x) > 10 ** (-40 / 20))
x = x[max(0, on - int(.002 * SR)):]
fade = int(.008 * SR); x[-fade:] *= np.linspace(1, 0, fade)
write_wav(AUDIO / 'Breaker_Vazio_EL01.wav', x)
shutil.copy(AUDIO / 'Breaker_Vazio_EL01.wav', OUT / 'vazio-el01.wav')

# --- Disparos · ElevenLabs (4 tomadas) --------------------------------------------------------
for n in '1234':
    y = decode(AUDIO / f'Breaker_Disparo_EL0{n}.mp3')
    on = np.argmax(np.abs(y) > 10 ** (-40 / 20))
    y = y[max(0, on - int(.002 * SR)):][:int(.47 * SR)].copy()
    k = int(.04 * SR); y[-k:] *= np.linspace(1, 0, k) ** 2
    write_wav(AUDIO / f'Breaker_Disparo_EL0{n}.wav', y)
    shutil.copy(AUDIO / f'Breaker_Disparo_EL0{n}.wav', OUT / f'disparo-el0{n}.wav')

# --- Recargas · Direto 06 e seleção (cópia exata) ---------------------------------------------
with zipfile.ZipFile(ROOT / 'Docs/Identidade/SomArmas/FUGA-Recargas-Direto.zip') as z:
    name = [n for n in z.namelist() if n.endswith('01-vaga.wav')][0]
    (OUT / 'recarga-direto.wav').write_bytes(z.read(name))
with zipfile.ZipFile(ROOT / 'Docs/Identidade/SomArmas/FUGA-Recargas-Selecao.zip') as z:
    for n in z.namelist():
        if not n.endswith('/01-vaga.wav'): continue
        mix = n.split('/')[0].encode('cp437').decode('utf-8', 'replace') if not n.isascii() else n.split('/')[0]
        key = {'Cinema': 'cinema', 'Polpa': 'polpa', 'Trinco': 'trinco', 'Anterior': 'anterior'}.get(mix, 'camurca')
        (OUT / f'recarga-{key}.wav').write_bytes(z.read(n))

# --- Banco aprovado Estalo / Polpa (Impactos 02) ----------------------------------------------
import base64, io
BANK = (ROOT / 'Docs/Identidade/Impactos02/banco.js').read_text(encoding='utf-8')
PARES = BANK.index('const PARES=')
POP = BANK.index('"pop":', PARES)


def bank(key, start=0):
    i = BANK.index('"%s":["' % key, start) + len(key) + 5
    data = base64.b64decode(BANK[i:BANK.index('"', i)])
    with wave.open(io.BytesIO(data)) as w:
        assert w.getframerate() == SR and w.getnchannels() == 1 and w.getsampwidth() == 2
    return data


for k in ['wall', 'metal', 'wood', 'glass', 'person']:
    for n in '01': (OUT / f'impacto-{k}-{n}.wav').write_bytes(bank(f'{k}_{n}'))
for k in ['head', 'body']:
    for n in '01': (OUT / f'impacto-{k}-{n}.wav').write_bytes(bank(f'{k}_{n}', POP))
(OUT / 'disparo-direto-b.wav').write_bytes(bank('shot0_1'))

# --- Disparos · Estalo aprovado e quatro misturas ---------------------------------------------
(TMP / 'shot0_0.wav').write_bytes(bank('shot0_0'))
dry = read_wav(TMP / 'shot0_0.wav')
pad = lambda y, n: np.concatenate([y, np.zeros(max(0, n - len(y)))])


def shelf(y, f, gain_db, kind):
    b, a = signal.butter(2, f / (SR / 2), kind)
    return y + (10 ** (gain_db / 20) - 1) * signal.lfilter(b, a, y)


def room(y, delays_ms, gains, lp=3500):
    n = len(y) + int(max(delays_ms) * SR / 1000) + int(.12 * SR)
    out = pad(y, n)
    b, a = signal.butter(2, lp / (SR / 2), 'low')
    for d, g in zip(delays_ms, gains):
        k = int(d * SR / 1000)
        out[k:k + len(y)] += g * signal.lfilter(b, a, y)
    return out


def trim_tail(y, ms=30):
    k = int(ms * SR / 1000); y = y.copy(); y[-k:] *= np.linspace(1, 0, k) ** 2; return y


shots = {
    'direto': dry,                                                                    # Estalo aprovado (cópia exata)
    'cinema': trim_tail(room(shelf(dry, 160, 4.5, 'low'), [23, 41, 67], [.32, .22, .14])),  # peso grave e sala curta
}
(OUT / 'disparo-direto.wav').write_bytes((TMP / 'shot0_0.wav').read_bytes())
for k, y in shots.items():
    if k == 'direto': continue
    peak = np.max(np.abs(y))
    if peak > .89: y = y * .89 / peak          # só evita clipping; a igualação é feita na preview
    write_wav(OUT / f'disparo-{k}.wav', y)
print('AUDIO ok', sorted(p.name for p in OUT.glob('*.wav')))

# --- Banco embebido para a preview (o Chrome bloqueia fetch em file://) ------------------------
import json
banco = {p.stem: base64.b64encode(p.read_bytes()).decode() for p in sorted(OUT.glob('*.wav'))}
(OUT.parent / 'banco.js').write_text('const BANCO=' + json.dumps(banco, separators=(',', ':')) + ';\n', encoding='utf-8')
print('BANCO', len(banco), round((OUT.parent / 'banco.js').stat().st_size / 1e6, 2), 'MB')
