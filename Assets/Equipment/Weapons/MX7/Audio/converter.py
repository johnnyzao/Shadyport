"""Converts an ElevenLabs take (mp3) to 16-bit PCM WAV, mono, 48 kHz.
High-pass at 45 Hz (the takes carry a lot of infrasonic energy), trims the initial silence,
limits the duration to --max seconds with a 20 ms fade and normalises the peak to -1 dBFS.
Usage: python -I converter.py <input.mp3> <output.wav> [--max 0.3]"""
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
