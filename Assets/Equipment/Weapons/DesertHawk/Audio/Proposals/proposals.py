"""v2 (18/12): five DesertHawk shot proposals from the Deagle/Magnum ElevenLabs takes. Usage: python proposals.py <Audio dir> <preview dir>. Dry-fire proposals unchanged (v1)."""
from scipy.signal import resample_poly,butter,sosfilt
SR=48000;A,P=sys.argv[1],sys.argv[2]
def wr(p,x):
    o=wave.open(p,'wb');o.setnchannels(1);o.setsampwidth(2);o.setframerate(SR);o.writeframes((np.clip(x,-1,1)*32767).round().astype('<i2').tobytes());o.close();print(os.path.basename(p),'%.3fs pk %.2f'%(len(x)/SR,np.abs(x).max()))
def rd(p):
    w=wave.open(p);return np.frombuffer(w.readframes(w.getnframes()),'<i2').astype(float)/32768
def trim(x):
    e=np.abs(x);on=max(0,np.argmax(e>e.max()*.1)-int(.002*SR));x=x[on:]
    env=np.convolve(np.abs(x),np.ones(480)/480,'same');lim=env.max()*10**(-50/20)
    end=len(x)-np.argmax(env[::-1]>lim);x=x[:end].copy();f=int(.02*SR);x[-f:]*=np.linspace(1,0,f);return x
lp=lambda x,f:sosfilt(butter(2,f,'low',fs=SR,output='sos'),x)
def cut(x,keep,fade):
    y=x[:int(keep*SR)].copy();n=int(fade*SR);y[-n:]*=np.linspace(1,0,n)**2;return y
def room(x,lpf=3200,taps=((.019,.30),(.037,.21),(.061,.14),(.089,.08))):
    y=np.concatenate([x,np.zeros(int(.12*SR))])
    for d,g in taps: z=np.zeros_like(y);i=int(d*SR);z[i:i+len(x)]=x;y+=g*lp(z,lpf)
    return y
shelf=lambda x,g=1.4,f=150:x+(g-1)*lp(x,f)
sat=lambda x,d:np.tanh(x*d)/np.tanh(d)
pk=lambda x:float(np.abs(x).max())
T={}
for n,f in [('Deagle_A','deagle_a'),('Deagle_B','deagle_b'),('Magnum_A','magnum_a'),('Magnum_B','magnum_b')]:
    c=av.open(f'{A}/Originals/shot_{f}.mp3');x=np.concatenate([fr.to_ndarray().mean(0) for fr in c.decode(audio=0)]).astype(float)
    x=trim(resample_poly(x,160,147));T[n]=x;wr(f'{A}/DesertHawk_Shot_EL_{n}.wav',x)
old=rd(f'{A}/Previous/DesertHawk_Shot_EL_B.wav')
sub=lp(old,110);sub=sub/pk(sub)
dA=T['Deagle_A'];dB=T['Deagle_B']
anc=cut(dB,.6,.25);anc=anc+.32*pk(anc)*np.pad(sub,(0,max(0,len(anc)-len(sub))))[:len(anc)]
S={'direto':cut(dA,.55,.22),
   'cinema':cut(room(shelf(dA)),.95,.38),
   'DesertHawk':anc,
   'cais':cut(T['Magnum_B'],.6,.25),
   'trovao':cut(sat(T['Magnum_A']/pk(T['Magnum_A']),1.6)*pk(T['Magnum_A']),.5,.25)}
EN={'direto':'direct','cais':'wharf','trovao':'thunder'}  # file names; the preview keeps its own
ref=pk(S['direto'])
for k,x in S.items():
    x=x*ref/pk(x);f=int(.015*SR);x[-f:]*=np.linspace(1,0,f)
    wr(f'{A}/Proposals/DesertHawk_Shot_{EN.get(k,k)}.wav',x)
import shutil
for k in S: shutil.copy(f'{A}/Proposals/DesertHawk_Shot_{EN.get(k,k)}.wav',f'{P}/som/DesertHawk_Disparo_{k}.wav')
shutil.copy(f'{A}/Previous/DesertHawk_Shot_direct_v1.wav',f'{P}/som/DesertHawk_Disparo_anterior.wav')
