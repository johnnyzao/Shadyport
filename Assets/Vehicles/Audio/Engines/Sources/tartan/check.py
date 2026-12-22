import sys; sys.path.insert(0,'.agents/skills/shadyport-sound/scripts')
import numpy as np, soundfile as sf
from clean_sound import read,SR,db
from scipy.signal import butter,sosfilt
E='Assets/Vehicles/Audio/Engines/'; O='output/tartan-engine/tartan_'
for n in ('Idle','KeyStart','Torque','Exhaust','Bass','Intake','Shift'):
    for f in (E+f'Lambo_{n}.wav',E+f'Bica_{n}.wav',O+n+'.wav'):
        i=sf.info(f); x=read(f); F=abs(np.fft.rfft(x*np.hanning(len(x)),1<<19))**2; q=np.fft.rfftfreq(1<<19,1/SR); c=np.cumsum(F)/F.sum()
        y=np.tile(x,3); h=sosfilt(butter(2,3000,'highpass',fs=SR,output='sos'),y); w=np.sqrt(np.convolve(h**2,np.ones(96)/96,'same')); L=len(x)
        click=db(w[L-200:L+200].max()+1e-9)-db(np.percentile(w[L//4:2*L],99.5)+1e-9)
        print(f'{f[-20:]:21}{i.samplerate}/{i.channels}/{i.subtype} {len(x)/SR:.3f}s f50/90/98',*[int(q[np.searchsorted(c,v)]) for v in (.5,.9,.98)],'' if n=='KeyStart' else f'treble at the join against the loudest elsewhere {click:+.1f} dB')
x=read(O+'KeyStart.wav'); print('KeyStart 50 ms from 1.30:',' '.join(f"{db((x[int(a*SR):int((a+.05)*SR)]**2).mean()**.5):.0f}" for a in np.arange(1.3,1.8,.05)))
x=read(O+'demo.wav'); print('demo',len(x)/SR,db(abs(x).max()),'biggest step',abs(np.diff(x)).max())
