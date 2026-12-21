import bpy,sys
a=sys.argv[sys.argv.index('--')+1:]
if a[0].endswith('.blend'): bpy.ops.wm.open_mainfile(filepath=a[0])
else:
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=a[0])
o=[o for o in bpy.data.objects if o.type=='MESH'][0]
M=o.matrix_world; V=[M@v.co for v in o.data.vertices]
x0,x1=float(a[1]),float(a[2])
for zi in range(int(a[3]),int(a[4]),-1):
    z=zi/100; xs=[];ys=[]
    for e in o.data.edges:
        p,q=V[e.vertices[0]],V[e.vertices[1]]
        if (p.z-z)*(q.z-z)<0:
            t=(z-p.z)/(q.z-p.z); r=p+(q-p)*t
            if x0<r.x<x1: xs.append(r.x); ys.append(r.y)
    if xs: print('SEC z%+.2f x[%+.3f,%+.3f] y[%+.3f,%+.3f]'%(z,min(xs),max(xs),min(ys),max(ys)))
