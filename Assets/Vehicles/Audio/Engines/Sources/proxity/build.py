"""Build the seven engine layers and the demo from the original takes. Run from the project root.

python output/proxity-engine/build.py"""
import sys,numpy as np,soundfile as sf
sys.path.insert(0,'output/proxity-engine'); from track import c,ridge,warp
from scipy.signal import butter,sosfiltfilt
from scipy.ndimage import gaussian_filter1d
r=48000; O='output/proxity-engine/'; rng=np.random.default_rng(17)
take=lambda n: c.read(O+f'originals/{n}.mp3')
rms=lambda x: np.sqrt(np.mean(x**2)); dB=lambda v: 10**(v/20)
def level(x,target,ceil=.72):
    """Set the RMS and round only the peaks above the ceiling."""
    for _ in range(6):
        x=x*dB(target)/rms(x); k=ceil*.7; a=abs(x); x=np.where(a>k,np.sign(x)*(k+(ceil-k)*np.tanh((a-k)/(ceil-k))),x)
    return x
def eq(x,points,ring=True):
    """Zero-phase EQ in dB at the given frequencies. On a loop the filter is circular, so the seam stays closed."""
    p=0 if ring else r//2; y=np.pad(x,p); F=np.fft.rfftfreq(len(y),1/r); f,g=zip(*points)
    G=dB(np.interp(np.log(np.maximum(F,1)),np.log(f),g)); G[0]=0; y=np.fft.irfft(np.fft.rfft(y)*G,len(y)); return y[p:len(y)-p] if p else y
def steady(x,win=.06):
    """Even out the slow loudness of a revving take."""
    return x/(np.sqrt(gaussian_filter1d(x**2,win*r))+1e-9)
def close(x,fade):
    """Constant power crossfade of the end into the start."""
    n=int(fade*r); t=np.linspace(0,np.pi/2,n); y=x[:-n].copy(); y[:n]=y[:n]*np.sin(t)+x[-n:]*np.cos(t); return y

# Load: both revs of hard1, straightened to one pitch, then rebuilt from its own engine cycles.
FIRE=760/6.32; P=r/FIRE; pool=[]
for t0,t1,f0,lo,hi in ((1.40,2.36,75,50,180),(3.12,4.62,110,70,200)):
    T,f=ridge(take('hard1'),t0,t1,f0,lo,hi); pool.append(steady(warp(take('hard1'),T,f,FIRE)))
N=int(6.32*r); hop=int(round(P*8)); hops=N/hop; count=int(round(hops)); G=2*hop
out=np.zeros(N); win=np.sin(np.pi*(np.arange(G)+.5)/G)**2; used=[]
for k in range(count+1):
    at=int(round(k*N/count))%N; idx=(at+np.arange(G))%N; found=[]
    if k==count: break
    for _ in range(90):
        s=pool[rng.choice(2,p=[.35,.65])]; a=rng.integers(0,len(s)-G-int(4*P))
        if any(u is s and abs(v-a)<.10*r for u,v in used[-3:]): continue
        g=s[a:a+G]; ref=out[idx][:hop]
        if k:
            # line the engine cycle up with what already plays
            L=int(4*P); q=s[a:a+hop+L]; cc=np.correlate(q,ref,'valid'); j=cc.argmax(); g=s[a+j:a+j+G]; score=cc[j]/(rms(ref)*rms(g[:hop])*hop+1e-9)
            if k==count-1: e=out[(at+hop+np.arange(hop))%N]; score+=2*np.dot(e,g[hop:])/(rms(e)*rms(g[hop:])*hop+1e-9)
        else: j=0; score=1
        found.append((score,s,a+j,g))
        if k==0: break
    # Three aligned pieces of the same cycle: the engine adds up and the hiss does not.
    found.sort(key=lambda v:-v[0]); some=[]
    for v in found:
        if all(v[1] is not o[1] or abs(v[2]-o[2])>P*3 for o in some): some.append(v)
        if len(some)==3: break
    _,s,a,_=some[0]; used.append((s,a)); out[idx]+=sum(v[3] for v in some)/len(some)*win
