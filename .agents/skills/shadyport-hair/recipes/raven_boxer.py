"""Boxer braids: a middle part, hair combed flat into two plaits that lie on the head and end short at the nape."""
from two_tones import *
c=Two(head,seed=4,smooth=5);c.dark=0.;J=c.jitter;LAMBDA=4.3;END=154.6   # height where the plaits stop: the hair turns with the head, and lower down it goes into the back when she runs
def onskin(p,o):q=np.asarray(p,float)-E;return E+unit(q)*(head.skin(q)[0]+o)
def resample(P,n):
    t=np.r_[0,np.cumsum(np.linalg.norm(np.diff(P,axis=0),axis=1))];u=np.linspace(0,t[-1],n);return np.stack([np.interp(u,t,P[:,i]) for i in range(3)],1),t[-1]
def path(s):
    a=[head.side(s*23,HL(23)+.9),head.top(s*4.0,-6.0),head.top(s*4.7,-2.4),head.top(s*4.9,1.4),(s*4.8,5.6,170.0),(s*4.3,8.0,166.),(s*3.7,8.6,162.),(s*3.3,8.0,158.8)]
    k=len(a);a=np.array([onskin(p,.42) for p in a]);b=np.array([(s*3.2,7.0,156.4),(s*3.3,6.5,154.0),(s*3.4,6.7,151.6)]);A=np.vstack([a,b]);t=np.r_[0,np.cumsum(np.linalg.norm(np.diff(A,axis=0),axis=1))];Q=CubicSpline(t/t[-1],A)(np.linspace(0,1,900));cut=np.flatnonzero(Q[:,2]>END)[-1]+1;P,L=resample(Q[:cut],300);t=t/t[-1];t[-1]=cut/900
    on=np.linspace(0,1,300)<t[k-1]/t[-1]
    q=P-E;r=np.linalg.norm(q,axis=1);need=head.skin(q)+.40;P=np.where(on[:,None],E+q/r[:,None]*need[:,None],P)
    for _ in range(12):P[1:-1]=P[1:-1]*.5+(P[:-2]+P[2:])*.25
    n=unit(P-E);n[~on]=unit(n[~on]*[1,1,.25]);tg=unit(np.gradient(P,axis=0));n=unit(n-tg*(n*tg).sum(1,keepdims=True))
    for _ in range(20):n[1:-1]=n[1:-1]*.5+(n[:-2]+n[2:])*.25
    return P,unit(n),tg,L,t[k-1]/t[-1]
PT={s:path(s) for s in(1,-1)};print('plait length',round(PT[1][3],1),'on the head',round(PT[1][4],2))
def plait(s):
    P,n,tg,L,h=PT[s]
    def f(lv):
        per=(9,6,4,3)[lv];M=(5,3,3,2)[lv];k=int(L/LAMBDA*per);u=np.linspace(0,1,k+1);it=lambda A:np.stack([np.interp(u,np.linspace(0,1,300),A[:,i]) for i in range(3)],1);nn=unit(it(n));p,t=it(P)+nn*(0,.20,.42,.62)[lv],unit(it(tg));sd=unit(np.cross(t,nn));V,N,U,F=[],[],[],[];b=0
        big=(.30+.70*ease(u/.20))*(1-.30*ease((u-.62)/.38))*(1-.55*ease((u-.955)/.045))    # thin at the forehead, full on the crown, thinner at the end
        for j in range(3):
            fi=2*np.pi*(u*L/LAMBDA+j/3);x=.92*np.sin(fi)*big;y=(.36*np.sin(2*fi)+.05)*big;c_=p+sd*x[:,None]+nn*y[:,None];w=(1.66,1.8,2.1,2.4)[lv]*big;tt=unit(np.gradient(c_,axis=0));cr=unit(np.cross(tt,nn));up=np.cross(cr,tt);up*=np.sign((up*nn).sum(1,keepdims=True))
            col=(1,4,2)[j];x0,x1=COLUMNS[col];x0,x1=(x0+22)/2048,(x1-22)/2048;run=u*L/16.;v=.30+.34*abs((run+j*.3)%2-1)
            for q in np.linspace(-1,1,M):
                V.append(c_+cr*(q*w/2)[:,None]-up*(.36*w*q*q)[:,None]);N.append(unit(up+cr*q*.95));U.append(np.stack([np.full(k+1,x0+(x1-x0)*(q+1)/2),1-v],1))
            for i in range(k):
                for m in range(M-1):a0,a1=b+m*(k+1)+i,b+(m+1)*(k+1)+i;F+=[(a0,a1,a1+1),(a0,a1+1,a0+1)]
            b+=M*(k+1)
        V,N,U,F=map(np.vstack,(V,N,U,F));back=(np.cross(V[F[:,1]]-V[F[:,0]],V[F[:,2]]-V[F[:,0]])*N[F].mean(1)).sum(1)<0;F[back]=F[back][:,::-1];return V,N,U,F
    return f
