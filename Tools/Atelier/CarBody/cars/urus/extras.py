"""Separate small parts: handles, mirrors, grille blades, fins, exhausts, antenna. Returns (part, slot, soup) on the y<0 half."""
import numpy as np; from draw import *; from soup import pack,blob; from detail import depth,ribbon; from car import L
def extras(lod):
    o=[]; nu,nv=((16,8),(10,6),(6,4))[lod]; T1,T2,G="Bay121820","onyx","Bay131920"; n=lambda x:max(2,int(x/(lod+1)))
    for lab,(x,z) in zip(("Front","Rear"),L.HANDLES): y=depth("side",x,z); o+=[(lab,T2,blob((x,y,z),(9.5,.8,3.2),(3,3),nu,nv)),(lab,"paint",blob((x,y+1.4,z+.3),(12,1.3,1.8),(5,3),nu,nv))]
    o+=[("Front","paint",blob((57,97.5,125.),(9,11,6.5),(2.8,2.5),nu+4*(lod==0),nv,.75)),("Front",T1,blob((57.5,97,118.6),(9,11,3.),(2.8,2.5),nu,nv,.75)),("Front",T1,blob((66,84.5,117.5),(5,5.5,2.2),(3,3),nu,nv))]
    if lod<2:
        for w in (835,870,905,940,972): e=478-max(0,w-845)*1.045; o.append(("Body",T1,ribbon("front",np.vstack([fr([(u,w+(6 if 0 else 0)) for u in np.linspace(192-(w-835)*.12,e-14,n(8)+1)])]),1.5,1.6)))
        for w in (742,772,802):
            u=np.arange(592 if w<760 else 575 if w<790 else 560,913,32 if lod==0 else 64); o.append(("Body",T1,ribbon("front",fr([(min(x,912),w+(7 if i%4 in(1,2) else -7)) for i,x in enumerate(u)]),1.2,1.3)))
        for u in (640,776,905): o.append(("Body",T1,ribbon("front",fr([(u,996),(u,1034),(u,1074)]),1.6,3.2)))
        for u in (585,755,905): o.append(("Body",T1,ribbon("rear",fr([(u,952),(u,1010),(u,1060),(u,1108)]),1.5,3.4)))
        for w in (868,890,912): o.append(("Body",T1,ribbon("rear",fr([(u,w) for u in np.linspace(520,912,n(6)+1)]),1.,1.)))
    k=(20,12,8)[lod]; th=np.linspace(0,2*np.pi,k+1)
    for y,z in ((80.7,36.2),(69.,37.)):
        x=-(depth("rear",y,z)+3.5); T=[];N=[]; r=lambda R,X:np.stack([np.full(k+1,X),y+R*np.cos(th),z+R*np.sin(th)],1); rad=np.stack([0*th,np.cos(th),np.sin(th)],1); nx=np.array([-1.,0,0])
        for A,B,na in ((r(5.4,x+14),r(5.4,x),rad),(r(5.4,x),r(4.7,x),None),(r(4.7,x),r(4.5,x+7),-rad)):
            for i in range(k):
                q=[A[i],A[i+1],B[i+1],B[i]]; m=[na[i],na[i+1],na[i+1],na[i]] if na is not None else [nx]*4; T+=[[q[0],q[1],q[2]],[q[0],q[2],q[3]]]; N+=[[m[0],m[1],m[2]],[m[0],m[2],m[3]]]
        o.append(("Body","aluminium",pack(T,N))); D=r(4.5,x+7); o.append(("Body",T2,pack([[D[i],D[i+1],[x+7,y,z]] for i in range(k)],[[nx]*3]*k)))
    s=blob((-137,0,depth("top",-137,2)+1.5),(8.5,1.5,4.5),(2.5,2.),nu,nv); o.append(("Body","paint",s[(s[:,:,1]<=1e-6).all(1)])); return o
