"""Whole modelled car: fold panel returns, close panel backs, mirror the half shell and let fit.py add cabin, wells and wheels.
python assemble.py car/shell0.npz 0"""
import sys,os,shutil,subprocess; sys.dont_write_bytecode=True; sys.path.insert(0,"../../Tools/Atelier")
import numpy as np; from fvc import write; import fit; from fit import NAMES,SLOT,PIVOTS,PAIRED,inset; from soup import *
GAP=.1
def locked(p,f,target,tag):
    if target>=len(f): return f
    d="car/lk_"+tag; os.makedirs(d,exist_ok=True); f.astype("<u4").tofile(d+"/i.bin"); p.astype("<f4").tofile(d+"/p.bin"); subprocess.run(["node","simplify_locked.mjs",d,str(target)],check=True); o=np.fromfile(d+"/o.bin","<u4").reshape(-1,3); shutil.rmtree(d); return o
def build(src,lod):
    z=np.load(src); P,F,lab,part,n=z["p"].astype(float),z["f"],z["lab"],z["part"],z["n"].astype(float)
    mid=(np.abs(P[F][:,:,1])<1e-5)&(np.abs(n[:,:,1])<.6); n[mid,1]=0; n=un(n)
    P,w=np.unique(P.round(4),axis=0,return_inverse=True); F=w.ravel()[F]; ok=(F[:,0]!=F[:,1])&(F[:,1]!=F[:,2])&(F[:,0]!=F[:,2]); F,lab,part,n=F[ok],lab[ok],part[ok],n[ok]
    E=F[:,[0,1,1,2,2,0]].reshape(-1,2); own=np.repeat(np.arange(len(F)),3); k=np.sort(E,1); k=k[:,0].astype(np.int64)*len(P)+k[:,1]; u,inv=np.unique(k,return_inverse=True)
    lo=np.full(len(u),99); hi=np.full(len(u),-1); np.minimum.at(lo,inv,part[own]); np.maximum.at(hi,inv,part[own]); seam=lo!=hi
    EX=fit.extras(lod); groups={}; body={k:{} for k in PIVOTS}
    for i,label in enumerate(NAMES):
        m=part==i; f=F[m]; q=P.copy(); face=un(np.cross(P[f[:,2]]-P[f[:,0]],P[f[:,1]]-P[f[:,0]]))
        e=np.flatnonzero(seam[inv]&m[own]); a,b=E[e].T; fn=un(np.cross(P[F[own[e],2]]-P[F[own[e],0]],P[F[own[e],1]]-P[F[own[e],0]]))
        inn=un(np.cross(fn,P[b]-P[a])); third=P[F[own[e]]].mean(1)-(P[a]+P[b])/2; inn*=np.sign((inn*third).sum(1))[:,None]
        s=np.zeros_like(P); vn=np.zeros_like(P); np.add.at(s,a,inn); np.add.at(s,b,inn); np.add.at(vn,a,fn); np.add.at(vn,b,fn); s=un(s); vn=un(vn); r=np.unique(np.r_[a,b]); s[np.abs(P[:,1])<1e-5,1]=0
        q[r]+=s[r]*GAP*1.2; v=q[f]; g=np.cross(v[:,2]-v[:,0],v[:,1]-v[:,0]); bad=((g*face).sum(1)<=1e-5)
        if bad.any():
            back=np.intersect1d(np.unique(f[bad]),r); q[back]=P[back]
        v=q[f]; keep=np.linalg.norm(np.cross(v[:,2]-v[:,0],v[:,1]-v[:,0]),axis=1)>2e-4; L=lab[m]; t=soup(q,f,n[m])
        vs=np.zeros_like(P); wn=np.cross(P[f[:,2]]-P[f[:,0]],P[f[:,1]]-P[f[:,0]]); [np.add.at(vs,f[:,c_],wn) for c_ in range(3)]; vs=un(vs)
        slots={}
        for j,key in enumerate(SLOT):
            x=t[(L==j)&keep]
            for key2,y in fit.split(key,x): add(slots,key2,y)
        A,B=q[a],q[b]; 
        if label=="Body": deep=lambda p,ix:p-vn[ix]*2.2
        else: deep=lambda p,ix:inset(label,p)
        ln=np.linalg.norm(A-B,axis=1)>1e-3; DA,DB=deep(A,a),deep(B,b); step=lambda p,d:p+un(d-p)*np.minimum(.9,np.linalg.norm(d-p,axis=1)*.5)[:,None]; MA,MB=step(A,DA),step(B,DB)
        lip=lab[own[e]]==0 # painted fold at the top of the gap, dark only below it
        if lod: MA,MB=DA,DB # one fold is enough from further away
        for sl,g_ in (("paint",ln&lip),("onyx",ln&~lip)): add(slots,sl,strip(B[g_],A[g_],MA[g_],MB[g_]))
        if not lod: add(slots,"onyx",strip(MB[ln],MA[ln],DA[ln],DB[ln]))
        if not i and getattr(fit,"FOLD_BACK",False): add(slots,fit.LINING,faces(strip(B[ln],A[ln],DA[ln],DB[ln])[:,::-1,:3])) # seen from the cabin, or daylight shows beside a door
        if not i: # painted jamb under each shut line: no light or lining shows through the gap
            lid_=np.zeros_like(P); o_=np.flatnonzero(seam[inv]&~m[own]); g_=un(np.cross(P[F[own[o_],2]]-P[F[own[o_],0]],P[F[own[o_],1]]-P[F[own[o_],0]])); [np.add.at(lid_,E[o_,c_],g_) for c_ in (0,1)]; lid_=un(lid_)
            down=lambda ix:np.where((ln&~lip&(lid_[a][:,2]>.6)&(lid_[b][:,2]>.6))[:,None]&getattr(fit,'FOLD_FOLLOWS',False),lid_[ix],vn[ix])*1.1 # under a flat lid beside a steep dark wall the strip follows the lid, not to come through it
            JA,JB=A-down(a),B-down(b); under=np.where(lip[ln]|(not getattr(fit,'FOLD_FOLLOWS',False)),1.6,.5)[:,None]; w=strip(JB[ln]+s[b][ln]*.4,JA[ln]+s[a][ln]*.4,JA[ln]-s[a][ln]*under,JB[ln]-s[b][ln]*under); g_=(w[:,0,3:6]*np.repeat(vn[a][ln],2,0)).sum(1)<0; w[g_]=w[g_][:,::-1]; w[g_,:,3:6]*=-1; wb=w[:,::-1].copy(); wb[:,:,3:6]*=-1; tone=getattr(fit,"FOLD_FOLLOWS",False); two=np.repeat(lip[ln],2); add(slots,getattr(fit,"JAMB","paint"),w[two] if tone else w); add(slots,"onyx",w[~two]) if tone else None; add(slots,fit.LINING,wb) if lod<2 else None
        gl=f[(L==6)&keep]; add(slots,"window",np.concatenate([(q-vs*.25)[gl][:,::-1],-vs[gl][:,::-1],np.full((*gl.shape,2),-1.)],2)) if len(gl) else None # glass seen from inside
        so=f[(L!=6)&keep]; inn_=lambda p,ix:inset(label,p) if i else p-vs[ix]*2.2
        if i and len(gl): # close the edge between frame and glass
            k2=lambda t:np.sort(t[:,[0,1,1,2,2,0]].reshape(-1,2),1); kg=set(map(tuple,k2(gl))); fr_=np.array([x for x in map(tuple,k2(so)) if x in kg]).reshape(-1,2); x,y=q[fr_[:,0]],q[fr_[:,1]]; w=strip(x,y,inn_(y,fr_[:,1]),inn_(x,fr_[:,0])); wb=w[:,::-1].copy(); wb[:,:,3:6]*=-1; add(slots,"onyx",np.vstack([w,wb]))
        if not i: # the fixed skin gets a back at the same place: nothing can poke through and dents move both
            cc=q[so].mean(1); bk=so[fit.backed(cc)]; add(slots,fit.LINING,faces(q[bk][:,::-1]))
        if i:
            solid=f[(L!=6)&keep]; ug,fi=np.unique(solid,return_inverse=True); fi=fi.reshape(-1,3); o=locked(q[ug],fi,max(60,int(len(fi)*[.22,.3,.4][lod])),f"{lod}{i}"); x=inset(label,q[ug])[o][:,::-1]
            add(slots,fit.LINING,faces(x))
        slots={k:t[np.linalg.norm(np.cross(t[:,1,:3]-t[:,0,:3],t[:,2,:3]-t[:,0,:3]),axis=1)>2e-4] for k,t in slots.items() if len(t)}
        for lb,key,t in EX:
            if lb==label: add(slots,key,t)
        if label in PAIRED:
            body[label+"-1"]=slots; body[label+"1"]={k:flip(t) for k,t in slots.items()}
        else: body[label]={k:np.vstack([t,flip(t)]) for k,t in slots.items()}
        groups[label]=np.vstack([soup(q,f,n[m]),flip(soup(q,f,n[m]))]); print(lod,label,len(f),"gap reverted" ,int(bad.sum()))
    whole=np.vstack([soup(P,F,n),flip(soup(P,F,n))])
    total=0
    for name,ps in fit.finish(body,groups,whole,lod):
        out={}
        for k,pv,sl in ps:
            sec=[]
            for key,t in sl.items():
                t=np.asarray(t,"f4").copy(); t[:,:,:3]-=np.float32(pv); t[:,:,6:]=np.where(fit.mapped(k,key),t[:,:,6:],-1)
                t=t[np.linalg.norm(np.cross(t[:,1,:3].astype(float)-t[:,0,:3],t[:,2,:3].astype(float)-t[:,0,:3]),axis=1)>1e-5]
                if getattr(fit,"FOLD_FOLLOWS",False) and key in ("paint","onyx","Bay121820","Bay131920") and not k.startswith("Roda_"): # the game turns a face whose normal points against it, and it vanishes
                    g=np.cross(t[:,2,:3].astype(float)-t[:,0,:3],t[:,1,:3].astype(float)-t[:,0,:3]); bad=(g*t[:,:,3:6].sum(1)).sum(1)<0; t[bad,:,3:6]=un(g[bad])[:,None]
                if len(t): sec.append((key,t.reshape(-1,8))); total+=len(t)
            out[k]=(np.array(pv,float),sec)
            if lod==0: print(k,sum(len(v)//3 for _,v in sec),{a:len(v)//3 for a,v in sec})
        write(f"carfleet/{name}{'LOD%d'%lod if lod else ''}.fvc",out)
    print("TOTAL",lod,total)
os.makedirs("carfleet",exist_ok=True); lod=int(sys.argv[2]); build(sys.argv[1],lod)
