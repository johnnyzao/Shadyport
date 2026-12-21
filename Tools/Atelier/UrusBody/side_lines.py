"""Design lines of the Urus side, in pixels of the 4 px/cm sheet: x = 256 - u/4, z = 168 - w/4."""
import numpy as np
def cm(q): return np.array([(256-u/4,168-w/4) for u,w in q],float)
def soft(q,r=1.6,closed=False,n=4):
    """Round every corner with a radius-like cut of at most r cm."""
    q=np.asarray(q,float); out=[]; m=len(q)
    for i in range(m):
        if not closed and i in(0,m-1): out.append(q[i]); continue
        a,b,c=q[i-1],q[i],q[(i+1)%m]; la,lc=np.linalg.norm(a-b),np.linalg.norm(c-b); d=min(r,.45*la,.45*lc); s,e=b+(a-b)/la*d,b+(c-b)/lc*d
        for t in np.linspace(0,1,n): out.append((1-t)**2*s+2*t*(1-t)*b+t*t*e)
    return np.array(out)
def spline(q,step=3.):
    """Fair curve through a few control points."""
    q=np.asarray(q,float); t=np.r_[0,np.cumsum(np.linalg.norm(np.diff(q,axis=0),axis=1))]; m=max(2,int(t[-1]/step)+1); u=np.linspace(0,t[-1],m)
    if len(q)<3: return np.linspace(q[0],q[-1],m)
    h=np.diff(t); k=len(q); A=np.eye(k); r=np.zeros((k,2)) # natural cubic spline
    for i in range(1,k-1): A[i,i-1:i+2]=h[i-1],2*(h[i-1]+h[i]),h[i]; r[i]=6*((q[i+1]-q[i])/h[i]-(q[i]-q[i-1])/h[i-1])
    M=np.linalg.solve(A,r); i=np.clip(np.searchsorted(t,u,"right")-1,0,k-2); d=(u-t[i])[:,None]; hh=h[i][:,None]
    return q[i]+d*((q[i+1]-q[i])/hh-hh*(2*M[i]+M[i+1])/6)+d**2*M[i]/2+d**3*(M[i+1]-M[i])/(6*hh)
DOMAIN=np.vstack([cm([(262,575),(262,380),(300,300)]),spline(cm([(300,300),(420,250),(540,222),(660,203)])),spline(cm([(700,196),(790,150),(880,102),(960,72),(1070,52),(1190,46),(1310,48),(1410,54),(1500,66),(1600,86),(1700,113),(1800,150),(1880,185)])),cm([(1880,260),(1868,340),(1866,436),(1864,556),(1800,575)])])
FOUT=soft(cm([(246,590),(240,480),(240,455),(290,392),(326,343),(356,326),(405,309),(465,301),(547,297),(566,308),(655,412),(660,452),(645,480),(645,560)]),2.2)
FIN=soft(cm([(275,585),(283,500),(300,442),(343,362),(372,342),(410,332),(530,326),(546,337),(636,440),(640,585)]),2.5)
ROUT=soft(cm([(1478,560),(1476,490),(1470,437),(1492,392),(1523,347),(1562,321),(1600,311),(1665,302),(1732,294),(1752,304),(1802,350),(1853,407),(1846,470),(1850,560)]),2.2)
RIN=soft(cm([(1486,585),(1488,480),(1490,440),(1512,410),(1552,358),(1585,341),(1620,335),(1722,329),(1745,340),(1822,432),(1842,585)]),2.5)
def clear(Q,x,r):
    d=Q-[x,40.]; n=np.linalg.norm(d,axis=1,keepdims=True); return np.where(n<r,[x,40.]+d/n*r,Q)
