# Measure the motion of the two current atlases, frame by frame.
import numpy as np, cv2, json
from pathlib import Path
D=Path(__file__).resolve().parents[1]
def cells(n,count):
    a=cv2.cvtColor(cv2.imread(str(D/n),-1),cv2.COLOR_BGRA2RGBA)
    return [a[i//8*256:i//8*256+256,i%8*256:i%8*256+256].astype(np.float32) for i in range(count)]
def comps(m,lo):
    n,l,s,c=cv2.connectedComponentsWithStats(m.astype(np.uint8),connectivity=8)
    return sorted([(int(s[i,4]),c[i],s[i,:4],l==i) for i in range(1,n) if s[i,4]>=lo],key=lambda q:-q[0])
def kill():
    out=[]
    for i,c in enumerate(cells('BleedFall.png',52)):
        r,g,b,a=[c[...,k] for k in range(4)]; pk=max(a.max(),1)
        solid=a>.8*pk
        green=solid&(g>r*1.12)&(g>b*1.02)&(g>70)
        body=cv2.morphologyEx((solid&~green).astype(np.uint8),cv2.MORPH_OPEN,np.ones((5,5)))
        q=comps(body,900)
        box=[int(v) for v in q[0][2]] if q else None
        red=solid&(r>150)&(g<90)
        lvl=None
        if q:
            m=q[0][3]; lvl=round(float((red&m).sum()/m.sum()),3)
        notes=[[round(float(k[1][0]),1),round(float(k[1][1]),1),k[0]] for k in comps(green,14)]
        out.append(dict(i=i,box=box,red=lvl,peak=float(pk),notes=notes))
    return out
def shield():
    out=[]
    for i,c in enumerate(cells('PierceShield.png',50)):
        a=c[...,3]; pk=max(a.max(),1); q=comps(a>.55*pk,350)
        rows=[]
        for k in q:
            (x,y),(w,h),an=cv2.minAreaRect(np.argwhere(k[3])[:,::-1].astype(np.float32))
            m=cv2.moments(k[3].astype(np.uint8),True); th=.5*np.degrees(np.arctan2(2*m['mu11'],m['mu20']-m['mu02']))
            rows.append([k[0],round(float(k[1][0]),1),round(float(k[1][1]),1),round(float(th),1)])
        r,g,b=c[...,0],c[...,1],c[...,2]; mm=a>.55*pk
        out.append(dict(i=i,peak=float(pk),frag=rows,blue=round(float((mm&(b>150)).sum()/max(mm.sum(),1)),3)))
    return out
if __name__=='__main__':
    k,s=kill(),shield()
    for f in k: print(f['i'],f['box'],f['red'],[(n[0],n[1],n[2]) for n in f['notes']])
    for f in s: print(f['i'],f['blue'],f['frag'])
