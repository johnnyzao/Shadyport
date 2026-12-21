"""Põe os pulsos do clipe da cocaína (Sniff.bin) dentro dos limites de anatomia.

    python Tools/Atelier/SniffWrists.py <input.bin> <output.bin> [--ver]

Runs after BakeSniff.cjs, which records the study's pulses without a limit. For each frame it looks for the elbow swing
and the smallest hand rotation that remove the excess, with the whole gesture solved at once so it does not shake.
The right hand rotates around the little bag and the left around the powder, so the contacts and timings do not change.
--ver shows the input angles and writes nothing. Needs only numpy and runs from the project root.
"""
import struct,json,math,sys
import numpy as np
d=open(sys.argv[1],'rb').read(); v,nb,nf=struct.unpack_from('<3I',d,4); o=36; names=[]
for i in range(nb):
    n=struct.unpack_from('<H',d,o)[0];o+=2;names.append(d[o:o+n].decode());o+=n
D=np.frombuffer(d,'<f4',offset=o).reshape(nf,-1).astype(float).copy(); t=D[:,0]
MESH=json.load(open('Assets/Equipment/Cocaine/wrists.json'))
ref=json.load(open('Assets/Equipment/MedicKit/Motion/reference.json'))
q=lambda n:D[:,17+4*names.index(n):21+4*names.index(n)]
def mul(a,b):
    a,b=np.broadcast_arrays(a,b); x,y,z,w=np.moveaxis(a,-1,0); X,Y,Z,W=np.moveaxis(b,-1,0)
    return np.stack([w*X+x*W+y*Z-z*Y,w*Y-x*Z+y*W+z*X,w*Z+x*Y-y*X+z*W,w*W-x*X-y*Y-z*Z],-1)
inv=lambda a:a*np.array([-1,-1,-1,1.])
def rot(a,u):
    a,_=np.broadcast_arrays(a,np.zeros(a.shape)); u=np.broadcast_to(u,a.shape[:-1]+(3,)); k=2*np.cross(a[...,:3],u); return u+a[...,3:]*k+np.cross(a[...,:3],k)
def rv(r):
    a=np.linalg.norm(r,axis=-1,keepdims=True); s=np.where(a<1e-8,.5,np.sin(a/2)/np.maximum(a,1e-8)); return np.concatenate([r*s,np.cos(a/2)],-1)
def un(x): return x/np.maximum(np.linalg.norm(x,axis=-1,keepdims=True),1e-9)
def between(a,b):
    a,b=un(a),un(b); return un(np.concatenate([np.cross(a,b),1+(a*b).sum(-1,keepdims=True)],-1))
dot=lambda a,b:(a*b).sum(-1)
off=lambda n:np.array(ref[n]['offset']); wq=lambda n:np.array(ref[n]['world']); wp=lambda n:np.array(ref[n]['position'])
one=np.ones((nf,1))
C0q,C0p=wq('spine_05'),wp('spine_05')   # everything in the chest frame, placed in the reference pose
def fk(chain):
    Q,Pp=C0q*one,C0p*one
    for n in chain: Pp=Pp+rot(Q,off(n)); Q=mul(Q,q(n))
    return Q,Pp
