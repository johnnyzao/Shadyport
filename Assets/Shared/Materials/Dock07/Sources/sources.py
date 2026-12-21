import numpy as np
from scipy.ndimage import gaussian_filter
from PIL import Image
from pathlib import Path
rng=np.random.default_rng(77)
y,x=np.indices((1024,1024))
def f(s):
 a=gaussian_filter(rng.normal(size=x.shape),s,mode='wrap');return a/a.std()
grain=f(.6);patch=f(6);broad=f(32);streak=f((32,2))
for k,c,r,m in [('stone','A39D91',.8,0),('ochre','D27542',.79,0),('stripe','F3B632',.72,0),('white','E6E3D8',.72,0),('steel','ACB4B6',.32,1),('rubber','1B232B',.76,0),('glass','355568',.135,0),('light','FFE2A4',.36,0)]:
 p=Path('sources')/k;p.mkdir(parents=True,exist_ok=True)
 z=.08*grain+.05*patch+.06*broad;h=.06*grain+.04*patch
 if k=='ochre':
  weave=np.sin(x*np.pi/2)*np.cos(y*np.pi/2);z=.07*weave+.035*grain+.055*streak;h=.105*weave+.02*grain
 if k in ['stripe','white']:
  z-=.68*(grain+.68*patch>1.46);h=.14*grain+.035*patch
 if k=='glass':z=.025*streak+.04*broad;h=.002*streak
 if k=='steel':z=.035*streak+.03*grain;h=.013*grain
 if k=='light':z=.02*grain;h=.02*np.cos(x*np.pi/4)
 def save(n,a):Image.fromarray(np.uint8(np.clip(a,0,255))).save(p/(n+'.png'))
 save('basecolor',(1+z[:,:,None])*list(bytes.fromhex(c)));save('roughness',255*(r+.035*patch+.025*streak));save('metallic',x*0+255*m);save('height',255*(.5+h))
