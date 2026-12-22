import bpy,sys,numpy as np
from pathlib import Path
out=Path(sys.argv[-1]).resolve()
o=next(o for o in bpy.context.scene.objects if o.get('raven_generator')=='bob_v1')
p=np.empty(len(o.data.points)*3,'f')
o.data.position_data.foreach_get('vector',p)
x=(p.reshape(-1,28,3)*100-[0,2.43,160.16])/[.98,.98,1.015]+[0,.16,153.13]
assert len(x)==47520 and np.isfinite(x).all()
print('Bounds',x.min((0,1)),x.max((0,1)))
r=np.empty(p.size//3,'f')
o.data.attributes['radius'].data.foreach_get('value',r)
# Close the part-to-temple seam under Unreal strand rasterization.
front=(x[:,-1,1]<-1.6) & (x[:,-1,2]>156)
arch=np.exp(-((np.abs(x[:,:,0])-4.7)/3.3)**2-((x[:,:,2]-167.9)/2.9)**2)
w=arch*front[:,None]*np.minimum(np.arange(28)/4,1)
x[:,:,2]+=.83*w
x[:,:,1]-=.31*w
# Preserve endpoints and add the most displaced sample on each polyline.
rows=np.arange(len(x))[:,None]
idx=np.arange(28)[None,:]
keep=np.zeros(x.shape[:2],bool)
keep[:,[0,-1]]=True
for count in range(2,17):
    left=np.maximum.accumulate(np.where(keep,idx,0),axis=1)
    right=np.minimum.accumulate(np.where(keep,idx,27)[:,::-1],axis=1)[:,::-1]
    chord=x[rows,right]-x[rows,left]
    rel=x-x[rows,left]
    t=np.clip((rel*chord).sum(2)/np.maximum((chord*chord).sum(2),1e-12),0,1)
    error=np.linalg.norm(rel-chord*t[:,:,None],axis=2)
    if count==16:break
    keep[np.arange(len(x)),np.where(keep,-1,error).argmax(1)]=True
print('Maximum error mm',error.max()*10)
x=x[keep].reshape(len(x),16,3)
r=r.reshape(keep.shape)[keep]
with out.open('wb') as f:
    np.array(x.shape[:2],'<i4').tofile(f)
    (x[:,:,[1,0,2]]*[-1,1,1]).astype('<f4').tofile(f)
    (r*149).astype('<f4').tofile(f)
