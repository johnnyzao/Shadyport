"""Converte uma tomada do ElevenLabs (mp3) em WAV PCM 16 bits, mono, 48 kHz.
Passa-altos de 45 Hz (as tomadas trazem muita energia infrassónica), corta o silêncio inicial,
limita a duração a --max segundos com fade de 20 ms e normaliza o pico a -1 dBFS.
Uso: python -I converter.py <entrada.mp3> <saida.wav> [--max 0.3]"""
import sys, wave
import av, numpy as np
from scipy.signal import butter, sosfilt
src,dst=sys.argv[1],sys.argv[2]
mx=float(sys.argv[sys.argv.index('--max')+1]) if '--max' in sys.argv else 0.3
c=av.open(src); r=av.AudioResampler(format='flt',layout='mono',rate=48000)
x=np.concatenate([f.to_ndarray().reshape(-1) for fr in c.decode(audio=0) for f in r.resample(fr)]).astype(np.float64)
x=sosfilt(butter(4,45,'highpass',fs=48000,output='sos'),x)
thr=10**(-60/20)*np.abs(x).max(); on=np.flatnonzero(np.abs(x)>thr)
a=max(0,on[0]-48); b=min(len(x),on[-1]+1, a+int(mx*48000)); x=x[a:b]
fade=min(len(x),int(0.02*48000)); x[-fade:]*=np.linspace(1,0,fade)
x=x*(10**(-1/20)/np.abs(x).max())
w=wave.open(dst,'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(48000)
w.writeframes((np.clip(x,-1,1)*32767).astype('<i2').tobytes()); w.close()
print(dst,round(len(x)/48000,3),'s')
