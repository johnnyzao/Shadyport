"""House furniture sheet, 1024: wood, plywood, blackened steel, runner. OpenGL normal. Procedural; the concept only gives low-frequency tone."""
import cv2, numpy as np, json
N=1024; PAD=5; rng=np.random.default_rng(80)
R=dict(slats=(6,6,634,654),board=(652,6,366,654),ply=(6,672,378,240),rail=(396,672,622,28),post=(396,710,622,28),edge=(396,748,622,28),bevel=(396,786,622,12),
 handle=(396,808,412,36),metal=(818,808,200,36),plinth=(396,854,622,50),runner=(396,914,622,34),plyedge=(396,958,622,12),dark=(396,980,622,38),back=(6,922,378,96))
col=np.zeros((N,N,3),'f4'); H=np.zeros((N,N),'f4'); ro=np.ones((N,N),'f4')*.6; me=np.zeros((N,N),'f4'); ao=np.ones((N,N),'f4')
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def an(h,w,sx,sy):
    p=int(3*max(sx,sy))+2; a=cv2.GaussianBlur(rng.standard_normal((h+2*p,w+2*p)).astype('f4'),(0,0),sigmaX=sx,sigmaY=sy)[p:p+h,p:p+w]; return (a-a.mean())/(a.std()+1e-6)
def put(n,c,h,r,m,a=None):
    x,y,w,hh=R[n]; s=np.s_[y-PAD:y+hh+PAD,x-PAD:x+w+PAD]; e=lambda v:np.pad(v,((PAD,PAD),(PAD,PAD))+((0,0),)*(v.ndim-2),'edge')
    col[s]=e(c);H[s]=e(h);ro[s]=e(r);me[s]=e(m)
    if a is not None: ao[s]=e(a)
con=cv2.imread('concept.png')[:,:,::-1].astype('f4')/255; K=con.shape[1]/1344
def rect(q,w,h):
    M=cv2.getPerspectiveTransform((np.array(q,'f4')*K),np.array([[0,0],[w,0],[w,h],[0,h]],'f4')); return cv2.warpPerspective(con,M,(w,h),flags=cv2.INTER_CUBIC).clip(0,1)
front=rect([(158.8,194),(432.7,236),(423,579),(169.6,510)],634,654)
side=rect([(446,224),(541.5,179),(523,524),(436,601)],366,654)
MEAN=np.array([np.median(front[...,k]) for k in range(3)],'f4'); print('mediana frente',MEAN*255,'lado',np.median(side,(0,1))*255)
WOOD=MEAN**2.2*np.array([.86,.79,.60],'f4')     # linear, warmed: the studio light adds blue
def wood(h,w,k=1.,bend=1.):
    """Grain along y."""
    warp=(an(h,w,26*k,150*k)*7+an(h,w,9*k,70*k)*1.6)*bend
    xx,yy=np.meshgrid(np.arange(w,dtype='f4'),np.arange(h,dtype='f4')); samp=lambda a:cv2.remap(a.astype('f4'),xx+warp,yy,1,borderMode=cv2.BORDER_REFLECT)
    ring=samp(np.sin((xx/(13*k)+an(h,w,40*k,260*k)*1.6)*2*np.pi)); fib=samp(an(h,w,1.0,26*k)*.7+an(h,w,2.4,70*k)*.5); fine=samp(an(h,w,.6,8*k)); pore=ss(1.7,2.5,samp(an(h,w,.62,7)))
    tone=an(h,w,18*k,60*k)
    streak=ss(.7,2.3,samp(an(h,w,3.2*k,90*k)))
    v=1+ring*.08+fib*.14+fine*.085+tone*.10-pore*.22-streak*.13; hue=(tone*.7+ring*.4+fib*.25)*.055; v=v+1.1*(v-cv2.GaussianBlur(v.astype('f4'),(0,0),sigmaX=1.4,sigmaY=.6))
    c=WOOD*np.clip(v,.15,3)[...,None]**np.array([.92,1.08,1.2],'f4')*np.stack([1+hue*.3,1+hue,1+hue*1.6],2)
    return np.clip(c,.004,.9),fib*.30+fine*.30-pore*1.3,np.clip(.47+fine*.02-fib*.015+pore*.12,.2,.9)
def knot(c,h,x,y,r):
    yy,xx=np.mgrid[:c.shape[0],:c.shape[1]]; d=np.hypot((xx-x),(yy-y)/1.7)/r+an(*c.shape[:2],3,3)*.06
    k=np.exp(-d**2*1.1); c*=(1-.55*k*(.8+.2*np.sin(d*7)))[...,None]; h-=k*.8
