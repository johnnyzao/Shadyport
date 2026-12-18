"""Masters WAV da Dune e as propostas de audição da preview.

python processar_audio_dune.py [pasta de propostas da preview]
Entradas: Originais/*.mp3 (ElevenLabs, eleven_text_to_sound_v3). Saídas: Dune_Disparo.wav e Dune_Vazio.wav
(PCM 16 bits, mono, 48 kHz) e, se indicada, a pasta com as cinco propostas (Direto, Cinema, Doca, Fundição, Curto).
Só se apara, corta a cauda com fade e acerta o pico; a igualação de volume é feita na preview, não nos ficheiros.
"""
import sys, wave
from pathlib import Path
import numpy as np
import av
from scipy.signal import resample_poly, butter, sosfilt

HERE = Path(__file__).resolve().parent
SR = 48000

def decode(path):
    c = av.open(str(path)); s = c.streams.audio[0]
    a = np.concatenate([f.to_ndarray() for f in c.decode(s)], axis=1).astype(np.float64)
    if a.dtype.kind == 'i': a /= 32768
    return resample_poly(a.mean(0), 160, 147) if s.rate == 44100 else a.mean(0)

def trim(x, length, fade_from, peak_db):
    on = int(np.argmax(np.abs(x) > np.abs(x).max() * 10 ** (-30 / 20)))
    x = x[max(0, on - int(0.001 * SR)):][:int(length * SR)].copy()
    n0, n1 = int(fade_from * SR), len(x)
    x[n0:] *= np.cos(np.linspace(0, np.pi / 2, n1 - n0)) ** 2
    x[:48] *= np.linspace(0, 1, 48)
    return x * (10 ** (peak_db / 20) / np.abs(x).max())

def write(path, x):
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes((np.clip(x, -1, 1) * 32767).round().astype('<i2').tobytes())

# Tomadas do disparo (o mesmo prompt): A ataque seco de 2 ms com repique aos 60 ms; B decai sem segundo golpe;
# C tem um segundo golpe aos 60-80 ms (soa a tiro duplo).
TAKES = {'a': 'SBZ7K4xJ1XczaCn9LkUZ', 'b': '6CoR6fMbug5b48LiepGe', 'c': 'v1aoXnqInT242tJlfRZw'}
shots = {k: trim(decode(HERE / f'Originais/Dune_Disparo_ElevenLabs_{g}.mp3'), 0.38, 0.22, -3.9) for k, g in TAKES.items()}
dry = trim(decode(HERE / 'Originais/Dune_Vazio_ElevenLabs_Z7TEsoCjf27kpl6d5olO.mp3'), 0.16, 0.08, -6.0)

sos = lambda kind, f, order=2: butter(order, f, kind, fs=SR, output='sos')
pad = lambda x, s: np.concatenate([x, np.zeros(int(s * SR))])
def fit(x, peak=-3.9): return x * (10 ** (peak / 20) / np.abs(x).max())
def tail(x, length, fade):
    x = x[:int(length * SR)].copy(); n = min(int(fade * SR), int(len(x) * 0.6))
    x[n:] *= np.cos(np.linspace(0, np.pi / 2, len(x) - n)) ** 2; return x
rng = np.random.default_rng(18)

def direto(x): return x
def cinema(x):   # mais grave e uma reflexão curta de sala
    y = pad(x, 0.25); low = sosfilt(sos('lowpass', 160), y)
    ir = rng.normal(size=int(0.22 * SR)) * np.exp(-np.linspace(0, 9, int(0.22 * SR)))
    room = sosfilt(sos('lowpass', 3500), np.convolve(y, ir)[:len(y)]) * 0.035
    return fit(tail(y + low * 0.9 + room, 0.6, 0.38))
def doca(x):     # eco de chapa do cais a 95 ms, abafado
    y = pad(x, 0.2); d = int(0.095 * SR)
    echo = np.zeros_like(y); echo[d:] = sosfilt(sos('lowpass', 2800), y)[:-d] * 0.26
    return fit(tail(y + echo, 0.55, 0.36))
def fundicao(x): # corpo médio saturado e cauda mais curta
    mid = sosfilt(sos('bandpass', [380, 950]), x)
    return fit(tail(np.tanh((x + mid * 0.8) * 2.2) / np.tanh(2.2), 0.32, 0.2))
def curto(x):    # rajada limpa: sem grave abaixo de 90 Hz e cauda de 180 ms para a cadência automática
    return fit(tail(sosfilt(sos('highpass', 90), x), 0.18, 0.1))

# Aprovado pelo jogador a 18/12/2026: disparo Fundição sobre a tomada A, vazio Fundição; a recarga fica o Direto 06.
shot_master = fundicao(shots['a'])
dry_master = fit(fundicao(dry), -6.0)
write(HERE / 'Dune_Disparo.wav', shot_master)
write(HERE / 'Dune_Vazio.wav', dry_master)
print('Dune_Disparo.wav', len(shot_master), 'amostras', round(len(shot_master) / SR, 3), 's')
print('Dune_Vazio.wav', len(dry_master), 'amostras', round(len(dry_master) / SR, 3), 's')

if len(sys.argv) > 1:  # propostas de audição para a preview
    out = Path(sys.argv[1]).resolve()
    for name, f in [('direto', direto), ('cinema', cinema), ('doca', doca), ('fundicao', fundicao), ('curto', curto)]:
        for k, x in shots.items(): write(out / f'disparo-{name}-{k}.wav', f(x))
        write(out / f'vazio-{name}.wav', fit(f(dry), -6.0))
    print('propostas em', out)
