"""Punk mullet: low choppy fringe, short sides, long back. Dark on top, silver underneath."""
from two_tones import *
c=Two(head,seed=8);J=c.jitter;S=lambda a:np.sin(np.radians(a));C=lambda a:np.cos(np.radians(a))
def T(p,d,*a,dark=1.,**k):c.throw(p,d,*a,dark=dark,**k)
# long back, silver, against the neck and turned out at the tips
for i,a in enumerate(np.linspace(108,252,12)):T(head.side(a+J(2),161+J(.3)),[S(a)*.3,-C(a)*.3,-1],12.2+J(.7),.35,3.3,flick=.40+J(.05),grav=.10,seg=7,m=3,dark=0)
for i,a in enumerate(np.linspace(98,262,14)):T(head.side(a+J(2),164.6+J(.4)),[S(a)*.3,-C(a)*.3,-1],14.6+J(.9),.8,3.5,flick=.34+J(.05),seg=8,m=3,dark=0)
for i,a in enumerate(np.linspace(94,266,15)):T(head.side(a+J(2),167.4+J(.3)),[S(a)*.4,-C(a)*.4,-.9],(13.4,10.8,12.4,9.6)[i%4]+J(.6),1.25+.1*(i%2),(2.6 if i%2 else 3.5),kind=MID if i%2 else WIDE,flick=.30+J(.04),seg=8,m=3,dark=0. if i in(1,13) else 1.)
# dark cap over it, cut in steps
for i,a in enumerate(np.linspace(84,276,18)):T(head.side(a+J(2),169.9+J(.3)),[S(a),-C(a),-.5],(11.2 if i%2 else 9.4)+J(.6),1.5+.12*(i%2),3.5,flick=.17+J(.03),seg=7,m=3)
for i,a in enumerate(np.linspace(70,290,24)):T(head.top(.3*S(a)+J(.05),.8-.35*C(a)+J(.05)),[S(a),-C(a),0],(15.2,12.2,13.8)[i%3]+J(.6),(1.95,2.45,2.2)[i%3]+J(.05),(2.6 if i%2 else 3.6)+J(.2),kind=MID if i%2 else WIDE,flick=.17+J(.03),side=(J(.012),0,0),seg=10,rw=.28,up=.07,ri=4.5,m=3)
for x,y,a in((-.5,-.6,150),(.5,-.2,205),(.1,.3,178),(-.3,.8,196),(.4,.9,165),(0,-.8,120),(0,-.6,240)):T(head.top(x,y),[S(a),-C(a),0],12.8+J(.6),2.5+J(.1),3.2,flick=.17,seg=9,rw=.38,up=.10,ri=3.)
for s in(1,-1):
    # sides: short steps over the top of the ear, and one silver length in front of it
    for i,(a,z) in enumerate(((60,167.0),(69,167.1),(78,167.3),(88,167.4))):T(head.side(s*a,z),[s*.3,.08,-1],(11.8,12.6,11.4,10.2)[i]+J(.3),.34+.16*(i%2),2.6,flick=.20,grav=.12,rw=.6,seg=8,m=3,dark=0)
    # closed cap from the middle of the top down to the temples, in two uneven steps
    for i,y in enumerate(np.linspace(-5.0,2.4,12)):    # the layer under it, so no opening shows roots
        a=np.interp(y,[-5.0,2.4],[50,114]);c.draw([head.top(-s*.3,y),head.top(s*2.8,y),head.side(s*a,171.3),head.side(s*(a+1),168.4),head.side(s*(a+2),165.6+J(.3))],[.3,1.45,1.5,1.4,1.3],3.4,WIDE,seg=8,rw=.6,m=3,tw=.9,vf=.92,dark=1.)
    for i,y in enumerate(np.linspace(-5.0,2.2,15)):
        a=np.interp(y,[-5.0,2.2],[50,112]);w=i%2
        c.draw([head.top(-s*.5,y+J(.1)),head.top(s*2.6,y-.1),head.side(s*a,171.6),head.side(s*(a+1),168.6),head.side(s*(a+3)+J(1),(165.4,163.9,164.8)[i%3]+J(.3))],[.4,1.95+.18*w,1.95+.18*w,1.75+.15*w,1.75+J(.1)],(3.0,2.2)[w],WIDE if not w else MID,seg=10,rw=.45,m=3,tw=.8,vf=.95,dark=1.)
    for i,y in enumerate(np.linspace(-4.6,1.6,8)):
        a=np.interp(y,[-4.4,2.2],[56,112]);c.draw([head.top(s*.2,y),head.top(s*3.2,y),head.side(s*a,171.4),head.side(s*(a+2),168.)],[.6,2.4,2.4,2.3+J(.1)],1.5,MID,seg=8,rw=.4,m=3,tw=.6,dark=1.)
# fringe: full and nearly straight, a closed layer with narrower locks over it. It stands off the forehead and throws a shadow
def fr(a,z,o,w,kd,rw,x0=.52,y0=-3.0,seg=9,vf=.86,tw=1.):
    x=7.6*S(a);r=head.top(x*x0,y0+J(.12));p=[r,head.top(x*.80,-6.4+1.4*abs(S(a))**2) if abs(a)<34 else head.side(a*.97,171.5),head.side(a,169.6),head.side(a*1.01,167.2),head.side(a*1.01+J(.5),z)]
    c.draw(p,[.25,o*1.05,o*1.12,o*1.05,o*.85],w,kd,seg=seg,rw=rw,m=3,tw=tw,vf=vf,dark=1.)
for i,a in enumerate(np.linspace(-66,66,21)):fr(a,164.95+.5*(abs(a)/66)**2+J(.10),1.0+.13*(i%2),3.3,WIDE,.6,vf=.80)
for i,a in enumerate(np.linspace(-63,63,24)):fr(a+J(1),(164.6,165.1,164.8)[i%3]+J(.12),1.42+.13*(i%2),2.2+J(.12),MID,.5,x0=.45,y0=-2.2)
for i,a in enumerate(np.linspace(-46,46,6)):fr(a+J(3),164.5+J(.2),1.75,1.0,MID,.5,x0=.4,y0=-1.6,vf=.95,tw=.7);c.locks[-1]['near']=1
# crown to fringe: covers the line where the fringe is born
for i,x in enumerate(np.linspace(-5.2,5.2,14)):c.draw([head.top(x*.25,1.1),head.top(x*.6,-1.6),head.top(x*.92,-4.6),head.side(np.degrees(np.arcsin(x*1.2/7.9)),169.4)],[.6,1.78+.16*(i%2),1.78+.16*(i%2),1.5],2.5 if i%2 else 1.8,WIDE if i%2 else MID,seg=9,rw=.38,tw=.55,m=3,dark=1.)
c.save(sys.argv[1])   # out prefix
