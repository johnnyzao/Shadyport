"""Strongest partials and early envelope of each take."""
import sys,numpy as np; sys.path.insert(0,'.agents/skills/shadyport-sound/scripts'); from clean_sound import read
from scipy.signal import find_peaks,welch
for n in ['start1','start2','start3','start4','load1','load2','load3','load4']:
    x=read(f'output/auroch-engine/originals/{n}.mp3'); y=x[4*48000:]
    f,P=welch(y,48000,nperseg=65536); L=10*np.log10(P+1e-15); p,_=find_peaks(L,prominence=9,distance=4); p=p[f[p]<1500]; p=p[np.argsort(-L[p])[:12]]; p.sort()
    print(n,' '.join('%.1f(%d)'%(f[i],L[i]-L.max()) for i in p))
    b=[10*np.log10(P[(f>=a)&(f<z)].sum()/P.sum()) for a,z in((20,60),(60,150),(150,500),(500,2000),(2000,8000))]; print('   bands',np.round(b,1))
    if n[0]=='s': print('   env50ms',[int(20*np.log10(x[i:i+2400].std()+1e-9)) for i in range(0,48000*3,2400)])
