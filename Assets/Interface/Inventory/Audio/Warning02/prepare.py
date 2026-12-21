from pathlib import Path
import numpy as np
from scipy.signal import resample_poly
import soundfile as sf
root=Path(__file__).resolve().parent
x,fs=sf.read(root/'original1.mp3')
assert fs==44100 and x.shape==(88200,2)
y=resample_poly(x,160,147,axis=0,window=('kaiser',10.0))
y*=np.sqrt(48000*10**(-30.8/10)/(y*y).sum(axis=0).mean())
assert np.max(abs(y))<1
sf.write(root/'Tambor_Aviso.wav',y,48000,subtype='PCM_16')
print(y.shape,np.max(abs(y)),y[-1])