class Arm:
    def __init__(s,l):
        s.l=l; c='clavicle_'+l; u='upperarm_'+l; e='lowerarm_'+l; h='hand_'+l; s.n=(c,u,e,h)
        s.qc,s.pc=fk([c]); s.qu,s.pu=fk([c,u]); s.qe,s.pe=fk([c,u,e]); s.qh,s.ph=fk([c,u,e,h])
        s.X,s.Y=np.array(MESH['eixos'][l]); b=lambda n:np.array(MESH['ossos'][n+'_'+l]); s.ax=un(b('hand')-b('lowerarm')); ac=b('index_01')-b('pinky_01'); s.ac=un(ac-s.ax*(ac@s.ax))
        s.nm=un(np.cross(s.ax,s.ac)); s.nm*=np.sign((b('middle_03')-b('middle_01'))@s.nm); s.h0=un(b('middle_01')-b('hand'))
        s.th=un(np.cross(s.ax,b('thumb_01')-b('hand'))); s.sd=un(np.cross(s.th,s.ax))
        s.re,s.rh=inv(wq(e)),inv(wq(h)); s.L1,s.L2=np.linalg.norm(off(e)),np.linalg.norm(off(h))
    def punho(s,qe,qh):
        loc=mul(inv(qe),qh); rel=mul(mul(m2q(s.Y),loc),m2q(s.X.T)); h=rot(rel,s.h0); g=np.degrees
        at=lambda n:g(np.arctan2(dot(h,n),dot(h,s.ax))-math.atan2(s.h0@n,s.h0@s.ax)); asn=lambda n:g(np.arcsin(np.clip(dot(h,n),-1,1))-math.asin(s.h0@n))
        sw=g(2*np.arctan2(dot(rel[...,:3],s.ax),rel[...,3])); sw=(sw+180)%360-180
        return at(s.nm),asn(s.ac),at(s.sd),asn(s.th),sw      # flexion, deviation, and the two of the tool, pronation
    def shift(s,X,piv):
        """X: balanco do cotovelo e rotacao da mao (rad) a volta de piv."""
        R=rv(X[:,1:4]); qh=mul(R,s.qh); ph=piv+rot(R,s.ph-piv)
        A=s.pu; T=ph-A; sp=np.clip(np.linalg.norm(T,axis=1,keepdims=True),abs(s.L1-s.L2)+.5,s.L1+s.L2-.05); dr=un(T)
        bd=s.pe-A; bd=un(bd-dr*dot(bd,dr)[:,None]); bd=rot(rv(dr*X[:,:1]),bd); cs=np.clip((s.L1**2+sp**2-s.L2**2)/(2*s.L1*sp),-1,1)
        E=A+dr*s.L1*cs+bd*s.L1*np.sqrt(1-cs*cs); H=A+dr*sp
        # o ombro e o cotovelo mantem a dobradica: plano antigo -> plano novo
        def fr(a,b,c): x=un(b-a); z=un(np.cross(b-a,c-b)); return np.stack([x,np.cross(z,x),z],-1)
        F=fr(A,E,H)@np.swapaxes(fr(A,s.pe,s.ph),1,2); dq=m2q(F); qu=mul(dq,s.qu)
        qe=mul(dq,s.qe); qe=mul(between(rot(qe,off(s.n[3])),H-E),qe)
        return qu,qe,qh,E,H
def m2q(m):
    """Quaternião (x, y, z, w) de uma ou várias matrizes de rotação."""
    m=np.asarray(m); K=np.zeros(m.shape[:-2]+(4,4)); g=lambda a,b:m[...,a,b]
    for (a,b),val in {(0,0):g(0,0)-g(1,1)-g(2,2),(1,0):g(0,1)+g(1,0),(1,1):g(1,1)-g(0,0)-g(2,2),(2,0):g(0,2)+g(2,0),(2,1):g(1,2)+g(2,1),
                      (2,2):g(2,2)-g(0,0)-g(1,1),(3,0):g(2,1)-g(1,2),(3,1):g(0,2)-g(2,0),(3,2):g(1,0)-g(0,1),(3,3):g(0,0)+g(1,1)+g(2,2)}.items(): K[...,a,b]=val/3
    u=np.linalg.eigh(K,'L')[1][...,-1]; return u*np.where(u[...,3:]>=0,1,-1)
L,R=Arm('l'),Arm('r')
powder=lambda qh,ph:ph+rot(qh,D[:,14:17])
bag=lambda qh,ph:ph+rot(qh,D[:,7:10])
hq,hp=fk(['neck_01','neck_02','head']); nose=hp+rot(hq,np.array(struct.unpack_from('<3f',d,24))*one)
def ver(name,A,X,piv):
    qu,qe,qh,E,H=A.shift(X,piv); f,dv,tf,td,sw=A.punho(qe,qh); return f,dv,tf,td,sw,E
def table(XL,XR):
    a=ver('l',L,XL,powder(L.qh,L.ph)); b=ver('r',R,XR,bag(R.qh,R.ph))
    for i in range(12,74,3): print('%.2f w%.1f/%.1f E flex%6.1f desv%6.1f ferr%6.1f pron%6.1f cot(%5.1f %5.1f %5.1f) | D flex%6.1f desv%6.1f ferr%6.1f pron%6.1f cot(%5.1f %5.1f %5.1f) | po-nariz %.1f saco-po %.1f'%(t[i],D[i,2],D[i,1],a[0][i],a[1][i],a[3][i],a[4][i],*a[5][i],b[0][i],b[1][i],b[3][i],b[4][i],*b[5][i],np.linalg.norm(powder(L.qh,L.ph)[i]-nose[i]),np.linalg.norm(powder(L.qh,L.ph)[i]-bag(R.qh,R.ph)[i])))

