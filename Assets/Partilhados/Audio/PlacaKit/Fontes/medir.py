import glob,os,sys,numpy as np,av
def rd(p):
  c=av.open(p); a=[f.to_ndarray() for f in c.decode(audio=0)]; sr=c.streams.audio[0].rate; x=np.concatenate(a,1).astype(float); return (x.mean(0)/(32768 if abs(x).max()>2 else 1)),sr
if __name__=='__main__':
 for p in sorted(glob.glob('output/sons-placa-kit/bruto/*.mp3')):
  n_=os.path.basename(p)[:-4]
  if sys.argv[1:] and not any(n_.startswith(a) for a in sys.argv[1:]): continue
  x,sr=rd(p); h=sr//25; n=len(x)//h; e=20*np.log10(np.sqrt((x[:n*h].reshape(n,h)**2).mean(1))+1e-6)
  S=abs(np.fft.rfft(x))**2; f=np.fft.rfftfreq(len(x),1/sr)
  print(f'{n_:10s} {len(x)/sr:.2f} pico {20*np.log10(abs(x).max()+1e-9):5.1f}@{abs(x).argmax()/sr:.3f} cen {(S*f).sum()/S.sum():5.0f} <250 {S[f<250].sum()/S.sum():.2f} |',' '.join(f'{v:.0f}' for v in e))
