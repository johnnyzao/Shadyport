"""Four sheets of the Auroch that share their seams. y is positive here; the mesh step mirrors it."""
import numpy as np; import side_lines as L; from draw import *
A3=lambda q:np.asarray(q,float)
RECT=dict(side=(-222.,24.,.5,850,290),top=(-250.,0.,.5,980,210),front=(0.,20.,.5,206,210),rear=(0.,20.,.5,206,212))
# seams, each drawn on one sheet
_top=np.vstack([cm([(300,300)]),spline(cm([(300,300),(420,250),(540,222),(660,203)]))[1:],spline(cm([(700,196),(790,150),(880,102),(960,72),(1070,52),(1190,46),(1310,48),(1410,54),(1500,66),(1600,86),(1700,113),(1800,150),(1880,185)]))])
SEAM=dict(ST=("side",_top),SF=("side",cm([(228,575),(228,390),(300,300)])),SR=("side",cm([(1880,185),(1880,260),(1868,340),(1866,436),(1864,556)])),
 TF=("front",fr([(150,580),(195,547),(225,546),(370,562),(520,598),(700,604),(896,607)])),TR=("rear",np.vstack([spline(fr([(345,391),(370,396),(600,381),(896,376)]))])))
ENDS=dict(TF=("ST",0),TR=("ST",-1)) # these start at a corner of the side sheet
# region outlines
LENS=soft(fr([(150,580),(195,547),(225,546),(370,562),(520,598),(480,664),(240,660),(205,640)]),.6,True,2)
LED=fr([(196,572),(218,568),(258,617),(466,641),(462,652),(258,635),(240,648),(222,645),(234,630)])
BLACK=np.vstack([soft(fr([(912,712),(590,712),(510,742),(250,728),(200,755),(178,830),(153,950),(180,1000),(320,998),(480,845),(530,835),(912,835)]),1.6)])
BLADE=fr([(222,775),(260,768),(430,783),(552,733),(530,757),(457,798),(400,794),(250,788)])
LOWER=soft(fr([(80,1062),(165,1060),(190,1038),(335,1038),(360,1030),(470,900),(500,881),(912,881)]),1.5)
INTAKE=soft(fr([(400,1078),(470,992),(912,990),(912,1078)]),1.)
FBOT=fr([(200,1130),(370,1118),(896,1116)])
LAMP=soft(fr([(180,472),(205,445),(235,428),(580,424),(603,438),(603,505),(380,512),(320,540),(240,542),(215,520)]),1.,True,3)
BAND=fr([(603,438),(912,433),(912,500),(603,505)])
RED=fr([(234,440),(250,446),(275,467),(585,463),(585,477),(282,479),(262,505),(246,533),(227,529),(261,479)])
SLIT=soft(fr([(200,623),(218,619),(220,645),(168,763),(150,760),(149,745)]),.5,True,2)
RLOW=soft(fr([(60,930),(118,918),(180,862),(300,840),(480,829),(912,822)]),2.)
REFL=fr([(212,877),(440,853),(425,873),(212,897)])
RGRILLE=fr([(505,848),(912,845),(912,935),(455,940)])
RBOT=fr([(190,1140),(370,1160),(896,1165)])
BOOTR=soft(fr([(370,350),(372,500),(398,600),(425,762),(912,765)]),1.5)
WS=soft(np.vstack([spline(tp([(1140,216),(1165,300),(1182,380),(1187,460)])),spline(tp([(1428,460),(1422,330),(1408,225),(1388,146)])),tp([(1300,169),(1220,194)])]),1.,True,2)
HREAR=spline(tp([(1413,136),(1445,215),(1463,330),(1470,460)])); HSIDE=np.vstack([tp([(1413,136)]),spline(tp([(1470,110),(1560,119),(1660,141),(1760,173),(1860,214),(1960,250),(2010,270)]))])
RG=np.vstack([tp([(345,217),(300,262)]),spline(tp([(300,262),(280,350),(275,460)]))[1:],spline(tp([(108,460),(118,330),(135,247)])),tp([(198,199)])])
BOOTT=np.vstack([tp([(422,460),(424,218)]),spline(tp([(424,218),(345,208),(200,192),(104,184),(60,180)]))[1:]])
COWL=np.vstack([HREAR,tp([(1440,460),(1100,460),(1130,205),(1388,146)])])
CRE=dict(side=L.CREASE,top=[spline(tp([(1425,150),(1520,127),(1640,162),(1760,203),(1945,262)])),tp([(1462,233),(1515,216),(1720,217),(1940,258)]),tp([(1550,241),(1720,262),(1885,295)]),spline(tp([(1885,295),(1925,360),(1940,460)]))],
 front=[spline(fr([(150,684),(215,700),(575,708)])),fr([(520,598),(572,706)]),fr([(500,916),(912,916)])],
 rear=[fr([(130,560),(200,594),(394,592),(912,590)]),fr([(402,612),(600,626),(912,626)]),fr([(600,626),(436,752)]),spline(fr([(118,868),(300,816),(480,803),(912,797)])),fr([(200,965),(400,958),(455,940)])])
