# Passagem 1: geometria em escala real. Metros, X largura, frente -Y, origem no centro do chão.
import bpy,bmesh,math,os,json
from mathutils import Vector as V, Matrix as M
os.chdir(os.path.dirname(os.path.abspath(__file__)))
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
W,D,H,T=1.54,.58,.78,.06
wood=bpy.data.materials.new('Madeira');metal=bpy.data.materials.new('Metal')
parts=[]
def finish(name,bm,mat,bevel,seg=2,pid=0.):
 me=bpy.data.meshes.new(name);bm.to_mesh(me);bm.free();o=bpy.data.objects.new(name,me);bpy.context.collection.objects.link(o);me.materials.append(mat)
 if bevel:
  m=o.modifiers.new('b','BEVEL');m.width=bevel;m.segments=seg;m.limit_method='WEIGHT' if mat is wood else 'ANGLE';m.harden_normals=False;m.use_clamp_overlap=True
 for p in me.polygons:p.use_smooth=True
 m=o.modifiers.new('w','WEIGHTED_NORMAL');m.keep_sharp=False;m.weight=80
 bpy.context.view_layer.objects.active=o;o.select_set(True);bpy.ops.object.convert(target='MESH');o.select_set(False)
 a=o.data.color_attributes.new('peca','FLOAT_COLOR','CORNER')
 for d in a.data:d.color=(pid,pid,pid,1)
 parts.append(o);return o
def box(name,lo,hi,mat=metal,bevel=.0025,seg=2,pid=0.,weights=None):
 bm=bmesh.new();bmesh.ops.create_cube(bm,size=1)
 for v in bm.verts:v.co=V([lo[i] if v.co[i]<0 else hi[i] for i in range(3)])
 if weights:
  l=bm.edges.layers.float.new('bevel_weight_edge')
  for e in bm.edges:e[l]=weights(e)
 return finish(name,bm,mat,bevel,seg,pid)
# Tampo: três tábuas, juntas a 185 e 395 mm de 560 no conceito retificado.
cut=[D/2,D/2-.185*D/.56,D/2-.395*D/.56,-D/2]
for i in range(3):
 y1,y0=cut[i]-(.0006 if i else 0),cut[i+1]+(.0006 if i<2 else 0)
 def wt(e,y0=y0,y1=y1,i=i):
  a,b=[v.co for v in e.verts];inner=lambda y:(i>0 and abs(y-y1)<1e-6) or (i<2 and abs(y-y0)<1e-6)
  return .2 if abs(a.y-b.y)<1e-6 and inner(a.y) else 1.
 box(f'Tabua_{i+1}',(-W/2,y0,H-T),(W/2,y1,H),wood,.013,4,0,wt)
L=.06;cxl,cyl=W/2-.075,D/2-.075;top=H-T
for sx in(-1,1):
 for sy in(-1,1):
  n=('E' if sx<0 else 'D')+('F' if sy<0 else 'T');x,y=sx*cxl,sy*cyl
  box('Perna_'+n,(x-L/2,y-L/2,.026),(x+L/2,y+L/2,top-.0005),bevel=.003)
  box('Base_'+n,(x-L/2-.003,y-L/2-.003,.021),(x+L/2+.003,y+L/2+.003,.0265),bevel=.001,seg=1,pid=.25)
  bm=bmesh.new();bmesh.ops.create_cone(bm,cap_ends=True,segments=24,radius1=.0265,radius2=.0265,depth=.022,matrix=M.Translation((x,y,.011)));finish('Pe_'+n,bm,metal,.0025,2,1.)
  # Reforços em chapa de 4 mm, frente/verso (15 cm) e lados (11 cm).
  for face in('y','x'):
   w=.15 if face=='y' else .112;h=.142;e=.0035
   poly=[(-e,0),(w,0),(w,-.046),(L+.006,-h),(-e,-h)]
   def at(u,z,o):
    return V((x+sx*(L/2-u),y+sy*(L/2+o),top-.001+z)) if face=='y' else V((x+sx*(L/2+o),y+sy*(L/2-u),top-.001+z))
   bm=bmesh.new();a=[bm.verts.new(at(u,z,.0002)) for u,z in poly];b=[bm.verts.new(at(u,z,.0042)) for u,z in poly]
   bm.faces.new(a);bm.faces.new(b)
   for k in range(5):bm.faces.new((a[k],a[(k+1)%5],b[(k+1)%5],b[k]))
   bmesh.ops.recalc_face_normals(bm,faces=bm.faces);finish(f'Reforco_{n}_{face}',bm,metal,.0012,1)
   for k,(u,z) in enumerate([(.023,-.024),(w-.022,-.024),(.026,-h+.024)]):
    c=at(u,z,.0042);ax=V((0,sy,0)) if face=='y' else V((sx,0,0));q=ax.to_track_quat('Z','Y').to_matrix().to_4x4()
    bm=bmesh.new();r=.0098;turn=(k*37+sx*11+sy*17+(face=='x')*23)%60
    wa=bmesh.new();bmesh.ops.create_cone(wa,cap_ends=True,segments=14,radius1=r+.0018,radius2=r+.0014,depth=.0016,matrix=M.Translation(c)@q@M.Translation((0,0,.0008)));finish(f'Anilha_{n}_{face}{k}',wa,metal,0,1,.5)
    bmesh.ops.create_cone(bm,cap_ends=True,segments=6,radius1=r,radius2=r,depth=.0062,matrix=M.Translation(c)@q@M.Rotation(math.radians(turn),4,'Z')@M.Translation((0,0,.0046)))
    finish(f'Parafuso_{n}_{face}{k}',bm,metal,.0011,1,.5)
