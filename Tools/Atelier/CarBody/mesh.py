"""Triangulate the four sheets on shared seams and weld one half shell for assemble.py. python mesh.py lod"""
import sys,subprocess,numpy as np; import car; from draw import *; from car import RECT,CRE,LINES,LOOPS,outline,classify
lod=int(sys.argv[1]); C=[1.,1.8,3.2][lod]*getattr(car,'GRID',1.); S=dict(np.load("car/seams.npz")); F={k:dict(np.load(f"car/{k}.npz")) for k in AX}; SH=list(AX)
def res(Q,step,closed=False,ang=.12,C=C):
    Q=np.asarray(Q,float); Q=np.vstack([Q,Q[:1]]) if closed else Q; k=[0]
    for i in range(1,len(Q)-1):
        a,b=Q[i]-Q[k[-1]],Q[i+1]-Q[i]; c=np.dot(a,b)/max(np.linalg.norm(a)*np.linalg.norm(b),1e-9)
        if np.arccos(np.clip(c,-1,1))>ang*C**.6 and np.linalg.norm(a)>.35*C or np.linalg.norm(a)>step: k.append(i)
    if len(k)>1 and np.linalg.norm(Q[-1]-Q[k[-1]])<.3*step and not closed and len(k)>2: k.pop()
    k.append(len(Q)-1); P=Q[k]; o=[P[0]]
    for a,b in zip(P[:-1],P[1:]): n=max(1,int(np.ceil(np.linalg.norm(b-a)/step))); o+=[a+(b-a)*t for t in np.linspace(0,1,n+1)[1:]]
    return np.array(o[:-1] if closed else o)
use=dict(side=("SF","ST","SR"),top=("ST","TF","TR"),front=("SF","TF"),rear=("SR","TR"))
SHUT=car.shut(lod) # doors, bonnet and boot pick their level alone, so these lines are the same in every level
cs=lambda q:1. if any(q is x for x in SHUT) else C
used={k:[(res(q,s*cs(q),C=cs(q)),0) for q,s in LINES[k]]+[(res(q,s*cs(q),True,C=cs(q)),1) for q,s in LOOPS[k]]+[(res(q,8*C),0) for q in CRE[k]] for k in SH}
SP={}
for s,q in S.items():
    t=np.r_[0,np.cumsum(np.linalg.norm(np.diff(q,axis=0),axis=1))]; fixed=s in getattr(car,"SEAM_FIXED",("TF","TR")); base=res(q,6*(1. if fixed else C),ang=.2,C=1. if fixed else C); kd=[np.argmin(np.linalg.norm(q-b,axis=1)) for b in base]; u=[t[i] for i in kd]; must=[]
    for k in SH:
        if s not in use[k]: continue
        h,v=AX[k][:2]; a,b=q[:-1][:,[h,v]],q[1:][:,[h,v]]
        for L_,cl in used[k]:
            L2=np.vstack([L_,L_[:1]]) if cl else L_
            for c,d in zip(L2[:-1],L2[1:]):
                e=b-a; f=d-c; den=e[:,0]*f[1]-e[:,1]*f[0]; den=np.where(abs(den)<1e-12,1e-12,den); w=c-a; x=(w[:,0]*f[1]-w[:,1]*f[0])/den; y=(w[:,0]*e[:,1]-w[:,1]*e[:,0])/den
                for i in np.flatnonzero((x>=0)&(x<=1)&(y>=0)&(y<=1)): must.append(t[i]+x[i]*(t[i+1]-t[i]))
    m=[]; 
    for x in sorted(must):
        if not m or x-m[-1]>.03: m.append(x)
    u=[0.]+[x for x in u if 0<x<t[-1] and all(abs(x-y)>1.6*C for y in m)]+[x for x in m if .03<x<t[-1]-.03]+[t[-1]]; u=np.array(sorted(u)); SP[s]=np.stack([np.interp(u,t,q[:,i]) for i in range(3)],1)
