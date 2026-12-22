import sys,json,os,urllib.request,glob
sys.path.insert(0,'.agents/skills/shadyport-sound/scripts')
import numpy as np
D='output/tartan-engine/originals'
if len(sys.argv)>1:
    for name,f in zip(('start','load'),sys.argv[1:]):
        seen=[]
        for g in json.load(open(f,encoding='utf-8'))['generation_links']:
            if g['generation_id'] in seen: continue
            seen.append(g['generation_id']); u=g['download_url']; assert u.startswith('https://elevenlabsusercontent.com/')
            open(f'{D}/{name}{len(seen)}-{g["generation_id"]}.mp3','wb').write(urllib.request.urlopen(urllib.request.Request(u,headers={'User-Agent':'Mozilla/5.0'}),timeout=30).read())
from clean_sound import read,SR,db
from PIL import Image,ImageDraw
from scipy.signal import spectrogram
rows=[]
F=sorted(glob.glob(D+'/*.mp3'));
from scipy.signal import butter,sosfiltfilt
for p in F:
    x=read(p)
    f,t,S=spectrogram(x,SR,'hann',12288,11520); S=10*np.log10(S[f<900]+1e-14)[::-1]; im=Image.fromarray(np.uint8(np.clip((S+115)/75,0,1)*255)).resize((1300,230)); e=abs(x[:len(x)//500*500]).reshape(-1,500).max(1); w=Image.new('L',(500,230)); d=ImageDraw.Draw(w)
    for i in range(500): h=float(e[int(i*len(e)/500)])*110; d.line((i,115-h,i,115+h),fill=255)
    r_=Image.new('L',(1810,236)); r_.paste(w,(0,0)); r_.paste(im,(510,0)); ImageDraw.Draw(r_).text((4,4),os.path.basename(p)[:7],fill=255); rows.append(r_)
    y=sosfiltfilt(butter(4,(25,1500),'bandpass',fs=SR,output='sos'),x)[::8]; r=SR/8; w=int(.5*r); out=[]
    for s in range(0,len(y)-w,int(.5*r)):
        q=y[s:s+w]*np.hanning(w); c=np.fft.irfft(abs(np.fft.rfft(q,2*w))**2)[:w]; c/=c[0]+1e-12; lo,hi=int(r/330),int(r/18); k=lo+c[lo:hi].argmax(); out.append(f'{r/k:.0f}/{c[k]:.2f}/{db((x[s*8:(s+w)*8]**2).mean()**.5):.0f}')
    print(os.path.basename(p)[:7],f'{len(x)/SR:.2f}s peak {db(abs(x).max()):.1f}',' '.join(out))
o=Image.new('L',(1810,236*len(rows)))
for i,r_ in enumerate(rows): o.paste(r_,(0,236*i))
o.save('output/tartan-engine/work/takes.png')
