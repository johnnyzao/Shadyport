"""How many threads of the second colour each lock takes, written in the four finished levels of a cut. Shape untouched.
blender -b --factory-startup --python-exit-code 1 -P threads.py -- <folder with the FBX> <SM_Name> <out folder> [crown height cm, 182.8]
Run it last: exporting the cut again loses the threads."""
import bpy,sys,numpy as np
from pathlib import Path
B,n,OUT,*r_=sys.argv[sys.argv.index('--')+1:];B,OUT=Path(B),Path(OUT);TOP=float(r_[0]) if r_ else 182.8;from mathutils.kdtree import KDTree;ref=None
OUT.mkdir(parents=True,exist_ok=True)
for lv in range(4):
    s=f'_{lv}' if lv else '';src=B/f'{n}{s}.fbx'
    [bpy.data.objects.remove(o) for o in list(bpy.data.objects)];bpy.ops.import_scene.fbx(filepath=str(src));ob=[o for o in bpy.data.objects if o.type=='MESH'][0];bpy.context.view_layer.objects.active=ob;ob.select_set(True);bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    me=ob.data;V=np.array([v.co for v in me.vertices]);li=np.empty(len(me.loops),int);me.loops.foreach_get('vertex_index',li);F=np.array([p.vertices[:] for p in me.polygons]);_,w=np.unique(np.round(V,6),axis=0,return_inverse=True);w=w.ravel();G=w[F];c=np.arange(w.max()+1)
    while 1:
        m=c[G].min(1);o=c.copy();[np.minimum.at(c,G[:,j],m) for j in range(3)];c=c[c]
        if (o==c).all():break
    c=np.unique(c,return_inverse=True)[1].ravel()[w];k=c.max()+1;S=100 if abs(V).max()<10 else 1
    if lv==0:
        C=np.array([V[c==i].mean(0) for i in range(k)])*S;z=np.array([np.ptp(V[c==i],axis=0).max() for i in range(k)])*S;q=C-np.array([0,-3,TOP-10.8]);a=np.degrees(np.arctan2(q[:,0],q[:,2]+4));rr=np.linalg.norm(q,axis=1);r=np.random.default_rng(4);pick=[]
        for b in np.arange(0,120,14):
            for sd in(1,-1):t=np.where((z>4)&(abs(abs(a)-b)<6)&(np.sign(a)==sd))[0];pick+=list(t[np.argsort(-rr[t])][:2])
        d=np.where(np.isin(np.arange(k),pick),r.uniform(.72,.92,k),r.uniform(.34,.62,k));d=np.clip(d+np.where((q[:,1]<-3)&~np.isin(np.arange(k),pick),.12,0),0,.95)
        ref=KDTree(len(V));[ref.insert(p/ (1 if S==100 else 100),i) for i,p in enumerate(V)];ref.balance();top=d[c]
    else:   # every lower lock takes the value of the near lock it lies on
        U=V if S==100 else V/100;h=np.array([top[ref.find(p)[1]] for p in U]);far=max(ref.find(p)[2] for p in U);d=np.zeros(k)
        for i in range(k):u,m=np.unique(h[c==i],return_counts=True);d[i]=u[m.argmax()]
        pick=np.where(d>=.72)[0];print('FAR mm',round(far*1000,1))
    t=me.uv_layers[1].data;x=np.empty(len(li)*2,'f');t.foreach_get('uv',x);x=x.reshape(-1,2);print('THREADS',n,lv,'tri',len(F),'locks',k,'picked',len(set(list(pick))),'was',x[:,1].min(),x[:,1].max(),[u.name for u in me.uv_layers],[m.name for m in me.materials]);x[:,1]=d[c][li];t.foreach_set('uv',x.ravel())
    bpy.ops.export_scene.fbx(filepath=str((OUT/f'{n}{s}.fbx').resolve()),use_selection=True,axis_forward='-Z',axis_up='Y',mesh_smooth_type='FACE',use_tspace=True,add_leaf_bones=False)

