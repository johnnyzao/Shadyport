"""Shared by the Mullet and the Boxer braids of Raven: head, painted hairline, two tones. T column of the saved level = 1 for the dark colour, 0 for the silver one."""
import sys,numpy as np
from pathlib import Path;HERE=Path(__file__).resolve().parent;sys.path.insert(0,str(HERE.parent/'scripts'));sys.dont_write_bytecode=True
from locks import *
head=Head(HERE/'raven_head.npz',centre=(0,-1.5,164.5));E=head.E
_z=np.load(HERE/'raven_head.npz');_D=_z['dens'];_E=_z['E']*100;_n=_D.shape[0]
def dens(P):
    q=unit(np.atleast_2d(P)-_E);rr=np.arccos(q[:,2].clip(-1,1))/2.6*.5;ph=np.arctan2(q[:,1],q[:,0]);return _D[((.5+rr*np.sin(ph))*_n).astype(int).clip(0,_n-1),((.5+rr*np.cos(ph))*_n).astype(int).clip(0,_n-1)]
_a=np.arange(-180,181,5.)
def _h(a):
    z=np.arange(156,173,.2);k=np.where(dens(np.array([head.side(a,q) for q in z]))>.12)[0];return z[k[0]] if len(k) else 172.
_l=np.array([_h(a) for a in _a]);_l=(_l+_l[::-1])/2;_l=np.array([np.mean(_l[max(0,i-2):i+3]) for i in range(len(_l))]);HL=lambda a:float(np.interp(a,_a,_l))   # even, the same on both sides
class Two(Cut):
    """a cut in two tones, with plaits"""
    plaits=();dark=1.
    def level(self,lv,**k):
        if not lv:return self.locks
        keep=self.locks;self.locks=[l for l in keep if not l.get('near')]   # finest strands only up close
        o=super().level(lv,**k);self.locks=keep;return o
    def full(self,lv):
        L=self.level(lv);V,N,U,F=[],[],[],[];T=[];b=0
        for l in L:
            v,n,u,f=self.mesh([l]);V.append(v);N.append(n);U.append(u);F.append(f+b);b+=len(v);T.append(np.full(len(v),float(l.get('dark',self.dark))))
        for p in self.plaits:
            v,n,u,f=p(lv);V.append(v);N.append(n);U.append(u);F.append(f+b);b+=len(v);T.append(np.full(len(v),self.dark))
        return *map(np.vstack,(V,N,U,F)),np.concatenate(T)
    def save(self,prefix,levels=4):
        for lv in range(levels):
            V,N,U,F,T=self.full(lv);np.savez(f'{prefix}{lv}.npz',V=V/100,N=N,U=U,F=F,T=T);print('LEVEL',lv,'triangles',len(F),'box',V.min(0).round(1),V.max(0).round(1))
        self.check()