LINES=dict(side=[(np.array([(-203.,RLOW[0,1]),(-210.4,RLOW[0,1])]),8)]+[(q,5) for q in (L.FOUT,L.FIN,L.ROUT,L.RIN)]+[(L.SILL[:-2],8),(cm([(200,531),(262,531)]),8),(_top[(_top[:,0]>104)&(_top[:,0]<176)]-[0,4.5],7)]+[(L.SPLIT,6),(L.FEDGE,6),(L.REDGE,6)],top=[(HREAR,6),(HSIDE,6),(BOOTT,7),(tp([(1388,146),(1413,136)]),7),(np.array([(176,85.),(168,84.6),(156,83.2),(145,81.2),(135,79.6)]),7)],front=[(BLACK,5),(LOWER,6),(INTAKE,8)],rear=[(RLOW,6),(BOOTR,6)])
LOOPS=dict(side=[(L.DLO,6),(L.VENT,3)]+[(q,6) for q in (L.GF,L.GR,L.GQ)],top=[(WS,8),(RG,8)],front=[(LENS,4),(LED,4),(BLADE,4)],rear=[(LAMP,5),(BAND,8),(RED,4),(SLIT,4),(REFL,5),(RGRILLE,9)])
def outline(S,sheet):
    """Closed border of a sheet from its seams and free edges."""
    h,v,*_=AX[sheet]; q=lambda k:S[k][:,[h,v]]
    if sheet=="side": return np.vstack([q("SF"),q("ST")[1:],q("SR")[1:],cm([(1800,575)])])
    if sheet=="top": return np.vstack([q("ST")[::-1],q("TF")[1:],q("TR")[::-1][:-1]])
    if sheet=="front": return np.vstack([q("SF")[::-1],FBOT,q("TF")[::-1][:-1]])
    return np.vstack([q("SR"),RBOT,q("TR")[::-1][:-1]])
