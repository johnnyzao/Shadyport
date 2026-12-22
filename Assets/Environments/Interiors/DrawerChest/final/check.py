"""Own checks on the three GLBs: size, pivots, normals, degenerate or duplicate faces, coplanar overlaps, motion clearance."""
import json,struct,numpy as np,itertools
bad=0
def ck(n,ok,info=''):
    global bad; bad+=not ok; print('OK  ' if ok else 'FAIL',n,info)
for l in range(3):
    b=open(f'SM_DrawerChest_LOD{l}.glb','rb').read(); n=struct.unpack_from('<I',b,12)[0]; d=json.loads(b[20:20+n]); st=28+n
    def acc(i):
        a=d['accessors'][i]; v=d['bufferViews'][a['bufferView']]; t={5126:'<f4',5123:'<u2',5125:'<u4'}[a['componentType']]; k={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}[a['type']]
        return np.frombuffer(b,t,a['count']*k,st+v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1,k)
    T=0; parts={}
    for nd in d['nodes']:
        p=d['meshes'][nd['mesh']]['primitives']; ck(f'LOD{l} {nd["name"]} one material',len(p)==1)
        a=p[0]['attributes']; P,N,U=acc(a['POSITION'])+np.array(nd.get('translation',[0,0,0])),acc(a['NORMAL']),acc(a['TEXCOORD_0']); I=acc(p[0]['indices']).reshape(-1,3); T+=len(I)
        t=P[I]; g=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0]); A=np.linalg.norm(g,axis=1)/2; u=U[I]; ua=np.abs((u[:,1]-u[:,0])[:,0]*(u[:,2]-u[:,0])[:,1]-(u[:,1]-u[:,0])[:,1]*(u[:,2]-u[:,0])[:,0])/2
        ck(f'LOD{l} {nd["name"]} geometry',(A>1e-8).all() and ((g*N[I].sum(1)).sum(1)>0).all() and (ua>1e-9).all() and U.min()>=0 and U.max()<=1 and 'TANGENT' in a,f'{len(I)} tris, min area {A.min()*1e4:.4f} cm2')
        parts[nd['name']]=(t,g/np.linalg.norm(g,axis=1)[:,None])
    X=np.concatenate([v[0].reshape(-1,3) for v in parts.values()]); s=np.ptp(X,0)*100; ck(f'LOD{l} size',np.allclose(sorted(s),[48,80,90],atol=.02),s.round(2)); ck(f'LOD{l} on the floor',abs(X[:,1].min())<1e-5)
    # coplanar faces that overlap and look the same way: would flicker
    t=np.concatenate([v[0] for v in parts.values()]); g=np.concatenate([v[1] for v in parts.values()]); hits=[]
    for i,j in itertools.combinations(range(len(t)),2):
        if g[i]@g[j]>.9999 and abs((t[j][0]-t[i][0])@g[i])<2e-5:
            k=np.argmax(abs(g[i])); q=[np.delete(v,k,1) for v in (t[i],t[j])]; ov=1e9
            for a_ in q:
                for e in range(3):
                    n=a_[(e+1)%3]-a_[e]; n=np.array([-n[1],n[0]])/np.linalg.norm(n); x,y=q[0]@n,q[1]@n; ov=min(ov,min(x.max(),y.max())-max(x.min(),y.min()))
            if ov>2e-4: hits.append((t[i].mean(0).round(3).tolist(),round(ov*1000,1)))
    ck(f'LOD{l} no flicker',not hits,hits[:4]); print('    total',T,'KB',len(b)//1024)
    if l==0:
        ks=sorted(k for k in parts if 'Drawer' in k and 'Body' not in k); B=parts[[k for k in parts if 'Body' in k][0]][0]
        inn=.368
        for k in ks:
            q=parts[k][0].reshape(-1,3); ck(k+' clears the frame while sliding',abs(q[:,2]).max()<inn,f'gap {(inn-abs(q[:,2]).max())*1000:.1f} mm')
        z=[(parts[k][0][...,1].min(),parts[k][0][...,1].max()) for k in ks]; ck('gap between drawers',all(z[i+1][0]-z[i][1]>.002 for i in range(2)),[round((z[i+1][0]-z[i][1])*1000,1) for i in range(2)])
        q=parts[ks[2]][0].reshape(-1,3); ck('tray stays in the frame when open',q[:,0].max()-.3264>-.212+.02,f'{(q[:,0].max()-.3264+.212)*100:.1f} cm')
print('FAILED' if bad else 'ALL OK',bad); raise SystemExit(bad>0)
