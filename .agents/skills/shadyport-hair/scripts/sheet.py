"""Paints the lock sheet of the game, T_Hair_Locks, strand by strand from numbers. python sheet.py <out.png>
Every cut shares it and its columns are fixed in locks.py, so remake it only for a new kind of strand. Root at the top.
R tone of the strand, G shade between strands, B sideways slope, A cover."""
import sys,numpy as np,cv2
rng=np.random.default_rng(23);W,H=2048,1024;SS=2
# kind: x0,x1 in pixels, strands, clumps, how much the tip narrows
C=[(0,220),(220,440),(440,660),(660,880),(880,1100),(1100,1320),(1320,1480),(1480,1640),(1640,1760),(1760,1880),(1880,1964),(1964,2048)]
tone=np.zeros((H*SS,W*SS),np.float32);hei=tone.copy();idm=tone.copy();alpha=tone.copy()
ss=lambda t:np.clip(t,0,1)**2*(3-2*np.clip(t,0,1))
for ci,(a,b) in enumerate(C):
    w=b-a;thin=w<100;mid=100<=w<170;nc=3 if thin else 5 if mid else int(rng.integers(7,10));ns=60 if thin else 230 if mid else 640
    t=np.linspace(0,1,60);bend=rng.uniform(-.16,.16)*(0 if ci<6 and ci%2 else 1);cx=np.sort(rng.uniform(-.8,.8,nc));cx=np.linspace(-.8,.8,nc)*.75+cx*.25;tipx=cx*rng.uniform(.10,.30)+bend*1.2+rng.normal(0,.04,nc);cl=np.where(np.abs(cx)<.45,rng.uniform(.93,.985,nc),rng.uniform(.88,.97,nc));cl[rng.integers(nc)]=.985;ct=rng.uniform(.0,1,nc);ch=rng.uniform(0,1,nc);cph=rng.uniform(0,6.28,nc)
    S=[]
    for k in range(ns):
        c=rng.integers(nc);u0=np.clip(cx[c]+rng.normal(0,.62/nc*1.25),-.93,.93);L=np.clip(cl[c]-abs(rng.normal(0,.028)),.35,.985);q=t*L/.985
        join=ss((t-.46)/.60);end=tipx[c]+rng.normal(0,.012)
        x=u0*(1-join)+end*join+.045*np.sin(t*3.6+cph[c])*t+rng.normal(0,.012)*np.sin(t*7+rng.uniform(0,6));S.append((ch[c]*.8+rng.uniform(0,.42)-abs(u0-cx[c])*.5,c,x,q,L))
    if not thin:
        for k in range(ns//60):   # few loose strands leaving the outline
            u0=rng.uniform(-.8,.8);L=rng.uniform(.75,.98);S.append((1.05,rng.integers(nc),u0*(1-.55*ss(t))+rng.normal(0,.08)*t**2+bend*t,t*L/.985,L))
    S.sort(key=lambda s:s[0]);X0=(a+b)/2;hw=w/2-7
    for z,c,x,q,L in S:
        px=np.stack([(X0+x*hw)*SS,(6+q*(H-14))*SS],1);wd=(2.9 if not thin else 2.5)*SS*.72;v=.5+.46*(ct[c]-.5)+rng.normal(0,.085);
        for j in range(0,59,3):
            pt=(px[j:j+4]*16).round().astype(np.int32).reshape(-1,1,2);f=j/59;th=max(1,int(round(wd*(1-.45*ss((f-.6)/.4)))));
            kw=dict(isClosed=False,thickness=th,lineType=cv2.LINE_AA,shift=4)
            cv2.polylines(alpha,[pt],color=1.,**kw);cv2.polylines(tone,[pt],color=float(v),**kw);cv2.polylines(hei,[pt],color=float(np.clip(z,0,1.1)),**kw);cv2.polylines(idm,[pt],color=float(np.clip(ct[c]*.7+rng.uniform(0,.3),0,1)),**kw)
r=lambda m:cv2.resize(m,(W,H),interpolation=cv2.INTER_AREA);A,TN,HE,ID=map(r,(alpha,tone,hei,idm))
def fill(m):   # colour runs past the edge, so no dark rim in the mips
    s=np.zeros_like(m);k=np.zeros_like(m)
    for g in(2,8,30):b,c=cv2.GaussianBlur(m*A,(0,0),g),cv2.GaussianBlur(A,(0,0),g);s=np.where(k>0,s,np.where(c>1e-3,b/np.maximum(c,1e-3),0));k=np.maximum(k,c>1e-3)
    return np.where(A>.02,m/np.maximum(A,.02),s)
A=A.clip(0,1);TN,HE,ID=map(fill,(TN,HE,ID));y=np.linspace(0,1,H)[:,None]
occ=np.clip(1-(cv2.GaussianBlur(HE,(0,0),8)-HE)*2.3,.28,1);tn=np.clip(TN*.95+.33,0,1)*(.58+.42*occ);ao=np.clip(occ*(.50+.50*ss(y/.22)),0,1);sm=(1-.45*ss((y-.75)/.25))*(.8+.2*TN)
h=cv2.GaussianBlur(HE,(0,0),1.15)*9;gx=np.gradient(h,axis=1);nx=(-gx*.42).clip(-.55,.55);A2=np.clip(A*1.15,0,1)*np.clip((y-.045*ID)/.03,0,1)
b8=lambda x:(np.clip(x,0,1)*255+.5).astype('u1').astype(np.float32)/255
B,AL,G_,O=b8(tn),b8(A2),b8(nx*.5+.5),b8(ID);tone=np.clip(B*(.88+.18*O),0,1)
cv2.imwrite(sys.argv[1],(np.dstack([G_,b8(ao),tone,AL])*255+.5).astype('u1'))
