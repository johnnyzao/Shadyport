"""Drawing helpers shared by every car: sheets to centimetres, rounded corners, fair curves, areas."""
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
def dense(Q): return np.vstack([np.linspace(a,b,max(2,int(np.linalg.norm(b-a)/3)))[:-1] for a,b in zip(Q[:-1],Q[1:])]+[Q[-1:]])
def inside(P,Q):
    P=np.asarray(P); r=np.zeros(len(P),bool)
    for a,b in zip(Q,np.roll(Q,-1,0)):
        c=(a[1]>P[:,1])!=(b[1]>P[:,1])
        if a[1]!=b[1]: r^=c&(P[:,0]<a[0]+(P[:,1]-a[1])*(b[0]-a[0])/(b[1]-a[1]))
    return r
def fr(q): return np.array([(112-u/8,168-w/8) for u,w in q],float)   # front and rear sheets -> (y,z)
def tp(q): return np.array([(u/4-258,112-w/4) for u,w in q],float)   # top sheet -> (x,y)
AX=dict(side=(0,2,1,1),top=(0,1,2,1),front=(1,2,0,1),rear=(1,2,0,-1)) # horizontal, vertical, depth axis, depth sign