def dense(Q): return np.vstack([np.linspace(a,b,max(2,int(np.linalg.norm(b-a)/3)))[:-1] for a,b in zip(Q[:-1],Q[1:])]+[Q[-1:]])
FIN=clear(dense(FIN),146.1,44.6); FOUT=clear(dense(FOUT),146.1,47.2); RIN=clear(dense(RIN),-154.2,43.); ROUT=clear(dense(ROUT),-154.2,45.4)
SILL=np.vstack([soft(cm([(600,517),(672,517),(730,503),(762,490),(1000,477),(1265,468),(1385,489),(1500,491)]),3),cm([(1500,600),(600,600)])])
DLO=np.vstack([spline(cm([(700,206),(780,163),(870,113),(940,84),(1000,70),(1060,62),(1187,56),(1300,57),(1400,63),(1480,76),(1580,95),(1650,120),(1693,148)])),spline(cm([(1693,148),(1533,171),(1160,192),(930,204),(705,218)]))[1:]])
GF=soft(np.vstack([spline(cm([(764,198),(830,151),(900,109),(960,87),(1030,73),(1157,67)])),cm([(1111,186)])]),1.2,True,3)
GR=soft(np.vstack([spline(cm([(1212,67),(1330,69),(1400,73),(1460,81)])),cm([(1519,164),(1207,182)])]),1.2,True,3)
GQ=soft(np.vstack([spline(cm([(1483,85),(1560,97),(1612,118),(1650,147)])),cm([(1540,162)])]),1.2,True,3)
VENT=soft(cm([(692,220),(574,274),(624,297)]),1.2,True)
SPLIT=np.vstack([spline(cm([(1187,40),(1175,110),(1160,190),(1147,270),(1141,400)])),cm([(1139,590)])])
FEDGE=np.vstack([spline(cm([(702,196),(686,245),(675,300),(671,350)])),cm([(672,590)])])
REDGE=np.vstack([spline(cm([(1474,60),(1536,172)])),spline(cm([(1536,172),(1562,180),(1592,204),(1605,240),(1604,280),(1597,330)]))[1:]])
CREASE=[spline(cm([(627,295),(870,278),(1149,258),(1300,247),(1462,236)])),spline(cm([(638,307),(870,291),(1149,271),(1300,259),(1450,246)])),
 cm([(655,459),(1259,421)]),cm([(1259,421),(1442,459),(1476,452)]),spline(cm([(1262,420),(1335,335),(1400,275),(1462,236)])),spline(cm([(627,299),(640,309),(680,345),(742,418)])),
 spline(cm([(356,322),(400,299),(460,287),(548,281),(572,276)])),spline(cm([(1560,316),(1604,290),(1660,275),(1720,270),(1745,274)])),spline(cm([(1745,274),(1800,320),(1868,392)])),
 spline(cm([(1737,294),(1800,268),(1875,240)])),cm([(645,527),(1480,527)]),cm([(645,551),(1480,551)]),cm([(645,565),(1480,565)])]
HANDLES=[(-8.,98.),(-112.,104.)]
def inside(P,Q):
    P=np.asarray(P); r=np.zeros(len(P),bool)
    for a,b in zip(Q,np.roll(Q,-1,0)):
        c=(a[1]>P[:,1])!=(b[1]>P[:,1])
        if a[1]!=b[1]: r^=c&(P[:,0]<a[0]+(P[:,1]-a[1])*(b[0]-a[0])/(b[1]-a[1]))
    return r
PAINT,ARCH,SILLT,FRAME,GLASS,VENTT,OUT=0,1,2,3,4,5,9
def region(P):
    r=np.where(inside(P,DOMAIN),PAINT,OUT); r[inside(P,SILL)&(r==PAINT)]=SILLT
    for q in (FOUT,ROUT): r[inside(P,np.vstack([q,[[q[-1,0],20],[q[0,0],20]]]))]=ARCH
    for q in (FIN,RIN): r[inside(P,np.vstack([q,[[q[-1,0],0],[q[0,0],0]]]))]=OUT
    r[inside(P,DLO)&(r==PAINT)]=FRAME
    for q in (GF,GR,GQ): r[inside(P,q)&(r==FRAME)]=GLASS
    r[inside(P,VENT)&(r==PAINT)]=VENTT; return r
