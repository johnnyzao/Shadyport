import bpy,sys,numpy as np; from mathutils import Vector; from mathutils.geometry import delaunay_2d_cdt
z=np.load(sys.argv[-1]); o={}
for k in ("side","top","front","rear"):
    v,e,f,*_=delaunay_2d_cdt([Vector(p) for p in z[k+"_p"]],[tuple(map(int,x)) for x in z[k+"_e"]],[],0,.02); o[k+"_v"]=np.array([x[:] for x in v]); o[k+"_f"]=np.array([x[:] for x in f if len(x)==3])
np.savez(sys.argv[-1].replace("pts","tri"),**o)
