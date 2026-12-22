"""Measure the layers against Lambo and Wharf."""
import numpy as np, soundfile as sf
r=48000; bad=0
for k in ('Idle','KeyStart','Torque','Bass','Exhaust','Intake','Shift'):
    for m in ('Lambo','Wharf','proxity'):
        f=f'output/proxity-engine/proxity_{k}.wav' if m=='proxity' else f'Assets/Vehicles/Audio/Engines/{m}_{k}.wav'
        x,s=sf.read(f); i=sf.info(f); P=abs(np.fft.rfft(x*np.hanning(len(x))))**2; F=np.fft.rfftfreq(len(x),1/r)
        B=[round(10*np.log10(P[(F>=a)&(F<b)].sum()/P.sum()+1e-9)) for a,b in((20,120),(120,500),(500,2000),(2000,8000),(8000,24000))]
        # seam: change of slope at the join against the usual change inside the loop
        w=np.r_[x[-2400:],x[:2400]]; d=abs(np.diff(w,2)); seam=d[2397:2402].max()/np.percentile(abs(np.diff(x,2)),99.9)
        e=[20*np.log10(x[j:j+4800].std()+1e-9) for j in range(0,len(x)-4800+1,4800)]
        print(f"{k:9}{m:7}{s} {i.subtype} ch{i.channels} {len(x)/s:.3f}s rms {20*np.log10(x.std()):6.1f} peak {abs(x).max():.2f} seam {seam:.2f} swing {max(e)-min(e):4.1f} dB bands {B}")
        if m=='proxity' and k!='KeyStart' and seam>1: bad+=1
        if m=='proxity' and (s!=r or i.subtype!='PCM_16' or i.channels!=1 or abs(x).max()>.75 or abs(x.mean())>.002): bad+=1
        if k=='KeyStart': print('   ',[round(v) for v in e])
print('PASS' if not bad else f'FAIL {bad}')
