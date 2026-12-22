"""Level, pulse and spectrogram of WAV or MP3 files. look.py OUT.png MAXHZ files..."""
import sys,numpy as np; sys.path.insert(0,'.agents/skills/shadyport-sound/scripts'); from clean_sound import read
from PIL import Image,ImageDraw
from scipy.signal import spectrogram
out,top=sys.argv[1],float(sys.argv[2]); F=sys.argv[3:]; W,H=900,230; M=Image.new('RGB',(W*2,(H+20)*((len(F)+1)//2))); D=ImageDraw.Draw(M)
for k,f in enumerate(F):
    x=read(f); fr,t,S=spectrogram(x,48000,nperseg=8192,noverlap=7168); S=10*np.log10(S[fr<=top]+1e-14); S=(S-S.max()+70)/70
    im=Image.fromarray((np.clip(S,0,1)[::-1]*255).astype('u1')).resize((W-10,H)); X,Y=k%2*W,k//2*(H+20); M.paste(im,(X,Y+20)); D.text((X,Y+4),f'{f}  {len(x)/48000:.2f}s  0-{top:.0f} Hz',fill=(255,255,0))
    n=24000; e=[20*np.log10(x[i:i+n].std()+1e-9) for i in range(0,max(1,len(x)-n+1),n)]; P=[]
    for i in range(0,max(1,len(x)-n+1),n):
        y=x[i:i+n]; y=y-y.mean(); a=np.fft.irfft(abs(np.fft.rfft(y,1<<16))**2); a/=a[0]; l=np.arange(len(a)); q=(l>48000/400)&(l<48000/20); j=l[q][a[q].argmax()]; P.append('%d/%.2f'%(48000/j,a[j]))
    s=abs(np.fft.rfft(x))**2; g=np.fft.rfftfreq(len(x),1/48000); print(f[-14:],'%.2f'%(len(x)/48000),'dB',np.round(e).astype(int).tolist(),'pulse/strength',' '.join(P),'centre %d >2k %.1f'%((s*g).sum()/s.sum(),10*np.log10(s[g>2000].sum()/s.sum())))
M.save(out)