pts={}; O={k:outline(SP,k) for k in SH}
for k in SH:
    P=[];E=[]
    def line(q,cl):
        i=len(P); P.extend(np.asarray(q).tolist()); n=len(q); E.extend([(i+a,i+(a+1)%n) for a in range(n if cl else n-1)])
    line(O[k],1)
    if k!="side": # the centre line needs its own points
        q=O[k]; ax=1 if k=="top" else 0; c0=q[np.abs(q[:,ax])<1e-6][:,1-ax]; g0=np.arange(c0.min()+5*C,c0.max()-4*C,8*C); g0=g0[[min([abs(y[1-ax]-g) for l,_ in used[k] for y in l if abs(y[ax])<6]+[99])>3*C for g in g0]]; z0=np.zeros((len(g0),2)); z0[:,1-ax]=g0; P.extend(z0.tolist())
    for q,cl in used[k]: line(q,cl)
    a0,b0,H,na,nb=RECT[k]; gx=8. if k in("side","top") else 7.; gy=6.5; X,Z=np.meshgrid(np.arange(a0+3,a0+na*H,gx*C),np.arange(b0+3,b0+nb*H,gy*C)); X[::2]+=gx*C/2; G=np.stack([X.ravel(),Z.ravel()],1); G=G[inside(G,O[k])]
    def dseg(G,E,P):
        o=np.full(len(G),1e9)
        for a,b in E: a,b=np.array(P[a]),np.array(P[b]); e=b-a; t=np.clip(((G-a)@e)/max(e@e,1e-9),0,1); o=np.minimum(o,np.hypot(*(G-a-t[:,None]*e).T))
        return o
    G=G[dseg(G,E,P)>2.9*C**.8]; P+=G.tolist(); pts[k+"_p"]=np.array(P); pts[k+"_e"]=np.array(E)
