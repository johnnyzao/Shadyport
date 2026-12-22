"""Follow one engine order in a take and resample it to a fixed pitch."""
import sys,numpy as np
sys.path.insert(0,'.agents/skills/shadyport-sound/scripts'); import clean_sound as c
from scipy.ndimage import gaussian_filter1d
r=48000; O='output/proxity-engine/originals/'
def ridge(x,t0,t1,f0,lo,hi,jump=5.):
    n=6144; h=480; W=np.hanning(n); T=np.arange(t0,t1,h/r); f=f0; out=[]
    for t in T:
        a=int(t*r)-n//2; s=np.zeros(n); u=max(a,0); v=min(a+n,len(x)); s[u-a:v-a]=x[u:v]
        S=abs(np.fft.rfft(s*W,1<<16)); F=np.fft.rfftfreq(1<<16,1/r); m=(F>max(lo,f-jump))&(F<min(hi,f+jump)); w=S*m*np.exp(-((F-f)/jump)**2/2); f=F[w.argmax()]; out.append(f)
    return T,gaussian_filter1d(np.array(out),4)
def warp(x,T,f,ft):
    """Resample so the followed line stays at ft."""
    t=np.arange(T[0],T[-1],1/r); ph=np.cumsum(np.interp(t,T,f))/r; g=np.arange(ph[0],ph[-1],ft/r); return np.interp(np.interp(g,ph,t),np.arange(len(x))/r,x)
if __name__=='__main__':
    for n,t0,t1,f0,lo,hi in (('hard1',1.35,2.4,75,50,180),('hard1',3.1,4.8,110,70,200),('hard2',1.75,4.4,95,60,140),('hard3',1.95,4.8,85,60,170),('hard4',2.55,4.4,140,60,180),('start1',.95,1.7,65,40,120),('start4',.9,2.2,60,40,120)):
        x=c.read(O+n+'.mp3'); T,f=ridge(x,t0,t1,f0,lo,hi); y=warp(x,T,f,100.); y/=np.sqrt(np.convolve(y**2,np.ones(9600)/9600,'same'))+1e-9
        S=abs(np.fft.rfft(y*np.hanning(len(y)),1<<18))**2; F=np.fft.rfftfreq(1<<18,1/r); med=np.median(S[(F>20)&(F<600)]); pk=[]; Q=S*(F>15)*(F<800)
        for _ in range(12): i=Q.argmax(); pk.append((round(float(F[i]),1),round(float(10*np.log10(S[i]/med))))); Q[abs(F-F[i])<4]=0
        print(n,t0,t1,[round(v) for v in f[::12]],'len %.1f'%(len(y)/r),sorted(pk))
