"""Desert Hawk: provisional shot / dry-fire takes and derived contacts. PCM16 mono 48 kHz. Seeded, reproducible."""
import numpy as np, wave, sys, os
from scipy.signal import butter, sosfilt
SR=48000; out=sys.argv[1]; imp=sys.argv[2]; rng=np.random.default_rng(1218)
def t(n): return np.arange(int(n*SR))/SR
def bp(x,lo,hi,o=2): return sosfilt(butter(o,[lo,hi],'band',fs=SR,output='sos'),x)
def lp(x,f,o=2): return sosfilt(butter(o,f,'low',fs=SR,output='sos'),x)
def hp(x,f,o=2): return sosfilt(butter(o,f,'high',fs=SR,output='sos'),x)
def env(n,tau,att=0.0004):
    tt=t(n); return np.minimum(tt/att,1)*np.exp(-tt/tau)
def pad(x,n): y=np.zeros(int(n*SR)); y[:min(len(x),len(y))]=x[:len(y)]; return y
def at(x,sec,n): y=np.zeros(int(n*SR)); i=int(sec*SR); y[i:i+len(x)]=x[:len(y)-i]; return y
def sat(x,d): return np.tanh(x*d)/np.tanh(d)
def read(p):
    w=wave.open(p); a=np.frombuffer(w.readframes(w.getnframes()),'<i2').astype(float)/32768; return a
def write(name,x,peak_db=-3.0):
    x=x-np.mean(x); f=int(0.004*SR); x[-f:]*=np.linspace(1,0,f)
    x*=10**(peak_db/20)/max(1e-9,np.abs(x).max())
    w=wave.open(os.path.join(out,name),'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
    w.writeframes((np.clip(x,-1,1)*32767).astype('<i2').tobytes()); w.close()
    print('WAV',name,'%.3fs'%(len(x)/SR))
L=0.62
def shot(thump_hz=(96,42),thump_tau=.11,crack=1.0,body=1.0,tail_tau=.09,tail=.25,mech=.18,low=1.0,d=1.6):
    n=rng.standard_normal(int(L*SR))
    cr=hp(n,2200)*env(L,.0016)*crack*0.6
    bo=lp(n,2400)*env(L,.032)*body*1.8
    tt=t(L); f=thump_hz[1]+(thump_hz[0]-thump_hz[1])*np.exp(-tt/.03)
    th=np.sin(2*np.pi*np.cumsum(f)/SR)*env(L,thump_tau,.0015)*0.55*low
    ta=bp(n,180,900)*env(L,tail_tau,.004)*tail
    me=at(bp(rng.standard_normal(int(.03*SR)),2600,5200)*env(.03,.005),.012,L)*mech
    return sat(cr+bo+th+ta+me,d)
def room(x,taps=((.023,.32),(.041,.22),(.067,.15),(.093,.09)),lpf=3000):
    y=x.copy()
    for dly,g in taps: y+=g*lp(np.concatenate([np.zeros(int(dly*SR)),x])[:len(x)],lpf)
    return y
def lowshelf(x,g=1.6,f=160): return x+(g-1)*lp(x,f)
S={}
S['direto']=shot()
S['cinema']=room(lowshelf(shot(tail_tau=.16,tail=.32),1.5))
S['ancora']=shot(thump_hz=(84,36),thump_tau=.16,crack=.7,low=1.35,tail_tau=.11,d=1.9)
S['cais']=shot(mech=.55,crack=.9,tail_tau=.08)+at(bp(rng.standard_normal(int(.04*SR)),1800,4200)*env(.04,.007)*.35,.085,L)
x=shot(crack=1.1,body=1.3,tail_tau=.07,d=2.6); S['trovao']=x+0.28*lp(at(x,.11,L)[:len(x)],2200)
for k,v in S.items(): write(f'DesertHawk_Disparo_{k}.wav',v)
def dry(cin=False,tone=1.0):
    D=.30; a=bp(rng.standard_normal(int(.02*SR)),2200*tone,6000)*env(.02,.0025)
    b=bp(rng.standard_normal(int(.06*SR)),420,1500)*env(.06,.012)*.55
    c=bp(rng.standard_normal(int(.015*SR)),3000,7000)*env(.015,.0018)*.35
    x=at(a+pad(b,.02)[:len(a)],0.004,D)+at(b,0.004,D)+at(c,0.078,D)
    return room(x,lpf=2500) if cin else x
V={'direto':dry(),'cinema':dry(True),'ancora':lowshelf(dry(tone=.8),1.5),'cais':dry(tone=1.15),'trovao':sat(dry(),2.2)}
for k,v in V.items(): write(f'DesertHawk_Vazio_{k}.wav',v,-6.0)
# derived contacts (provisional) from the approved Estalo / Polpa banks
P=lambda k: read(os.path.join(imp,k+'.wav'))
C={'pedra':lp(P('wall_0'),2400)*1.2+0.3*bp(P('wall_1'),900,3000),
   'desconhecido':0.5*P('wall_0')+0.5*lp(P('wood_0'),3000),
   'chapa':hp(P('metal_1'),600)+0.4*bp(P('metal_0'),2500,7000),
   'janela':lp(P('glass_1'),5200)*np.exp(-t(len(P('glass_1'))/SR)/.12)+0.3*lp(P('person_0'),600),
   'pneu':lp(P('person_1'),700)*1.4+0.2*lp(P('wood_1'),300),
   'farol':0.7*hp(P('glass_0'),1400)+0.4*bp(P('metal_0'),1200,4000),
   'protecao':lp(P('metal_0'),1800)+0.6*lp(P('body_0'),900)}
for k,v in C.items(): write(f'Contacto_{k}.wav',v,-4.0)