np.savez(f"car/pts{lod}.npz",**pts); subprocess.run(["blender","-b","--factory-startup","-P","cdt.py","--",f"car/pts{lod}.npz"],check=True,capture_output=True); T=np.load(f"car/tri{lod}.npz")
car_edge=getattr(car,'EXACT_SEAM',False); allS=np.vstack([SP[s] for s in SP]); out=[];sht=[];tris=[];nor=[];labs=[];parts=[];walls=0;lost=0;loose=[]
for k in SH:
    V,f=T[k+"_v"],T[k+"_f"]; h,v,d,sg=AX[k]; a0,b0,H,na,nb=RECT[k]; c=V[f].mean(1); r,slot,part=classify(k,c,O[k]); q=V[f]; ar=abs((q[:,1,0]-q[:,0,0])*(q[:,2,1]-q[:,0,1])-(q[:,1,1]-q[:,0,1])*(q[:,2,0]-q[:,0,0])); ok=(r>=0)&(ar>1e-5); f,c,r,slot,part=f[ok],c[ok],r[ok],slot[ok],part[ok]
    Y,R,ch,cv=(F[k][x] for x in("Y","R","ch","cv")); Y=Y.astype(float)
    def grad(ax):
        g=np.zeros_like(Y);n=np.zeros_like(Y);lo=np.s_[:-1,:] if ax==0 else np.s_[:,:-1];hi=np.s_[1:,:] if ax==0 else np.s_[:,1:];m=(R[lo]==R[hi])&np.isfinite(Y[lo])&np.isfinite(Y[hi])&~(cv[lo] if ax==0 else ch[lo]);D=np.where(m,(Y[hi]-Y[lo])/H,0);g[lo]+=D;n[lo]+=m;g[hi]+=D;n[hi]+=m;return np.where(n>0,g/np.maximum(n,1),np.nan)
    gX,gZ=grad(1),grad(0); good=np.isfinite(gX)&np.isfinite(gZ); J,I=np.mgrid[0:nb,0:na]; SA=np.vstack([q[:-1] for q in CRE[k]]);SB=np.vstack([q[1:] for q in CRE[k]]); sd=lambda a,b,p:(b[...,0]-a[...,0])*(p[...,1]-a[...,1])-(b[...,1]-a[...,1])*(p[...,0]-a[...,0])
    def near(p,rr,cc):
        global lost
        i=(p[0]-a0)/H;j=(p[1]-b0)/H
        for w in (3,7,20):
            s=np.s_[max(0,int(j)-w):int(j)+w+2,max(0,int(i)-w):int(i)+w+2]; m=(R[s]==rr)&good[s]
            if not m.any(): continue
            jj,ii=J[s][m],I[s][m]; o=np.argsort(np.hypot(ii-i,jj-j))[:50]; jj,ii=jj[o],ii[o]; Q=np.stack([a0+ii*H,b0+jj*H],1)[:,None]; x=~((sd(SA[None],SB[None],cc)*sd(SA[None],SB[None],Q)<0)&(sd(cc,Q,SA[None])*sd(cc,Q,SB[None])<0)).any(1)
            if x.any(): break
        else:
            lost+=1; m=(R==rr)&good; m=m if m.any() else good; jj,ii=J[m],I[m]; o=np.argsort(np.hypot(ii-i,jj-j))[:4]; jj,ii=jj[o],ii[o]; x=np.ones(len(jj),bool)
        jj,ii=jj[x][:5],ii[x][:5]; gx,gz=np.median(gX[jj,ii]),np.median(gZ[jj,ii]); ex,ez=np.clip([gx,gz],-1.5,1.5); dx=np.clip(p[0]-a0-ii*H,-2,2); dz=np.clip(p[1]-b0-jj*H,-2,2); n=np.array([-gx,-gz,1.]); return float(np.median(Y[jj,ii]+dx*ex+dz*ez)),n/np.linalg.norm(n)
    D=np.zeros(f.shape); N=np.zeros((*f.shape,3))
    for i in range(len(f)):
        for m in range(3):
            p=V[f[i,m]]; e=c[i]-p; l=np.linalg.norm(e); p2=p+e*min(.45,.8/max(l,1e-6)); D[i,m],N[i,m]=near(p2,r[i],c[i]); D[i,m]-=np.clip(N[i,m,0]/N[i,m,2],-1.5,1.5)*(p[0]-p2[0])+np.clip(N[i,m,1]/N[i,m,2],-1.5,1.5)*(p[1]-p2[1])
    Z3={}; acc={}
    for i in range(len(f)):
        for m in range(3): acc.setdefault(f[i,m],{}).setdefault(r[i],[]).append(D[i,m])
    seam=np.vstack([SP[s] for s in use[k]]); E0={}; tie={}
    for i in range(len(f)):
        for m in range(3): a,b=f[i,m],f[i,(m+1)%3]; E0.setdefault((min(a,b),max(a,b)),[]).append(i)
    for (a,b),g in E0.items(): # both sides of a shut line meet
        if len(g)==2 and part[g[0]]!=part[g[1]] and r[g[0]]!=r[g[1]]:
            for q in (a,b): tie.setdefault(q,[]).append({r[g[0]],r[g[1]]})
    skin={} # where a lid ends on something dark and deeper the painted side keeps its height: halfway its edge sinks and the next row of points stands before it like teeth
    if car_edge:
        for i in range(len(f)):
            for q in f[i]:
                if slot[i]==0 and q in tie: skin.setdefault(q,set()).add(r[i])
    for a,g in acc.items():
        e=np.linalg.norm(seam[:,[h,v]]-V[a],axis=1); j=np.argmin(e)
        if e[j]<.06: Z3[a]={x:seam[j] for x in g}; continue
        m={x:np.median(y) for x,y in g.items()}; o=sorted(m,key=m.get); cl=[[o[0]]]
        for x in o[1:]:
            (cl[-1].append(x) if m[x]-m[cl[-1][-1]]<.6 else cl.append([x]))
        for t in tie.get(a,[]):
            j=[x for x in cl if set(x)&t]; cl=[x for x in cl if not set(x)&t]+[sum(j,[])]
        Z3[a]={}
        for g_ in cl:
            p=np.zeros(3); p[h],p[v]=V[a]; p[d]=sg*np.mean([m[x] for x in g_ if x in skin.get(a,())] or [m[x] for x in g_])
            for x in g_: Z3[a][x]=p
    n3=np.zeros((len(f),3,3)); n3[...,h]=N[...,0]; n3[...,v]=N[...,1]; n3[...,d]=N[...,2]*sg; E={}
    for i in range(len(f)):
        tris.append([Z3[a][r[i]] for a in f[i]]); nor.append(n3[i]); out.append(1e-3*n3[i].mean(0)+np.eye(3)[d]*sg); sht.append(k); labs.append(slot[i]); parts.append(part[i])
        for m in range(3): a,b=f[i,m],f[i,(m+1)%3]; E.setdefault((min(a,b),max(a,b)),[]).append(i)
    drawn=[(np.vstack([q,q[:1]]) if cl else q) for q,cl in used[k]]; DA=np.vstack([q[:-1] for q in drawn]); DB=np.vstack([q[1:] for q in drawn]); de=DB-DA
    for (a,b),g in E.items(): # a colour or a region may only change on a drawn line, or the border follows random triangles
        if len(g)!=2 or (r[g[0]],slot[g[0]],part[g[0]])==(r[g[1]],slot[g[1]],part[g[1]]): continue
        o=0.
        for p in (V[a],V[b],(V[a]+V[b])/2): t=np.clip(((p-DA)*de).sum(1)/np.maximum((de**2).sum(1),1e-9),0,1); o=max(o,np.min(np.hypot(*(p-DA-t[:,None]*de).T)))
        if o>.35*C: loose.append((k,*((V[a]+V[b])/2).round(0).astype(int).tolist()))
    for (a,b),g in E.items(): # walls where two materials sit at different depths
        if len(g)==2 and r[g[0]]!=r[g[1]]:
            i,j=g; q=[Z3[a][r[i]],Z3[b][r[i]],Z3[b][r[j]],Z3[a][r[j]]]
            if max(np.linalg.norm(q[0]-q[3]),np.linalg.norm(q[1]-q[2]))<1e-6: continue
            if part[i]!=part[j]: continue
            on=lambda x:sum(D[x][list(f[x]).index(y)] for y in (a,b)); up,dn=(i,j) if (on(i)>on(j) if car_edge else D[i].mean()>D[j].mean()) else (j,i); w=c[dn]-c[up]; nn=np.zeros(3); e=V[b]-V[a]; t=np.array([e[1],-e[0]]); t*=np.sign(t@w) or 1; nn[h],nn[v]=t/max(np.linalg.norm(t),1e-9); L_=car.wall(k,r[up],r[dn],slot[up])
            if L_ is None: continue
            for t3 in ((0,1,2),(0,2,3)):
                w=[q[x] for x in t3]
                if np.linalg.norm(np.cross(w[1]-w[0],w[2]-w[0]))<1e-5: continue
                tris.append(w); nor.append(np.tile(nn,(3,1))); out.append(nn); sht.append('wall'); labs.append(L_); parts.append(part[up]); walls+=1
