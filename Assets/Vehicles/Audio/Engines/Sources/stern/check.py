"""Check the layers: format, size, seam of each loop and evenness along it."""
import numpy as np, soundfile as sf
B="Assets/Vehicles/Audio/Engines/"; O="output/stern-engine/stern_"; ok=True
def seam(x, sr=48000):
    # biggest change of short spectrum between neighbours, at the seam against the rest of the loop
    n=1024 if len(x)>20000 else 512; y=np.r_[x,x]; w=np.hanning(n)
    sp=lambda i:np.sqrt(np.abs(np.fft.rfft(y[i:i+n]*w))+1e-4)
    fl=lambda i:np.linalg.norm(sp(i+n//2)-sp(i-n//2))
    c=len(x)-n//2; inside=[fl(i) for i in range(n,len(x)-2*n,n//2)]
    hf=np.abs(np.diff(y,2)); return max(fl(c+k) for k in(-n//4,0,n//4)),np.percentile(inside,99) if inside else 0,hf[len(x)-4:len(x)+3].max(),hf.max()
print("layer      seconds  bank   rms   bank   peak  seam/99% inside  click at seam/max  level range over 0.25 s, bank")
for n in "Idle KeyStart Torque Bass Exhaust Intake Shift".split():
    x,r=sf.read(O+n+".wav"); b,_=sf.read(B+"Lambo_"+n+".wav"); i=sf.info(O+n+".wav")
    d=lambda v:20*np.log10(np.sqrt((v**2).mean()))
    rg=lambda v:np.ptp([d(v[k:k+12000]) for k in range(0,len(v)-12000+1,6000)]) if len(v)>24000 else 0
    good=(r,i.channels,i.subtype)==(48000,1,"PCM_16") and abs(d(x)-d(b))<1.5 and abs(x).max()<.72
    s=("one shot" if n=="KeyStart" else "%.2f/%.2f  %.4f/%.4f"%seam(x))
    if n!="KeyStart": q=seam(x); good&=q[0]<=q[1]*1.15+.2 and q[2]<=q[3]
    ok&=good; print(f"{n:9} {len(x)/r:7.4f} {len(b)/r:7.4f} {d(x):6.1f} {d(b):6.1f} {20*np.log10(abs(x).max()):6.1f}  {s}   {rg(x):.1f} {rg(b):.1f}  {'PASS' if good else 'FAIL'}")
x,_=sf.read(O+"KeyStart.wav"); j=np.argsort(-np.abs(np.diff(x)))[:8]; print("biggest steps in KeyStart at",sorted(round(float(v)/48000,3) for v in j), np.abs(np.diff(x)).max().round(3))
from scipy.signal import butter,sosfiltfilt
l=sosfiltfilt(butter(4,150,"low",fs=48000,output="sos"),x); print("low band every 50 ms from 1.2 s",[int(20*np.log10(np.sqrt((l[k:k+2400]**2).mean())+1e-6)) for k in range(57600,len(x)-2400,2400)])
print("PASS" if ok else "FAIL")