def resid(A,x,piv,w,side):
    X=x.reshape(nf,4); f,dv,tf,td,sw=A.punho(*A.shift(X,piv)[1:3]); over=lambda v,m:np.maximum(np.abs(v)-m,0)*w
    g=np.degrees(X); d2=g[2:]-2*g[1:-1]+g[:-2]
    z=g[:,3]; tilt=g[:,1:3]
    return np.concatenate([.5*over(f,55),.7*over(dv,17),1.0*over(td,22),.5*over(tf,62),.3*over(sw,85),.02*g[:,0]+0*w,.3*over(g[:,0],45),PT*tilt.ravel(),PZ*z,(.35*d2).ravel()])
def optimize(A,piv,w,side,n=40):
    x=np.zeros(nf*4); lam=1.
    r=resid(A,x,piv,w,side); c=r@r
    for k in range(n):
        J=np.zeros((len(r),nf*4)); e=1e-4
        for v in range(4):
            for phase in range(3):      # frames 3 apart do not share residuals
                y=x.copy(); ix=np.arange(phase,nf,3)*4+v; y[ix]+=e; dr=(resid(A,y,piv,w,side)-r)/e
                B=5; # residuals per single frame and then those of 2 and 4 components
                fr=np.concatenate([np.tile(np.arange(nf),7),np.repeat(np.arange(nf),2),np.arange(nf),np.repeat(np.arange(1,nf-1),4)])
                near=fr-((fr-phase+1)%3-1); ok=(near>=0)&(near<nf); J[np.arange(len(r))[ok],near[ok]*4+v]=dr[ok]
        H=J.T@J; gr=J.T@r
        while True:
            st=np.linalg.solve(H+lam*np.diag(np.diag(H)+1e-3),-gr); st=np.clip(st,-.3,.3); r2=resid(A,x+st,piv,w,side); c2=r2@r2
            if c2<c: lam=max(lam*.4,1e-5); break
            lam*=4
            if lam>1e8: return x.reshape(nf,4),c
        done=c-c2<1e-4*c; x=x+st; r=r2; c=c2
        if done and k>6: break
    return x.reshape(nf,4),c
PT,PZ=.10,.05
if __name__=='__main__':
    Z=np.zeros((nf,4))
    if '--ver' in sys.argv: table(Z,Z); sys.exit()
    res=[]
    for A,piv,w,l in((L,powder(L.qh,L.ph),D[:,2],'l'),(R,bag(R.qh,R.ph),D[:,1],'r')):
        w=np.clip(w*1.2,0,1); X,c=optimize(A,piv,w,l); res.append(X); qu,qe,qh,E,H=A.shift(X,piv); ap=w>.99
        for nm,XX in(('antes',Z),('depois',X)):
            f,dv,tf,td,sw=A.punho(*A.shift(XX,piv)[1:3]); print(l,nm,'flex %.0f..%.0f desv %.0f..%.0f | ferr flex %.0f..%.0f desv %.0f..%.0f pron %.0f..%.0f'%tuple(g(v[ap]) for v in(f,dv,tf,td,sw) for g in(np.min,np.max)))
        g=np.degrees(X); print('  cotovelo max %.0f, inclina %.0f, guinada %.0f, velocidade max %.1f graus/fot, sitio da mao muda %.1f cm, alcance perdido %.2f'%(np.abs(g[:,0]).max(),np.linalg.norm(g[:,1:3],axis=1).max(),np.abs(g[:,3]).max(),np.abs(np.diff(g,axis=0)).max(),np.linalg.norm(H-A.ph,axis=1)[ap].max(),np.linalg.norm(H-(piv+rot(rv(X[:,1:4]),A.ph-piv)),axis=1).max()))
        # writes local rotations; the forearm twist follows the new pronation
        s0=A.punho(A.qe,A.qh)[4]; ds=(A.punho(qe,qh)[4]-s0+180)%360-180; DSW=np.radians(ds)
        new={A.n[1]:mul(inv(A.qc),qu),A.n[2]:mul(inv(qu),qe),A.n[3]:mul(inv(qe),qh)}
        axis_dir=un(off(A.n[3]))
        for tw,fr in(('lowerarm_twist_01_',2/3),('lowerarm_twist_02_',1/3)): new[tw+l]=mul(rv((DSW*fr)[:,None]*axis_dir),q(tw+l))
        for n,u in new.items():
            u=un(u); old=q(n); u=u*np.sign(dot(u,old))[:,None]; k=17+4*names.index(n); A.__dict__.setdefault('novo',{})[k]=u
        print('  local muda no fim da janela: %.1f graus'%np.degrees(2*np.arccos(np.clip(np.abs(dot(new[A.n[1]],q(A.n[1]))),0,1)))[[10,-12]].max())
    table(*res)
    for A in(L,R):
        for k,u in A.novo.items(): D[:,k:k+4]=u
    open(sys.argv[2],'wb').write(d[:o]+D.astype('<f4').tobytes())