def classify(sheet,P,O):
    """-> region id, material slot, part. Slots: paint trim lamp grille led ruby window. Parts: body front rear hood boot."""
    n=len(P); r=np.zeros(n,int); part=np.zeros(n,int); I=lambda Q:inside(P,Q)
    if sheet=="side":
        r=L.region(P); r[r==9]=0; X=lambda Q:np.interp(P[:,1],*(Q[np.argsort(Q[:,1])][:,[1,0]].T)); f,s,b=X(L.FEDGE),X(L.SPLIT),X(L.REDGE); part[(P[:,0]<=f)&(P[:,0]>s)]=1; part[(P[:,0]<=s)&(P[:,0]>b)]=2
        up=L.DLO[:np.argmin(L.DLO[:,0])+1]; up=up[np.argsort(up[:,0])]; rail=(r==0)&(P[:,0]>up[0,0])&(P[:,0]<up[-1,0])&(P[:,1]>np.interp(P[:,0],up[:,0],up[:,1])-.5); part[rail]=0; r[(r==0)&(P[:,0]>188)&(P[:,1]<35.25)]=1; r[(r==0)&(P[:,0]<-190)&(P[:,1]<RLOW[0,1])]=1; part[r==1]=0
        op=np.zeros(n,bool)
        for q in (L.FIN,L.RIN): op|=I(np.vstack([q,[[q[-1,0],0],[q[0,0],0]]]))
        r[~I(O)|op]=-1; return r,np.array([0,1,1,1,6,1])[r.clip(0,5)],part
    r[~I(O)]=-1; inn=r==0
    if sheet=="top":
        hood=I(np.vstack([HREAR[::-1],HSIDE,[[260,40],[260,-5],[110,-5]]])); boot=I(np.vstack([BOOTT,[[-260,60],[-260,-5]]])); r[inn&hood]=1; part[hood]=3; part[boot]=4; r[inn&boot]=2
        r[inn&~hood&I(COWL)&(P[:,0]>88)]=3; r[inn&I(WS)]=4; r[inn&I(RG)]=5; return r,np.array([0,0,0,1,6,6])[r.clip(0)],part
    if sheet=="front":
        for i,q in ((1,LENS),(2,LED),(3,BLACK),(4,BLADE),(5,np.vstack([LOWER,[[-5,57.9],[-5,0],[120,0]]])),(6,INTAKE)): r[inn&I(q)]=i
        t=np.array([0,2,4,3,0,1,3])[r.clip(0)]; r[r==2]=1; return r,t,part
    for i,q in ((1,LAMP),(2,BAND),(3,RED),(4,SLIT),(5,np.vstack([RLOW,[[-5,0],[120,0]]])),(6,REFL),(7,RGRILLE)): r[inn&I(q)]=i
    part[I(np.vstack([BOOTR,[[-5,140],[65.75,140]]]))]=4; t=np.array([0,2,1,5,1,1,5,3])[r.clip(0)]; r[r==3]=1; r[r==6]=5; return r,t,part

# what the shared stages ask of a car
CUT=dict(side=[L.SPLIT,L.FEDGE,L.REDGE],top=[HREAR,HSIDE,BOOTT],front=[],rear=[BOOTR]) # shut lines: the groove of the scan is not skin
SEAM_SMOOTH=dict(ST=18,TF=7,TR=12)
LAM=dict(side={0:8000,1:60,2:20,3:150,4:3000,5:40},top={0:300,1:1500,2:300,3:30,4:8000,5:4000},front={0:150,1:20,2:5,3:40,4:20,5:400,6:200},rear={0:200,1:20,2:60,3:5,4:20,5:300,6:10,7:60})
def seam_ok(k,P): return ~((k=='ST')&(P[:,0]>43)&(P[:,0]<84))&~((k=='SF')&(P[:,1]<38))
def shut(lod): return [L.SPLIT,L.FEDGE,L.REDGE,HREAR,HSIDE,BOOTT,BOOTR]+[L.ROUT,L.DLO]*(lod<2)
def wall(sheet,up,down,slot): return 0 if slot==0 else 1
def valid(k,X,Z,d,R):
    w=np.ones(X.shape,bool)
    if k=="side":
        w&=~((R==1)&(d<91)); w&=~((Z<100)&(d<85))
        for x,z in L.HANDLES: w&=~((abs(X-x)<16)&(abs(Z-z+.043*(X-x))<4.5))
        w&=~((X>36)&(X<78)&(Z>112)&(Z<137))
    if k=="top": w&=~((X>-145)&(X<-126)&(Z<9)) # antenna
    if k=="front": w&=~((Z<62)&(d<197)); w&=~((Z<33)&(X<80)&(d<225)) # tyres and undercut
    if k=="rear": w&=~((Z<62)&(d<203)); w&=~((Z<45)&(X>62)&(X<90)) # exhausts are separate tubes
    return w
def settle(k,X,Z,R,Y):
    if k!="front": return Y
    Y=np.where(Z<62,np.maximum(Y,199.),Y) # behind this is the tyre
    lip=np.interp(X,[0,20,30,40,50,60,70,80,88,92,97],[254,252.5,250.5,246.5,241.5,236,229,220.5,212,206,199.5])-np.maximum(0,31-Z)*1.6; m=(R==5)&(Z<38)
    return np.where(m,np.maximum(lip,199.),Y) # drawn splitter: plan curve at the lip, short rake under it