c.plaits=[plait(1),plait(-1)]
mid_=np.array([head.side(0,HL(0)+.25)]+[head.top(0,y) for y in(-7.4,-5.2,-2.8,-.2,2.2,4.4)]+[head.side(180,z) for z in(170.5,168.,165.,162.,159.4)]);t=np.r_[0,np.cumsum(np.linalg.norm(np.diff(mid_,axis=0),axis=1))];MID_=CubicSpline(t/t[-1],mid_)
def comb(s,p,f,h,w,kd,seg,ar,rw,tw,bend=0.):
    P,n,tg,L,on=PT[s];g=np.clip(f,.03,.985)*on;e=np.array([np.interp(g,np.linspace(0,1,300),P[:,i]) for i in range(3)]);m1=p+(e-p)*.36;m2=p+(e-p)*.72;d=np.array([0,bend,0]);l=c.draw([p,m1-d,m2-d*.6,e],[.10,h,h,h-.04],w,kd,seg=seg,rw=rw,m=3,tw=tw,roll=.004,ar=ar,vf=.8,dark=0.)
for s in(1,-1):
    k=.05 if s>0 else 0
    # from the part, out and back into the plait
    for i,u in enumerate(np.linspace(.03,1,21)):comb(s,MID_(u)+[s*.05,0,0],.06+.93*u**.95+.05,.24+.11*(i%2)+k,2.5,WIDE,6,.045,.62,.55)
    for i,u in enumerate(np.linspace(.06,.98,19)):comb(s,MID_(u)+[s*.09,0,0],.07+.93*u**.95+J(.01)+.05,.46+.07*(i%2)+k,1.15+J(.12),MID,6,.05,.6,.5)
    # the front edge between the part and the plait, laid straight back
    for i,a in enumerate((1.2,5.,9.,13.,17.,21.)):comb(s,head.side(s*a,HL(a)-.15),.20-.004*a,.15+.09*(i%2)+k,2.0,WIDE,7,.045,.65,.6);comb(s,head.side(s*(a+1.5),HL(a)-.05),.21-.004*a,.36,1.0,MID,7,.05,.6,.5)
    # over the painted corner in front of the ear
    for i,(a,z) in enumerate(((55,.15),(58,-.15),(61,-.55),(64,-.95),(67,-1.3),(70,-1.45),(73,-1.2),(76,-.7),(79,-.2))):comb(s,head.side(s*a,HL(a)+z),np.interp(a,[27,60,90],[.09,.27,.50]),.20+.07*(i%2)+k,1.25,MID,9,.045,.28,.5)
    # from the hairline, up and back into the plait
    A=np.r_[27,33,40,47,54,61,68,76,84,92,100,108,116,124,132,140,148,156,164,172]
    for i,a in enumerate(A):comb(s,head.side(s*a,HL(a)-.05),np.interp(a,[27,60,90,120,150,172],[.09,.27,.50,.70,.86,.97]),.24+.11*(i%2)+k,2.6,WIDE,8,.045,.6,.5)
    for i,a in enumerate(np.linspace(26,170,24)):comb(s,head.side(s*(a+J(1)),HL(a)-.05+abs(J(.2))),np.interp(a,[27,60,90,120,150,172],[.10,.28,.51,.71,.87,.97])+J(.008),.46+.07*(i%2)+k,1.2+J(.15),MID,8,.05,.55,.5)
    # the band and the short loose end
    P,n,tg,L,on=PT[s];e,te,ne=P[-1],unit(tg[-1]),n[-1];sd=unit(np.cross(te,ne))
    for j in range(5):
        v=np.linspace(0,1,40);an=v*2*np.pi*1.15+j;R=.56-.02*j;q=e-te*(.45-.20*j)+R*(np.cos(an)[:,None]*sd+np.sin(an)[:,None]*ne*.85);c.locks.append(dict(P=q,w=.5,c=10,roll=0.,seg=10,flip=False,rw=1.,m=2,centre=e,ar=.1,dark=1.,vf=.6))
    for j in range(8):
        an=j/8*2*np.pi;o=sd*np.cos(an)+ne*np.sin(an)*.8;v=np.linspace(0,1,40)[:,None];L2=1.8+J(.2);c.locks.append(dict(P=e+o*(.30+.32*np.sin(v*np.pi*.75))+te*(v*L2+.1)+J(.05),w=.95,c=int(c.rng.choice(MID)),roll=0.,seg=5,flip=j%2>0,rw=.8,m=3,centre=e-ne*3 if np.sin(an)>-.3 else e+ne*3,ar=.12,tw=.6,dark=0.))
c.save(sys.argv[1])   # out prefix
