"""Measure the original takes and draw their spectrograms (takes.png)."""
import sys,os,glob,numpy as np
sys.path.insert(0,'.agents/skills/shadyport-sound/scripts'); import clean_sound as c
from PIL import Image,ImageDraw
from scipy.signal import spectrogram,butter,sosfiltfilt
r=48000; O='output/proxity-engine/'
fs=sys.argv[2:] or sorted(glob.glob(O+'originals/*.mp3')); W=Image.new('RGB',(1500,190*len(fs)))
def pic(x,n,h,top,lo,hi):
    F,T,S=spectrogram(x,r,nperseg=n,noverlap=n-h); q=10*np.log10(S[F<top]+1e-12)[::-1]; q=np.clip((q-lo)/(hi-lo),0,1)*255
    return Image.fromarray(q.astype('uint8')).resize((740,170))
for i,f in enumerate(fs):
    x=c.read(f); n=os.path.basename(f)
    W.paste(pic(x,8192,1024,400,-85,-30),(0,190*i+18)); W.paste(pic(x,1024,512,10000,-110,-45),(755,190*i+18)); ImageDraw.Draw(W).text((5,190*i+3),n+'  0-400 Hz | 0-10 kHz',fill='yellow')
    print(n,'%.2fs peak %.2f'%(len(x)/r,abs(x).max()),[round(20*np.log10(x[k:k+r//4].std()+1e-6)) for k in range(0,len(x)-r//4,r//4)])
    e=abs(sosfiltfilt(butter(4,[60,3000],'band',fs=r,output='sos'),x)); e=sosfiltfilt(butter(4,300,fs=r,output='sos'),e)[::24]; q=[]
    for k in range(0,len(e)-2000,2000):
        z=e[k:k+2000]-e[k:k+2000].mean(); a=np.correlate(z,z,'full')[1999:]; a/=a[0]; l=np.arange(8,170); j=l[a[l].argmax()]; q.append('%.0f/%.2f'%(2000/j,a[j]))
    u=np.pad(x[-5*r:],(0,max(0,5*r-len(x)))); P=abs(np.fft.rfft(u*np.hanning(5*r)))**2; G=np.fft.rfftfreq(5*r,1/r); T=P*(G>15)*(G<600); pk=[]
    for _ in range(6): j=T.argmax(); pk.append(float(round(G[j],1))); T[abs(G-G[j])<3]=0
    print('   pulse Hz/corr',q,'\n   peaks',pk,'bands dB',[round(10*np.log10(P[(G>=a)&(G<b)].sum()/P.sum())) for a,b in((20,120),(120,500),(500,2000),(2000,8000),(8000,24000))])
W.save(O+(sys.argv[1] if len(sys.argv)>1 else 'takes.png'))
