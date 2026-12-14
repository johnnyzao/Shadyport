"""Maré 12 · edição da palavra «Elimination» gravada por Linda Johnson.
Python com numpy e scipy. Ver creditos.txt e reproduzir.txt nesta pasta.
"""
from pathlib import Path
import base64
import hashlib
import io
import urllib.request
import numpy as np
from scipy import signal
from scipy.interpolate import PchipInterpolator
from scipy.io import wavfile

revision = '7367bcc33648be329bbef057cc97d0b83cadee11'
url = f'https://huggingface.co/datasets/flexthink/ljspeech/resolve/{revision}/wavs/LJ041-0179.wav'
full_sha = '4760cb7705b925758fccf191cb7beb93bf7acdbbdf246baef80a45ead6baac9a'
folder = Path(__file__).resolve().parent

def excerpt():
    # A entrega contém só a palavra, sem o resto da frase.
    original = folder/'LJ041-0179-excerto.wav'
    if not original.exists():
        with urllib.request.urlopen(url,timeout=30) as f:
            data = f.read()
        if hashlib.sha256(data).hexdigest() != full_sha:
            raise ValueError('A fonte mudou. Verificar a versão e os direitos antes de continuar.')
        sr, words = wavfile.read(io.BytesIO(data))
        assert sr == 22050
        wavfile.write(original,sr,words[round(4.717*sr):round(5.363*sr)])
    sr, samples = wavfile.read(original)
    assert sr == 22050 and samples.ndim == 1
    return samples.astype(np.float64)/32768

def edit(x):
    # Conservar a cadência e as variações de altura da leitura humana.
    voice = signal.resample_poly(x,320,147)
    t = np.arange(len(voice))/48000
    voice = signal.sosfilt(signal.butter(2,70,'highpass',fs=48000,output='sos'),voice)
    marks = [0,.08,.19,.27,.39,.45,.51,.562,.60,t[-1]]
    gain = [.6,.8,1.7,1.2,-1.3,-.6,-1.4,.4,1.8,1.2]
    voice *= 10**(PchipInterpolator(marks,gain)(t)/20)
    voice[:384] *= np.sin(np.linspace(0,np.pi/2,384))**2
    voice[-1104:] *= np.cos(np.linspace(0,np.pi/2,1104))**2
    level = np.std(voice)

    # Difusão curta, sem repetição audível. O envio cresce na última sílaba.
    rng = np.random.default_rng(907)
    time = np.arange(25920)/48000
    room = rng.standard_normal(len(time))*np.exp(-time/.108)
    room *= np.clip((time-.014)/.026,0,1)
    room /= np.linalg.norm(room)
    send = np.interp(t,[0,.4,.54,.578,t[-1]],[.026,.045,.045,.34,.43])
    wet = signal.fftconvolve(voice*send,room)
    wet = signal.sosfilt(signal.butter(2,[150,5900],'bandpass',fs=48000,output='sos'),wet)
    x = np.pad(voice,(0,len(wet)-len(voice))) + wet
    x[-4800:] *= np.cos(np.linspace(0,np.pi/2,4800))**2
    x *= min(.84/np.max(np.abs(x)), .137/level)
    return np.rint(x*32767).astype('<i2')

wav = folder/'Elimination.wav'
wavfile.write(wav,48000,edit(excerpt()))
b64 = base64.b64encode(wav.read_bytes()).decode('ascii')
(folder/'voz.js').write_text('const MARE_VOICE=["'+b64+'"]\n', encoding='ascii')