p=3*r//10; w=np.r_[out[-p:],out,out[:p]]; loop=steady(w,.03)[p:-p]
torque=level(eq(loop,[(20,-30),(50,-14),(90,-9),(140,-5),(240,0),(500,2),(1400,2),(3000,-2),(5000,-8),(9000,-20),(14000,-50),(24000,-70)]),-16.6)
exhaust=level(eq(torque,[(20,0),(420,0),(560,-12),(1200,-45),(24000,-90)]),-15.4)

# Bass: the first orders of the load, written at a quarter of the firing rate like the other vans.
n=int(round(20*r/34)); t=np.arange(n)/n*20*2*np.pi; L=np.arange(N)/r; base=loop-loop.mean(); bass=np.zeros(n)
for k,g in ((1,1.),(2,.75),(3,.40),(4,.22)):
    a=np.dot(base,np.exp(-2j*np.pi*FIRE/2*k*L))/N; bass+=np.cos(k*t+np.angle(a))*g
bass=level(bass,-14.,.6)

# Intake: the air of a steady load take. It plays at a fixed pitch, so it carries no engine note.
x=take('load2')[int(1.*r):int(5.18*r)]; S=np.fft.rfft(x); A=abs(S)
S*=np.minimum(1,1.6*gaussian_filter1d(A,250)/(gaussian_filter1d(A,5)+1e-12)) # flatten the engine tones
x=np.fft.irfft(S,len(x)); intake=level(eq(close(x,.18),[(20,-80),(300,-34),(480,-9),(800,0),(2200,-2),(4900,-13),(8000,-34),(24000,-70)]),-15.9,.69)
intake=eq(intake,[(20,-60),(300,-20),(430,0),(3500,0),(5500,-14),(8000,-34),(24000,-60)]); intake*=dB(-15.9)/rms(intake) # remove what the rounding added

# Idle: settled part of start1, slowed by 2.3 % to meet the start.
x=take('start1')[int(3.9*r):int(9.9*r)]; k=58.6/60; x=np.interp(np.arange(0,len(x)-1,k),np.arange(len(x)),x)
TONE=[(20,-24),(45,-3),(70,0),(150,2),(400,1),(1500,-1),(3000,-4),(5000,-10),(8000,-22),(12000,-40),(24000,-70)]
idle=level(eq(close(steady(x,.35)*rms(x),.18),TONE),-22.3,.42)

# KeyStart: start4. The starter turns longer and the engine catches at 1.5 s.
x=eq(take('start4'),TONE[:-6]+[(1500,-2),(3000,-7),(5000,-13),(8000,-23),(12000,-40),(24000,-70)],False)
CLICK,A0,A1,CATCH=.290,.632,.888,1.000
def join(a,b,f=.012):
    m=int(f*r); u=np.linspace(0,1,m); return np.r_[a[:-m],a[-m:]*(1-u)+b[:m]*u,b[m:]]
s=lambda a,b: x[int(a*r):int(b*r)]
y=s(CLICK,A1)
for q in (.94,1.05,.97): y=join(y,s(A0-.012,A1)*q)
y=join(y,s(A1-.012,4.0)); catch=len(y)/r-(4.0-CATCH); lead=int(round((1.5-catch)*r)); print('lead',lead/r)
y=np.r_[np.zeros(lead),y] if lead>=0 else y[-lead:]
t=np.arange(len(y))/r; e=20*np.log10(np.sqrt(gaussian_filter1d(y**2,.05*r))+1e-9); tail=np.median(e[int(3.4*r):int(3.8*r)])
crank=20*np.log10(rms(y[int(.45*r):int(1.4*r)])); g=np.where(t<1.44,-26.5-crank,0); run=-25+(e-tail)*.5-e
b=np.clip((t-1.44)/.10,0,1); y=y*dB(g*(1-b)+run*b)
END=3.2; y=y[:int(END*r)]; t=t[:len(y)]; i=np.resize(idle,len(y))*dB(-2.7); b=np.clip((t-2.1)/.9,0,1)*np.pi/2; y=y*np.cos(b)+i*np.sin(b)
u=int(.004*r); y[:u]*=np.linspace(0,1,u); u=int(.20*r); y[-u:]*=np.cos(np.linspace(0,np.pi/2,u))**2; key=y