# slats: 12, tone per slat from the concept
x,y,w,h=R['slats']; c,hh,r=wood(h,w); xs=np.arange(w)
low=cv2.GaussianBlur(front**2.2,(0,0),3); lum=low.mean(2); sw=w/12
st=np.array([np.median(lum[:,int(i*sw+sw*.3):int(i*sw+sw*.7)]) for i in range(12)]); base=np.poly1d(np.polyfit(range(12),st,1))(range(12)); st=np.clip(1+(st/base-1)*1.0,.75,1.3); print('ripas',st.round(2))
pick=rng.permutation(12)
for i in range(12):
    a,b=int(round(i*sw)),int(round((i+1)*sw)); q,hq,rq=wood(h,b-a+8,.8,.32); g=(st[i]-1)*.35; c[:,a:b]=q[:,4:4+b-a]*st[i]*np.array([1,1+g*.5,1+g],'f4'); hh[:,a:b]=hq[:,4:4+b-a]; r[:,a:b]=rq[:,4:4+b-a]
A=np.ones((h,w),'f4')
knot(c,hh,4.55*sw,150,6); knot(c,hh,9.5*sw,170,7); knot(c,hh,2.4*sw,395,5); knot(c,hh,7.6*sw,560,5)
for i in range(1,12):
    d=np.abs(xs-i*sw); g=np.exp(-(d/1.6)**2); lip=np.exp(-((d-3.4)/1.3)**2)
    c*=(1-.86*g)[None,:,None]; c*=(1+.10*lip)[None,:,None]; hh+=(-9*g)[None]; r+=(.25*g)[None]; A*=(1-.6*g)[None]
yy,xx=np.mgrid[:h,:w]
for i in range(3):
    d=((xx-w/2)/150)**2+((yy-(i+.5)*h/3)/34)**2; p=np.exp(-d); r-=p*.09; c*=(1-.05*p)[...,None]
for v0 in (653.1,434.6,216.0):   # contact shadow of the gap under each drawer, survives real-time light
    g=np.exp(-(np.clip(v0+.5-np.arange(h),0,None)/4.2)**2)*(np.arange(h)<=v0+1.2); c*=(1-.93*g)[:,None,None]; A*=(1-.7*g)[:,None]
put('slats',c,hh,r,np.zeros((h,w),'f4'),A)
# plain board: grain and hue
x,y,w,h=R['board']; c,hh,r=wood(h,w,1.25); sd=np.median(side,(0,1))**2.2; put('board',c*.93,hh*.8,r,np.zeros((h,w),'f4'))
def strip(n,seedk=1.):
    x,y,w,h=R[n]; c,hh,r=wood(w,h,seedk); return [np.swapaxes(v,0,1).copy() for v in (c,hh,r)]
def dent(c,hh,r,cx,cy,rx,ry):
    H_,W_=hh.shape; yy,xx=np.mgrid[:H_,:W_]; j=an(H_,W_,2.2,2.2)*.13; d=np.hypot((xx-cx)/rx,(yy-cy)/ry)+j; m=ss(1.1,.45,d)*.85
    c[:]=c*(1-m[...,None])+m[...,None]*(np.array([.47,.245,.125],'f4')*(1+.16*an(H_,W_,5,.8))[...,None]); rim=np.exp(-((d-1.05)/.16)**2); c*=(1-.42*rim)[...,None]
    hh-=ss(1.1,.1,d)*9; r+=m*.2
for n in ('edge','rail','post'):
    c,hh,r=strip(n)
    if n=='rail': dent(c,hh,r,.78*622,2,13,11)          # u left->right, v top->bottom
    if n=='post': dent(c,hh,r,.87*622,26,12,13)         # u top->bottom, v: viewer's right edge at the bottom of the strip
    put(n,c,hh,r,np.zeros_like(hh))
c,hh,r=strip('bevel'); wv=np.clip(1.75+.32*an(*hh.shape,16,1.5),1.1,2.4); put('bevel',c*wv[...,None]*np.array([.93,1.03,1.16],'f4'),hh*.3,r-.04,np.zeros_like(hh))
# plywood
def ply(h,w):
    s,hs,_=wood(h,w,2.2); g=s.mean(2)/s.mean(); q=(1+(g-1)*.38)[...,None]*np.array([.60,.415,.235],'f4'); return q,hs*.25,np.ones((h,w),'f4')*.62
