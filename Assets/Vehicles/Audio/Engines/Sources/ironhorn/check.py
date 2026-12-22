"""Measure the layers against the Lambo."""
import wave,numpy as np
db=lambda v:20*np.log10(v+1e-9)
def rd(f): w=wave.open(f); return np.frombuffer(w.readframes(-1),'<i2')/32768,w.getparams()
for c,p in(('Lambo','Assets/Vehicles/Audio/Engines/Lambo_'),('ironhorn','output/ironhorn-engine/ironhorn_')):
    for k in('Idle','KeyStart','Torque','Bass','Exhaust','Intake','Shift','demo'):
        if c=='Lambo' and k=='demo': continue
        x,w=rd(p+k+'.wav'); S=np.abs(np.fft.rfft(x*np.hanning(len(x))))**2; q=np.fft.rfftfreq(len(x),1/w.framerate)
        b=[int(round(10*np.log10(S[(q>=a)&(q<z)].sum()/S.sum()+1e-9))) for a,z in((0,60),(60,150),(150,500),(500,2000),(2000,6000))]
        j=np.r_[x[-2400:],x[:2400]]; d=np.abs(np.diff(j,2)); seam=d[2395:2402].max()/np.percentile(np.abs(np.diff(x,2)),99.9)
        step=20*np.log10(np.sqrt((x[:2400]**2).mean())/np.sqrt((x[-2400:]**2).mean())+1e-9)
        print(f'{c:5} {k:8} {w.framerate} ch{w.nchannels} {8*w.sampwidth}b {len(x)/w.framerate:6.3f}s pk {db(abs(x).max()):6.1f} rms {db(np.sqrt((x*x).mean())):6.1f} clip {int((abs(x)>.999).sum())} seam {seam:4.2f} step {step:5.1f}dB dc {x.mean():+.4f} bands {b}')
x,_=rd('output/ironhorn-engine/ironhorn_KeyStart.wav'); print('KeyStart 0.1s',[round(db(np.sqrt((x[i:i+4800]**2).mean()))) for i in range(0,len(x)-4800,4800)])