ix,iy=cxl-L/2+.001,cyl-L/2+.001
for s,n in((-1,'F'),(1,'T')):box('Travessa_'+n,(-ix,s*cyl+s*.012-.015,top-.052),(ix,s*cyl+s*.012+.015,top-.0005))
for s,n in((-1,'E'),(1,'D')):
 box('Travessa_'+n,(s*cxl-.015+s*.012,-iy,top-.052),(s*cxl+.015+s*.012,iy,top-.0005))
 box('Barra_'+n,(s*cxl-.02,-iy,BZ:=.175),(s*cxl+.02,iy,BZ+.05))
box('Barra_Central',(-cxl+.019,-.0225,BZ+.0025),(cxl-.019,.0225,BZ+.0475))
for m in(wood,metal):
 bpy.ops.object.select_all(action='DESELECT')
 g=[o for o in bpy.data.objects if o.data.materials[0]==m]
 for o in g:o.select_set(True)
 bpy.context.view_layer.objects.active=g[0];bpy.ops.object.join();o=bpy.context.object;o.name=o.data.name='Mesa_'+m.name
 while o.data.uv_layers:o.data.uv_layers.remove(o.data.uv_layers[0])
 o.data.uv_layers.new(name='UV')
# UV da madeira: projeção plana por eixo, 1,62 m = 1. Faixas conhecidas em textura.py.
o=bpy.data.objects['Mesa_Madeira'];S=1.62;uv=o.data.uv_layers[0].data
for p in o.data.polygons:
 n=p.normal;c=p.center;i=0 if c.y>cut[1] else 1 if c.y>cut[2] else 2
 a=max(range(3),key=lambda k:abs(n[k])*(1.0001 if k==2 else 1))
 for li in p.loop_indices:
  v=o.data.vertices[o.data.loops[li].vertex_index].co;x=v.x+W/2
  if a==2:t=(x+.02,(.02+i*.012+(D/2-v.y)) if n.z>0 else (.66+i*.012+(D/2-v.y)*.5))
  elif a==1:t=(x+.02,.99+(2*i+(n.y<0))*.068+(H-v.z))
  else:t=((.02 if n.x<0 else .82)+(D/2-v.y)+i*.012,1.42+(H-v.z))
  uv[li].uv=(t[0]/S,1-t[1]/S)
o=bpy.data.objects['Mesa_Metal'];bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.uv.smart_project(angle_limit=math.radians(60),island_margin=.0025,scale_to_bounds=False)
bpy.ops.object.mode_set(mode='OBJECT')
dg=bpy.context.evaluated_depsgraph_get()
for o in bpy.data.objects:
 o.data.calc_loop_triangles();u=o.data.uv_layers[0].data;xs=[d.uv.x for d in u];ys=[d.uv.y for d in u]
 print('MESA',o.name,len(o.data.loop_triangles),'tris dim',[round(d,4) for d in o.dimensions],'uv',round(min(xs),3),round(max(xs),3),round(min(ys),3),round(max(ys),3))
bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath('mesa-uv.blend'))