x,y,w,h=R['ply']; c,hh,r=ply(w,h); c,hh,r=[np.swapaxes(v,0,1) for v in(c,hh,r)]; put('ply',c,hh,r,np.zeros((h,w),'f4'))
x,y,w,h=R['plyedge']; c=np.ones((h,w,3),'f4')*np.array([.64,.46,.28],'f4'); c*=(1-.28*((np.arange(h)//2)%2))[:,None,None]; c*=(1+.05*an(h,w,20,.8))[...,None]; put('plyedge',c,np.zeros((h,w),'f4'),np.ones((h,w),'f4')*.7,np.zeros((h,w),'f4'))
# blackened steel: dark coating, bare metal only at the contacts
def black(h,w,edge,b=.016):
    n=an(h,w,5,3); f=an(h,w,14,.7); c=np.ones((h,w,3),'f4')*np.array([b,b*1.02,b*1.06],'f4')*(1+.18*n+.10*f)[...,None]; r=.42+.05*n+.03*f; hh=f*.12+n*.15; m=np.zeros((h,w),'f4')
    if edge:
        yy=np.minimum(np.arange(h),h-1-np.arange(h))[:,None]; xx=np.minimum(np.arange(w),w-1-np.arange(w))[None]; d=np.minimum(yy,xx).astype('f4'); k=ss(1.5,.1,d+an(h,w,34,2.5)*.32); m=k*.95; c=c*(1-k[...,None])+k[...,None]*np.array([.36,.35,.34],'f4'); r=r*(1-k)+.33*k
    return c,hh,r,m
x,y,w,h=R['handle']; c,hh,r,m=black(h,w,True); yy,xx=np.mgrid[:h,:w]
for cx in (18,w-19):
    d=np.hypot(xx-cx,yy-h/2+.5); dome=ss(5.6,2.5,d); hh+=dome*6; ring=np.exp(-((d-6.4)/1)**2); c*=(1-.65*ring)[...,None]; k=np.exp(-(((xx-cx+1)**2+(yy-h/2+2)**2)/5.5))*.8; c=c*(1-k[...,None])+k[...,None]*np.array([.36,.35,.34]); m=np.maximum(m,k); r=r*(1-k)+.3*k
put('handle',c.astype('f4'),hh,r,m)
x,y,w,h=R['metal']; put('metal',*black(h,w,True))
x,y,w,h=R['plinth']; c,hh,r,m=black(h,w,False,.0125); put('plinth',c,hh*.5,r+.13,m)
x,y,w,h=R['runner']; f=an(h,w,30,.7); c=np.ones((h,w,3),'f4')*np.array([.56,.57,.58],'f4')*(1+.05*f)[...,None]; hh=f*.1; r=.33+.04*f; m=np.ones((h,w),'f4'); yy,xx=np.mgrid[:h,:w]
hh+=4*ss(9,6,np.abs(yy-h/2+.5)); c*=(1-.45*np.exp(-((np.abs(yy-h/2+.5)-8.5)/1.1)**2))[...,None]
for cx,l in((26,3),(40,3),(54,3),(150,9),(300,9),(450,9),(585,4)):
    k=ss(1.25,.75,np.hypot(np.maximum(np.abs(xx-cx)-l+3,0)/3,(yy-h/2+.5)/4)); c*=(1-.93*k)[...,None]; hh-=5*k; m=m*(1-k); r=r*(1-k)+.7*k
put('runner',c.astype('f4'),hh,r,m)
x,y,w,h=R['dark']; c,hh,r=strip('dark'); put('dark',c*.22,hh*.4,r+.25,np.zeros_like(hh))
x,y,w,h=R['back']; q=1+.05*an(h,w,1,.8)+.04*an(h,w,14,8); put('back',(np.array([.105,.066,.042],'f4')*q[...,None]).astype('f4'),an(h,w,.9,.9)*.12,np.ones((h,w),'f4')*.78,np.zeros((h,w),'f4'))
dy,dx=np.gradient(H); S=.115; n=np.stack([-dx*S,dy*S,np.ones_like(H)],2); n/=np.linalg.norm(n,axis=2,keepdims=True)
sr=lambda v:np.where(v<=.0031308,12.92*v,1.055*np.clip(v,1e-6,1)**(1/2.4)-.055)
out=lambda f,v:cv2.imwrite(f,(np.clip(v,0,1)*255+.5).astype('u1')[:,:,::-1])
out('T_HouseFurniture_BaseColor.png',sr(np.clip(col,0,1))); out('T_HouseFurniture_Normal.png',n*.5+.5); out('T_HouseFurniture_ORM.png',np.stack([ao,np.clip(ro,.05,1),me],2)); json.dump(R,open('regions.json','w'))
