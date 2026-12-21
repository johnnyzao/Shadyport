# Pass 2. Usage: python textures.py madeira|metal . Concept marks on dedicated masks, by real position.
import sys,cv2,numpy as np,json
K=sys.argv[1];N=2048;rng=np.random.default_rng(1580 if K=='madeira' else 7)
D='mapas-'+K.capitalize()+'/';rd=lambda n:cv2.imread(D+n+'.png',-1)
def nz(i):return i.astype('f4')/(65535 if i.dtype==np.uint16 else 255)
P=nz(rd('position'))[:,:,2::-1];X=P[:,:,0]*1.54-.77;Z=P[:,:,1]*.78;Y=-(P[:,:,2]*.58-.29)
Wn=nz(rd('world_space_normals'))[:,:,2::-1]*2-1;nx,nu,nd=Wn[:,:,0],Wn[:,:,1],-Wn[:,:,2]
g1=lambda n:(lambda a:a if a.ndim==2 else a[:,:,0])(nz(rd(n)))
ao=g1('ambient_occlusion');peca=g1('peca')
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
mix=lambda a,b,m:a+(b-a)*(m[...,None] if np.ndim(a)>2 or np.ndim(b)==1 else m)
def unit(a):return (a-a.mean())/a.std()
def write(col,h,rough,metal,forca):
 dy,dx=np.gradient(h);n=np.stack([-dx*forca,dy*forca,np.ones_like(h)],2);n/=np.linalg.norm(n,axis=2,keepdims=True)
 sv=lambda nm,v:cv2.imwrite(f'T_CashTable_{'Wood' if K=='madeira' else 'Metal'}_{nm}.png',(np.clip(v,0,1)*255+.5).astype('u1')[:,:,::-1])
 sv('BaseColor',col);sv('Normal',n*.5+.5);sv('ORM',np.stack([ao,rough,metal],2))