A=np.array(tris);N=np.array(nor);L_=np.array(labs);Pt=np.array(parts); g=np.cross(A[:,2]-A[:,0],A[:,1]-A[:,0]); exact=getattr(car,'EXACT_SEAM',False); fl=(g*(np.array(out) if exact else N.sum(1))).sum(1)<0; A[fl]=A[fl][:,[0,2,1]];N[fl]=N[fl][:,[0,2,1]]
A[:,:,1]=np.where(A[:,:,1]<.06,0,A[:,:,1]); A[:,:,1]*=-1;N[:,:,1]*=-1;A=A[:,[0,2,1]];N=N[:,[0,2,1]] # the pipeline's half is y<0
P,w=np.unique(A.reshape(-1,3).round(2),axis=0,return_inverse=True); f=w.ravel().reshape(-1,3); ok=(f[:,0]!=f[:,1])&(f[:,1]!=f[:,2])&(f[:,0]!=f[:,2]); f,N,L_,Pt=f[ok],N[ok],L_[ok],Pt[ok]; sht=np.repeat(np.array(sht)[ok],3); even=exact
def frayed(f): # open edges in the middle of the skin, in groups of touching edges, whichever way their triangles turn
    k=np.sort(f[:,[0,1,1,2,2,0]].reshape(-1,2),1); u,c=np.unique(k,axis=0,return_counts=True); e=u[c==1]; e=e[~(abs(P[e][:,:,1])<.01).all(1)]; to=np.arange(len(P))
    while (np.minimum(to[e[:,0]],to[e[:,1]])!=np.maximum(to[e[:,0]],to[e[:,1]])).any():
        for x,y in e: to[x]=to[y]=min(to[x],to[y])
    G=[np.unique(e[to[e[:,0]]==r]) for r in np.unique(to[e[:,0]])]
    return [l for l in G if np.ptp(P[l],0).max()<5 and np.linalg.svd(P[l]-P[l].mean(0),compute_uv=False)[1]>.02] # not a point on a straight edge, which leaves no gap
def tears(f): # small closed borders of the shell, wider than a hair, in the order that faces them outwards
    e=f[:,[0,1,1,2,2,0]].reshape(-1,2); key=np.sort(e,1)@[10**7,1]; _,i,c=np.unique(key,return_index=True,return_counts=True); e=e[i[c==1]]; e=e[~(abs(P[e][:,:,1])<.01).all(1)]; to={}; L=[]
    for a,b in e.tolist(): to.setdefault(b,[]).append(a)
    for s in list(to):
        way=[s]
        while to.get(way[-1]):
            n=to[way[-1]].pop()
            if n in way: j=way.index(n); L.append(way[j:]); way=way[:j+1]
            else: way.append(n)
    turn=lambda q:np.linalg.norm(sum(np.cross(q[i]-q[0],q[i+1]-q[0]) for i in range(1,len(q)-1)))/2
    return [l for l in L if 2<len(l)<=16 and (turn(P[l])>.02 or np.ptp(P[l],0).max()<5 and (len(l)>3 or turn(P[l])>1e-3))]
