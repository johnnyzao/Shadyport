"""Clean sounds for Painkillers (2.0 and 2.5 s), Plate (2.0 s) and Kit (5.0 and 5.5 s): only the main actions, with silence between them.
The five proposals share the same actions and differ only in timbre. Usage: python mix.py <output folder>."""
import sys,os,glob,numpy as np,soundfile as sf
from scipy.signal import lfilter,butter,sosfilt,resample_poly,resample
A=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,os.path.join(A,'../PlateKit/Sources'))
from measure import rd
SR=48000
def forca(y,w=.1):
    """Highest perceived volume over 100 ms, with K weighting."""
    y=lfilter([1.53512485958697,-2.69169618940638,1.19839281085285],[1,-1.69065929318241,.73248077421585],y); y=lfilter([1,-2,1],[1,-1.99004745483398,.99007225036621],y)
    n=int(w*SR); y=np.pad(y,(0,max(0,n-len(y)))); c=np.cumsum(np.r_[0,y*y]); return -.691+10*np.log10((c[n:]-c[:-n]).max()/n+1e-12)
C={}
def fonte(n):
    if n not in C:
        x,sr=rd(f'{A}/raw/{n}.mp3'); C[n]=resample_poly(x,SR//300,sr//300)
    return C[n]
def evento(n,pre,pos,tom=0,lp=0,hp=70):
    """Cuts out a single hit around the peak, with clean fade-in and fade-out. Returns the sound and the peak index."""
    x=fonte(n); x=resample(x,int(len(x)*2**(-tom/12))) if tom else x
    a=abs(x).argmax(); i=max(0,a-int(pre*SR)); s=np.pad(x[i:a+int(pos*SR)],(0,240)).copy(); p=a-i
    s=sosfilt(butter(2,hp,'highpass',fs=SR,output='sos'),s)
    if lp: s=sosfilt(butter(2,lp,'lowpass',fs=SR,output='sos'),s)
    e=max(48,int(p*.6)); s[:e]*=np.linspace(0,1,e)**2; f=int(.6*(len(s)-p)); s[-f:]*=np.cos(np.linspace(0,np.pi/2,f))**2
    return s*10**((-20-forca(s))/20),p
def poe(y,em,db,s,p):
    i=round(em*SR)-p; j=max(0,-i); i=max(0,i); s=s[j:j+len(y)-i]; y[i:i+len(s)]+=s*10**(db/20)
ALVO={'pills':-20.,'placa':-19.,'kit':-21.}   # in the file; the game plays at 0.14
def acabar(y,alvo):
    for _ in range(8):
        y=y*10**((alvo-forca(y))/20); k=abs(y)>.45; y[k]=np.sign(y[k])*(.45+.17*np.tanh((abs(y[k])-.45)/.17))
    y[:2]=y[-240:]=0; return y
# tone in semitones, lp cuts highs, tail multiplies the duration, body adds bass to the main hit
V={'direto': dict(tom=0,lp=0,cauda=1,corpo=None),
   'cinema': dict(tom=-3,lp=0,cauda=1.5,corpo=-5),
   'curto':  dict(tom=0,lp=0,cauda=.5,corpo=None),
   'macio':  dict(tom=-1,lp=1500,cauda=1,corpo=None),
   'firme':  dict(tom=2.5,lp=0,cauda=.8,corpo=None,hp=220)}
def acoes(v,k):
    d=[0,-.35,.35][k]
    def L(y,n,em,db,pre=.012,pos=.16,**o):
        poe(y,em,db,*evento(n[k],pre,max(.04,pos*v['cauda']),v['tom']+d,v['lp'],v.get('hp',70)))
    def G(y,em,db):
        if v['corpo'] is not None: poe(y,em,db+v['corpo'],*evento(['tap3','tap1','tap4'][k],.006,.2,-7,300))
    return L,G
def instante(c,dur):
    u=.885*c/4.54 if c<4.54 else .885+.115*(c-4.54)/.36
    return .28+u*(dur-.48)
def pills(v,k,dur=2.):
    y=np.zeros(round(dur*SR)); L,G=acoes(v,k); T=lambda t:.28+(t-.28)*(dur-.48)/1.52
    L(y,['cap2','cap3','cap4'],T(.590),-2,pos=.09)                    # abrir o frasco
    L(y,['shut1','shut3','shut2'],T(.955),-6,pos=.08)                 # fechar o frasco
    L(y,['crunch1','crunch2','crunch3'],T(1.415),0,pre=.015,pos=.07)  # trincar
    return acabar(y,ALVO['pills'])
def placa(v,k,dur=2.):
    y=np.zeros(round(dur*SR)); L,G=acoes(v,k)
    L(y,['snap2','snap1','snap3'],1.215,-4,pre=.05,pos=.16)  # enfiar a placa
    L(y,['pat3','pat4','pat2'],1.507,0,pos=.15); L(y,['clack2','clack4','clack3'],1.507,-5,pre=.008,pos=.08); G(y,1.507,0)  # assentar
    return acabar(y,ALVO['placa'])
def kit(v,k,dur=5.):
    y=np.zeros(round(dur*SR)); L,G=acoes(v,k); T=lambda c:instante(c,dur)
    L(y,['open2','open3','open2'],T(1.00),-2,pos=.15)                 # abrir a mala
    L(y,['pull2','pull3','pull1'],T(1.64),-6,pre=.07,pos=.13/max(1,v['cauda']))         # tirar o curativo
    L(y,['pat2','pat4','pat2'],T(2.15),-3,pos=.12); L(y,['glue1','glue4','glue3'],T(2.15)+.02,-8,pre=.05,pos=.07)  # colar
    L(y,['tap1','tap3','tap2'],T(4.295),0,pos=.18); G(y,T(4.295),0)  # fechar a mala
    return acabar(y,ALVO['kit'])
JOGO={'pills':(pills,(20,25)),'placa':(placa,(20,)),'kit':(kit,(50,55))}
if __name__=='__main__':
    o=sys.argv[1]; os.makedirs(o,exist_ok=True)
    for n,(f,D) in JOGO.items():
        for p,v in V.items():
            for q in D:
                for k in range(3): sf.write(f'{o}/{n}-{p}-{q}-{"ABC"[k]}.wav',f(v,k,q/10),SR,subtype='PCM_16')
