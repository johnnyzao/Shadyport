# Pilha leve: 5 maços numa peça, detalhe do maço original cozido em cor, normal e rugosidade.
import bpy,bmesh,os,math,random
from mathutils import Matrix as M
D=os.path.dirname(os.path.abspath(__file__));bpy.ops.wm.open_mainfile(filepath=os.path.join(D,'..','..','Dinheiro','CashStack.blend'));bpy.context.preferences.filepaths.save_version=0
h=[o for o in bpy.data.objects if o.type=='MESH'][0]
for o in list(bpy.data.objects):
 if o is not h:bpy.data.objects.remove(o)
me=h.data;me.transform(h.matrix_world);h.matrix_world=M()
lo=[min(v.co[i] for v in me.vertices) for i in range(3)];hi=[max(v.co[i] for v in me.vertices) for i in range(3)];me.transform(M.Translation((-(lo[0]+hi[0])/2,-(lo[1]+hi[1])/2,-lo[2])))
T=.018;random.seed(412);tr=[M.Translation((random.uniform(-.0015,.0015),random.uniform(-.0013,.0013),T*k))@M.Rotation(math.radians(random.uniform(-1.1,1.1)),4,'Z') for k in range(5)]
highs=[h]+[h.copy() for _ in range(4)]
for o,m in zip(highs,tr):
 if o is not h:bpy.context.scene.collection.objects.link(o)
 o.matrix_world=m
bm=bmesh.new();uv=bm.loops.layers.uv.new('UV')
W,H=.1478,.0684 # ligeiramente dentro do papel para os raios acertarem sempre
for k,m in enumerate(tr):
 g=bmesh.ops.create_cube(bm,size=1)['verts']
 for v in g:v.co=m@M.Translation((0,0,T/2))@(v.co*1).__class__((v.co.x*W,v.co.y*H,v.co.z*(T-.0007 if k<4 else T-.0003)))
 for f in {f for v in g for f in v.link_faces}:f.material_index=0
# Empacotamento automático com faces visíveis em escala real e escondidas reduzidas.
low=bpy.data.meshes.new('SM_CashBrick');bm.to_mesh(low);bm.free();o=bpy.data.objects.new('SM_CashBrick',low);bpy.context.scene.collection.objects.link(o)
bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
bpy.ops.object.mode_set(mode='EDIT');b=bmesh.from_edit_mesh(low);ul=b.loops.layers.uv.active;b.normal_update()
for f in b.faces:
 n=f.normal;k=min(4,int(f.calc_center_median().z/T));esc=abs(n.z)>.5 and not(n.z>0 and k==4);s=.12 if esc else 1.
 i=tr[k].inverted();off=f.index*.5
 for l in f.loops:
  p=i@l.vert.co;a,c=(p.x,p.y) if abs(n.z)>.5 else (p.x*(1 if n.y<0 else -1),p.z) if abs(n.y)>.5 else (p.y*(1 if n.x>0 else -1),p.z)
  l[ul].uv=(a*s*5+off,c*s*5)
 f.select=True
for e in b.edges:e.seam=True
bmesh.update_edit_mesh(low);bpy.ops.uv.select_all(action='SELECT');bpy.ops.uv.pack_islands(rotate=True,scale=True,margin=.004);bpy.ops.object.mode_set(mode='OBJECT')
src=h.material_slots[0].material;src.use_nodes=True
m=bpy.data.materials.new('M_CashBrick');m.use_nodes=True;low.materials.append(m);nt=m.node_tree;bs=nt.nodes['Principled BSDF'];im={}
for s in('BaseColor','Normal','Roughness'):
 i=bpy.data.images.new('T_CashBrick_'+s,1024,1024);i.colorspace_settings.name='sRGB' if s=='BaseColor' else 'Non-Color';n=nt.nodes.new('ShaderNodeTexImage');n.image=i;im[s]=n
sc=bpy.context.scene;sc.render.engine='CYCLES';sc.cycles.samples=8;sc.cycles.device='CPU';sc.render.bake.use_selected_to_active=True;sc.render.bake.cage_extrusion=.0035;sc.render.bake.max_ray_distance=.009;sc.render.bake.margin=6
sc.render.bake.use_pass_direct=False;sc.render.bake.use_pass_indirect=False
sb=src.node_tree.nodes['Principled BSDF'] if 'Principled BSDF' in src.node_tree.nodes else [n for n in src.node_tree.nodes if n.type=='BSDF_PRINCIPLED'][0]
for l in list(sb.inputs['Metallic'].links):src.node_tree.links.remove(l)
sb.inputs['Metallic'].default_value=0
for x in highs:x.select_set(True)
o.select_set(True);bpy.context.view_layer.objects.active=o
for s,t in(('BaseColor','DIFFUSE'),('Normal','NORMAL'),('Roughness','ROUGHNESS')):
 nt.nodes.active=im[s];bpy.ops.object.bake(type=t)
import numpy as np
px={k:np.array(n.image.pixels[:],np.float32).reshape(1024,1024,4) for k,n in im.items()}
# Raios falhados e frinchas sem papel: preenche a partir dos vizinhos, nos três mapas
mau=(px['BaseColor'][...,:3].max(-1)<.16)|(px['Normal'][...,2]<.55);print('TIJOLO falhas',round(float(mau.mean())*100,2),'%')
for k,a in px.items():
 f=mau.copy();a=a.copy();a[f]=0
 for _ in range(60):
  if not f.any():break
  w=(~f).astype(np.float32);t=sum(np.roll(a*w[...,None],d,(0,1)) for d in((1,0),(-1,0),(0,1),(0,-1)));c=sum(np.roll(w,d,(0,1)) for d in((1,0),(-1,0),(0,1),(0,-1)));g=f&(c>0);a[g]=t[g]/c[g][:,None];f&=~g
 if k=='BaseColor': a[...,:3]=np.where(mau[...,None],a[...,:3]*.82,a[...,:3]) # frincha mantém uma sombra leve
 a[...,3]=1;im[k].image.pixels.foreach_set(a.ravel());im[k].image.update();im[k].image.pack()
nt.links.new(im['BaseColor'].outputs[0],bs.inputs['Base Color']);nt.links.new(im['Roughness'].outputs[0],bs.inputs['Roughness']);q=nt.nodes.new('ShaderNodeNormalMap');nt.links.new(im['Normal'].outputs[0],q.inputs[1]);nt.links.new(q.outputs[0],bs.inputs['Normal']);bs.inputs['Metallic'].default_value=0
for x in highs:bpy.data.objects.remove(x)
bpy.ops.object.select_all(action='DESELECT');o.select_set(True);low.calc_loop_triangles();print('TIJOLO tris',len(low.loop_triangles),[round(d,4) for d in o.dimensions])
bpy.ops.wm.save_as_mainfile(filepath=D+'/SM_CashBrick.blend')
bpy.ops.export_scene.gltf(filepath=D+'/tijolo.glb',use_selection=True,export_tangents=True,export_image_format='JPEG',export_jpeg_quality=90)