if K=='madeira':
 h=.78;S=2048/1.62
 canvasW,canvasH=2048,1180
 def an(sx,sy):return unit(cv2.GaussianBlur(rng.standard_normal((canvasH,canvasW)).astype('f4'),(0,0),sigmaX=sx,sigmaY=sy))
 cut=[.29,.29-.185*.58/.56,.29-.395*.58/.56,-.29]
 sd=np.where(nd>0,-1,1);s=(.29-Y)+np.where(nd>0,-1,1)*np.clip(h-Z,0,.06)      # continuous perimeter top -> side
 under=nu<-.5;s=np.where(under,.12+(.29-Y),s)
 idx=np.where(Y>cut[1],0,np.where(Y>cut[2],1,2))
 px=((X+.8)*S).astype('f4');py=((s+.1)*S).astype('f4')
 F={k:np.zeros((N,N),'f4') for k in('fib','fin','band','pore','tone')}
 yy,xx=np.mgrid[:canvasH,:canvasW].astype('f4')
 for i in range(3):
  warp=an(170,26)*9+an(60,12)*2.2
  samp=lambda a:cv2.remap(a,xx,yy+warp,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REFLECT)
  ph=(yy/17+an(330,60)*2.3+[0,2,4][i]);band=samp((np.abs((ph%1)-.35)).astype('f4'))
  f=dict(fib=samp(an(26,1.15)*.75+an(60,2.2)*.35),fin=samp(an(9,.62)),band=unit(band),pore=ss(1.95,2.7,samp(an(7.5,.7))+.45*an(70,8)),tone=an(60,18)*.5+an(26,11)*.5)
  for k in F:F[k]=np.where(idx==i,cv2.remap(f[k],px,py,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REFLECT),F[k])
 # Large tone of the rectified concept (no joints, ring or knife cuts).
 ref=cv2.imread('topo-ret.png');ref=cv2.medianBlur(ref,31);ref[240:500,1130:1365]=ref[240:500,900:1135]
 lf=cv2.GaussianBlur(ref,(0,0),15).astype('f4')[:,:,::-1]/255;lf/=lf.mean((0,1))
 mx=((X+.77)*1000).astype('f4');my=((.29-Y)*1000*.56/.58).astype('f4')
 tom=cv2.remap(lf,np.clip(mx,8,1515),np.clip(my,8,548),cv2.INTER_LINEAR)
 topo=ss(.3,.9,nu);lado=ss(.5,.9,np.abs(nd));ponta=ss(.5,.95,np.abs(nx))
 col=np.ones((N,N,3),'f4')*np.array([0.407,0.309,0.220],'f4')
 col=mix(col,np.array([0.439,0.307,0.192],'f4')*np.ones_like(col),np.maximum(lado,ponta)*.75)
 col*=np.where(under[...,None],.62,1+(tom-1)*(.95*topo[...,None]+.25))
 val=1+F['fib']*.10+F['fin']*.085+F['band']*.022+F['tone']*.085
 ht=F['fib']*.35+F['fin']*.45-F['pore']*2.2
 # End grain: rings and pores instead of long fibre.
 ef=an(13,1.0);eg=an(34,9);ey,ez=((Y+.4)*S).astype('f4'),((Z-.6)*S+300).astype('f4')
 e1,e2=[cv2.remap(a,ey,ez,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REFLECT) for a in(ef,eg)]
 val=val*(1-ponta)+ponta*(.84+.085*e1+.07*e2);ht=ht*(1-ponta)+ponta*e1*.5
 val=np.clip(val+.75*(val-cv2.GaussianBlur(val,(0,0),1.6)),.45,1.5)
 col*=val[...,None];col=mix(col,np.array([.12,.08,.055]),F['pore']*.6*(1-ponta))
 # Joint dirt and worn edge.
 dj=np.minimum(abs(Y-cut[1]),abs(Y-cut[2]));junta=np.maximum(np.exp(-(dj/.0027)**2),np.exp(-(dj/.0075)**1.2)*.45)*(.9+.12*F['tone'].clip(-1,1));col=mix(col,np.array([.085,.06,.045]),np.clip(junta,0,.95)*(1-.4*under))
 borda=ss(.12,.45,nu)*(1-ss(.7,.97,nu));col=mix(col,np.array([.60,.45,.31]),borda*np.clip(.30+.22*F['tone'],0,.6))
 baixo=ss(.03,.06,h-Z)*(1-topo);col*=(1-.22*baixo)[...,None]
 rough=.60+F['fin']*.03+F['tone']*.04+F['pore']*.15+junta*.2-borda*.10
 M=topo*(1-ponta)
 # M01 anel queimado: centro (1247,370) mm do conceito, raio 10,4 cm.
 ax,ay=X*1000+770-1247,(.29-Y)*1000-370*.58/.56;rr=np.hypot(ax,ay);th=np.arctan2(ay,ax)
 n1=cv2.GaussianBlur(rng.standard_normal((N,N)).astype('f4'),(0,0),9);n1=unit(n1);n2=unit(cv2.GaussianBlur(rng.standard_normal((N,N)).astype('f4'),(0,0),2.5))
 larg=12+4*np.cos(th-2.3)+2.2*n1;anel=np.exp(-np.abs((rr-104-1.5*n1)/np.maximum(larg,7))**2.1)*(.90+.10*np.cos(th-2.4))
 blob=lambda cx,cy,sx,sy:np.exp(-((X*1000+770-cx)/sx)**2-(((.29-Y)*1000-cy*1.036)/sy)**2)
 anel=np.maximum(anel,blob(1236,274,24,16)*.85);halo=np.exp(-((rr-104)/30)**2)*.34+blob(1268,425,55,30)*.42
 q=np.clip(np.maximum(anel,halo)+n2*.05*anel,0,1)*M;col=mix(col,np.array([.052,.047,.045]),np.clip(q*1.02,0,.97));rough+=q*.2
 # M02-M07 knife cuts (concept mm) and M08-M12 stains.
 A=6;sc=np.zeros((580*A//2,1540*A//2),'f4');f=A/2
 for k,(pts,w,c) in enumerate([([(425,135),(330,238),(238,345)],1.3,1),([(385,205),(310,272),(275,328)],.9,.7),([(330,250),(362,322),(385,375),(408,460)],1.5,.9),([(480,210),(471,290),(460,366)],1.2,.95),([(280,435),(281,488)],.9,.6),([(375,435),(363,490),(352,540)],1.1,.85)]):
  p=np.array([(x*f,y*1.036*f) for x,y in pts],'f4');t=np.linspace(0,1,60);e=np.linspace(0,1,len(p));p=np.stack([np.interp(t,e,p[:,0]),np.interp(t,e,p[:,1])],1)
  L=np.zeros_like(sc)
  for j in range(59):cv2.line(L,tuple(int(v*16) for v in p[j]),tuple(int(v*16) for v in p[j+1]),float(c*np.sin(np.pi*(j+4)/67)**.5),max(1,round(w*f)),cv2.LINE_AA,4)
  sc=np.maximum(sc,L)
 sm=lambda a:cv2.remap(a,((X*1000+770)*f).astype('f4'),((.29-Y)*1000*f).astype('f4'),cv2.INTER_LINEAR)*M
 sk=sm(cv2.GaussianBlur(sc,(0,0),.8));lip=np.clip(sm(cv2.GaussianBlur(sc,(0,0),3))*1.4-sk,0,1)
 col=mix(col,np.array([.10,.065,.045]),np.clip(sk*1.05,0,.92));col=mix(col,np.array([.62,.46,.32]),lip*.28);ht-=sk*7;ht+=lip*1.2;rough+=sk*.15
 for cx,cy,sx,sy,o in[(160,60,55,45,.38),(1290,125,90,38,.36),(1060,410,60,32,.40),(60,540,70,30,.42),(590,290,70,40,.20),(1430,215,50,25,.25)]:
  b=blob(cx,cy,sx,sy)*o*(1+.35*n1)*M;col=mix(col,np.array([.16,.125,.10]),np.clip(b,0,.6));rough-=b*.12
 write(col,ht,np.clip(rough,.38,.92),np.zeros((N,N),'f4'),.30)
else:
 V='vtd-metal/';col=nz(cv2.imread(V+'basecolor.png',-1))[:,:,2::-1];r0=nz(cv2.imread(V+'roughness.png',-1));r0=r0 if r0.ndim==2 else r0[:,:,0]
 lat=rng.standard_normal((64,64,64)).astype('f4')
 def n3(scale,seed):
  q=np.stack([X,Y,Z],2)/scale+seed*7.31+200;i=np.floor(q).astype('i4');t=q-i;t=t*t*(3-2*t);o=0
  for a in(0,1):
   for b in(0,1):
    for c in(0,1):o=o+lat[(i[...,0]+a)&63,(i[...,1]+b)&63,(i[...,2]+c)&63]*abs(1-a-t[...,0])*abs(1-b-t[...,1])*abs(1-c-t[...,2])
  return unit(o)
 gr,md,fi,mi=n3(.045,1),n3(.013,2),n3(.0045,3),n3(.0019,4);pat=gr*.35+md*.5+fi*.38+mi*.22
 cx,cy=.695,.215;lx,ly=np.abs(X)-cx,np.abs(Y)-cy;tinta=peca<.12;base=abs(peca-.25)<.1;par=abs(peca-.5)<.1;bor=peca>.85
 perna=tinta&(abs(lx)<.0302)&(abs(ly)<.0302);chapa=tinta&((lx>.0302)|(ly>.0302))&(Z>.57)&~perna
 d=np.full((N,N),.5,'f4');d=np.where(perna,np.maximum(.03-abs(lx),.03-abs(ly)),d)
 bc=(abs(Y)<.0227)&(Z>.17)&(Z<.23)&~perna&tinta;d=np.where(bc,np.maximum(.0225-abs(Y),.0225-abs(Z-.2)),d)
 bl=(abs(lx)<.0202)&(abs(Y)<.19)&(Z>.17)&(Z<.23)&tinta&~bc;d=np.where(bl,np.maximum(.02-abs(lx),.025-abs(Z-.2)),d)
 tr=tinta&~perna&~chapa&(Z>.6);d=np.where(tr,np.maximum(Z-.6685,0)+.002,d)
 # distance to the outline of the reinforcements
 e=.0035;top=.719
 for face in(0,1):
  w=.112 if face else .15;u=.03-(ly if face else lx);z=Z-top;o=(lx if face else ly)>.0301
  diag=((w-u)*(.142-.046)-(-.046-z)*(w-.066))/np.hypot(.096,w-.066)
  dd=np.minimum.reduce([u+e,w-u,z+.142,diag]);d=np.where(chapa&o&((nx*np.sign(X)>.7) if face else (nd*np.sign(Y)>.7)),np.maximum(dd,0),np.where(chapa&o&(d>.4),.001,d))
 # Marcas localizadas: centro (x,y,z) m, raios m, ganho.
 g=np.zeros((N,N),'f4')
 def mk(c,rad,k):
  global g
  g=np.maximum(g,k*np.exp(-((X-c[0])/rad[0])**2-((Y-c[1])/rad[1])**2-((Z-c[2])/rad[2])**2))
 xa,xb,ya=-cx-.03,cx-.03,-cy-.03
 mk((xa,ya,.515),(.012,.012,.055),2.9);mk((xa,ya,.14),(.018,.012,.07),2.6);mk((xa+.06,ya,.13),(.01,.012,.03),1.9)
 mk((xb,ya,.50),(.011,.011,.07),2.6);mk((xb,ya,.12),(.014,.012,.075),2.6)
 mk((xa+.02,ya,.58),(.05,.012,.012),2.5);mk((xa,ya,.625),(.014,.012,.035),2.3);mk((xa+.115,ya,.638),(.02,.012,.02),1.9);mk((xa+.145,ya,.69),(.006,.012,.03),1.9)
 mk((xb+.06-.11,ya,.635),(.022,.012,.025),2.4);mk((xb+.03,ya,.58),(.04,.012,.01),2.2)
 mk((.12,-.0225,.2225),(.28,.008,.006),1.75);mk((-cx,-.07,.225),(.03,.05,.008),2.1);mk((-cx,.10,.225),(.03,.03,.008),2.0);mk((-.27,-cy,.67),(.13,.03,.008),2.3)
 mk((-cx,.185,.2),(.03,.02,.03),1.2)
 for sx in(-1,1):mk((sx*cx,cy+.03,.49),(.04,.012,.06),1.7);mk((sx*cx,cy+.03,.12),(.05,.012,.05),1.8)
 pe=np.where(perna,3.5*np.exp(-np.maximum(Z-.024,0)/.040)*np.where(Y<0,1,.75),0)
 nivel=pat*.62+np.maximum(g,0)+pe-d/.0052*np.where(pe>.8,.25,.62)
 chip=ss(1.42,1.62,nivel)*(tinta);orla=ss(1.12,1.5,nivel)*tinta*(1-chip)
 curv=g1('curvature');fina=ss(.60,.85,curv)*ss(.9,1.6,pat+.6)*tinta*.75*ss(.0035,.0015,d);chip=np.maximum(chip,fina*.8)
 # riscos finos localizados nas chapas (M09)
 def risco(a,b,w=.0007):
  a,b=np.array(a),np.array(b);v=b-a;t=np.clip(((X-a[0])*v[0]+(Z-a[1])*v[1])/(v@v),0,1);return np.exp(-(np.hypot(X-a[0]-t*v[0],Z-a[1]-t*v[1])/w)**2)*(Y<-.2)*(ly>.03)
 rs=np.zeros((N,N),'f4')
 for a,b in[((-.655,.690),(-.640,.678)),((-.648,.692),(-.636,.684)),((-.69,.655),(-.672,.662)),((.665,.672),(.682,.661)),((.69,.64),(.70,.628))]:rs=np.maximum(rs,risco(a,b))
 chip=np.maximum(chip,rs*.6*tinta)
 col=col*(1+gr*.035+fi*.02)[...,None];col=mix(col,np.array([.15,.125,.105]),orla*.55)
 aco=np.array([.40,.385,.36])*(1+md*.07+fi*.08+mi*.06)[...,None];col=mix(col,aco,chip)
 r=r0+gr*.03+fi*.02+orla*.18;r=r*(1-chip)+chip*(.56+fi*.05);m=chip*.72
 # parafusos, base e borracha
 c2=np.array([.47,.455,.43])*(1+md*.06+mi*.09)[...,None];c2=mix(c2,np.array([.20,.15,.11]),ss(.5,1.8,fi*.6+gr*.5+(1-ao)*2.2)*.55);col=np.where(par[...,None],c2,col);r=np.where(par,.43+fi*.05+(1-ao)*.2,r);m=np.where(par,.88-(1-ao)*.3,m)
 c3=np.array([.10,.115,.11])*(1+fi*.08)[...,None];col=np.where(base[...,None],c3,col);r=np.where(base,.6,r);m=np.where(base,.25,m)
 c4=np.array([.062,.061,.060])*(1+fi*.07)[...,None];c4=mix(c4,np.array([.17,.15,.13]),np.clip(ss(.008,0.,Z)*.6+mi*.05,0,1));col=np.where(bor[...,None],c4,col);r=np.where(bor,.74+fi*.04,r);m=np.where(bor,0,m)
 hgt=-chip*2.4+orla*.25+fi*np.where(bor,.5,.10)+mi*np.where(par,.35,.08)-rs*1.2+cv2.GaussianBlur(gr,(0,0),2)*.1
 write(col,hgt,np.clip(r,.28,.95),np.clip(m,0,1),.28)
 json.dump({'chip_%':float(chip[tinta].mean()*100)},sys.stdout)
