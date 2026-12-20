import sys
from PIL import Image
import numpy as np
im=np.asarray(Image.open(sys.argv[1]).convert('RGB')).astype(float)/255
g,b=im[...,1],im[...,2]
metal=b>0.5
r=np.where(metal,np.clip(0.30+0.9*g,0.30,0.62),np.clip(0.48+1.0*g,0.48,0.85))
out=np.stack([np.ones_like(g)*0+1.0*0, r, b],-1)  # R unused (no AO)
out[...,0]=1.0
Image.fromarray((out*255+0.5).astype('uint8')).save(sys.argv[2])
print('metal frac %.2f rough mean metal %.2f dielectric %.2f'%(metal.mean(),r[metal].mean(),r[~metal].mean()))