def patch(l): # the triangles over a border with the least area
    n=len(l); q=P[l]; best={(i,i+1):(0.,None) for i in range(n)}
    for w in range(2,n):
        for i in range(n-w): best[i,i+w]=min((best[i,m][0]+best[m,i+w][0]+np.linalg.norm(np.cross(q[m]-q[i],q[i+w]-q[i])),m) for m in range(i+1,i+w))
    o=[];go=[(0,n-1)]
    while go:
        i,j=go.pop(); m=best[i,j][1]
        if m is not None: o.append([l[i],l[m],l[j]]); go+=[(i,m),(m,j)]
    return o
if exact: # where three sheets meet, points under a centimetre apart cross each other: they become one point, and what is left open is patched
    for l in frayed(f):
        to=np.arange(len(P))
        for _ in l:
            for i in l:
                for j in l:
                    if np.linalg.norm(P[i]-P[j])<1: to[i]=to[j]=min(to[i],to[j])
        for r in np.unique(to[l]): P[r]=P[l[to[l]==r]].mean(0)
        f=to[f]; ok=(f[:,0]!=f[:,1])&(f[:,1]!=f[:,2])&(f[:,0]!=f[:,2]); f,N,L_,Pt=f[ok],N[ok],L_[ok],Pt[ok]; sht=sht[np.repeat(ok,3)]; print("tear drawn together at",P[l].mean(0).round(0).tolist(),int((~ok).sum()),"triangles gone")
    for l in tears(f):
        by=np.flatnonzero(np.isin(f,l).sum(1)>1); t=np.array(patch(l)); vote=lambda x:max(set(x[by].tolist()),key=x[by].tolist().count); q=P[t]; n=np.cross(q[:,2]-q[:,0],q[:,1]-q[:,0]); n/=np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1e-9)
        f=np.vstack([f,t]); N=np.vstack([N,np.repeat(n[:,None],3,1)]); L_=np.r_[L_,[vote(L_)]*len(t)]; Pt=np.r_[Pt,[vote(Pt)]*len(t)]; sht=np.r_[sht,[vote(sht[::3])]*3*len(t)]; print("tear closed at",P[l].mean(0).round(0).tolist(),len(t),"triangles")
    left=frayed(f)+tears(f)
    if left: sys.exit(f"open tears in the skin: {[P[l].mean(0).round(0).tolist() for l in left]}")
flat=f.ravel(); o=np.argsort(flat,kind="stable"); M=N.reshape(-1,3).copy(); st=np.r_[0,np.flatnonzero(np.diff(flat[o]))+1,len(o)]; B=N.reshape(-1,3); e1,e2=P[f[:,1]]-P[f[:,0]],P[f[:,2]]-P[f[:,0]]; area=np.repeat(np.linalg.norm(np.cross(e1,e2),axis=1),3)
J_=allS*[1,-1,1]; onseam=set(j for j in range(len(P)) if np.min(np.abs(J_-P[j]).max(1))<.02)
def halves(i,s): # both sheets weigh the same on their shared seam: by area the normal swings with the size of each triangle
    m=np.zeros((len(i),3))
    for x in np.unique(sht[i]): j=sht[i]==x; q=(s*j)@(B[i]*area[i,None]); m+=q/np.maximum(np.linalg.norm(q,axis=1,keepdims=True),1e-9)
    return m
for a,b in zip(st[:-1],st[1:]): i=o[a:b]; s=(B[i]@B[i].T)>(.6 if flat[i[0]] in onseam else .93); m=halves(i,s) if even and flat[i[0]] in onseam else s@(B[i]*area[i,None]); M[i]=m/np.maximum(np.linalg.norm(m,axis=1,keepdims=True),1e-9)
N=M.reshape(-1,3,3); k=np.sort(f[:,[0,1,1,2,2,0]].reshape(-1,2),1); _,cnt=np.unique(k[:,0]*10**7+k[:,1],return_counts=True); u=np.unique(k,axis=0); open_=u[cnt==1]; mid=(abs(P[open_][:,:,1])<.01).all(1); low=(P[open_][:,:,2]<66).all(1)
e=P[f]; ln=np.linalg.norm(e-np.roll(e,1,1),axis=2); sl=4*np.sqrt(3)*np.linalg.norm(np.cross(e[:,1]-e[:,0],e[:,2]-e[:,0]),axis=1)/2/(ln**2).sum(1)<.1
print("lod",lod,"half faces",len(f),"walls",walls,"slivers",int(sl.sum()),"lost",lost,"undrawn borders",len(loose),sorted(set(loose))[:24],"edges>2 faces",int((cnt>2).sum()),"cracks",int((~mid&~low).sum()),P[open_[~mid&~low]].mean(1).round(0).tolist()[:14])
np.savez(f"car/shell{lod}.npz",p=P,f=f,lab=L_,part=Pt,n=N)