# Shift: synthetic driveline thump. Every car in the bank shares one synthetic 83 Hz tone; the game shapes it with Impact.
M=r; f=np.arange(M)/r*2*np.pi; sh=np.sin(83*f)+.22*np.sin(166*f+np.angle(np.dot(base,np.exp(-2j*np.pi*FIRE*L))))
wob=eq(rng.standard_normal(M),[(3,0),(6,-10),(12,-60),(24000,-120)]); shift=level(sh*(1+.06*wob/abs(wob).max()),-9.,.60)

for n,d in dict(Idle=idle,KeyStart=key,Torque=torque,Bass=bass,Exhaust=exhaust,Intake=intake,Shift=shift).items():
    d=d-d.mean(); sf.write(O+f'proxity_{n}.wav',d,r,subtype='PCM_16')

# Demo: about 10 s through the layer gains and pitches of ShadyportCar.cpp and the gearbox the van uses in the game.
LAYERS=dict(Idle=idle,Torque=torque,Exhaust=exhaust,Bass=bass,Intake=intake,Shift=shift); D=10.2; H=240; dt=H/r; LIM=(.32,.58,.81,1.); SHIFT=.44
unit=lambda v:min(1.,max(0.,v)); gear=1; rev=v=sh_=frm=hold=0.; tracks={k:[] for k in LAYERS}; ig=[]; left=len(key)/r; log=[]
for i in range(int(D/dt)):
    now=i*dt; gas=1. if 4.0<=now<8.3 else 0.
    v=unit(v+dt*(.125*gas if gas else (-.05 if now>=8.3 else 0))); hold-=dt
    if hold<=0 and gear<4 and v>=LIM[gear-1]: gear+=1; frm=rev; sh_=SHIFT; hold=1.05; log.append(round(now,2))
    ph=unit(1-sh_/SHIFT); dip=4*ph*(1-ph); cut=dip*dip; con=unit(1-(ph-.81)**2/.0361); hit=.55*con*con if sh_>0 else 0.
    wheel=v/LIM[gear-1]; target=unit(wheel+gas*.23*unit(1-wheel*1.65)); b=ph*ph*(3-2*ph)
    rev=frm+(target-frm)*b if sh_>0 else rev+(target-rev)*unit(dt*(7 if target>rev else 5))
    load=gas*(1-.45*cut); sh_=max(0.,sh_-dt); left=max(0.,left-dt); run=max(1-unit(left/.2),min(1.,v*12))
    ig.append(.34*(1-.8*run)); rg=.31+.21*rev; pull=load*(.66+.34*rev); d=1-.26*cut; eg=run*rg*d; lg=eg; rate=.31+.82*rev
    air=.007*pull+.015*pull*rev+.002*rev+.007*cut
    for k,g,p in (('Idle',run*(.24-.21*rev),1+.88*rev),('Torque',eg*(1.35*.105*rev+.60*pull+.008),rate),('Exhaust',lg*(.012+.135*rev*(1-.57*load)),rate),
                  ('Bass',lg*4*(.010+.015*pull+.021*rev)*min(1,rev*4),.248+1.752*rev),('Intake',eg*10*air,1.),('Shift',run*.034*hit,1.)): tracks[k].append((g,p))
M=len(ig)*H; at=np.arange(M)/H; mix=np.zeros(M); mix[:len(key)]=key; mix*=np.interp(at,np.arange(len(ig)),ig)
for k,x in LAYERS.items():
    g,p=np.array(tracks[k]).T; g=np.interp(at,np.arange(len(g)),g); pos=np.cumsum(np.interp(at,np.arange(len(p)),p)); mix+=g*np.interp(pos%len(x),np.arange(len(x)+1),np.r_[x,x[0]])
u=int(.25*r); mix[-u:]*=np.linspace(1,0,u); mix*=.7/abs(mix).max(); sf.write(O+'proxity_demo.wav',mix,r,subtype='PCM_16'); print('demo %.2f s, shifts at'%(M/r),log)
