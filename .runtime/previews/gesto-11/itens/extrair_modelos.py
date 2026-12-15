import unreal as u,json,struct
from pathlib import Path
out=Path(__file__).parent
models=out/'modelos'
names=['Vaga','Brasa','Salina','Falesia','Duna','Norte','Basalto']
assets=['Estaleiro/SM_'+n for n in names]+['Estaleiro/Recarga/SM_'+n+suffix for n in names for suffix in ('_Fixed','_Piece')]+['Caldeira/'+n for n in ['Nevoa','Sismo','Lume','Breu','Farol','Alga','Eco']]+['Equipamento/Carvao/SM_Carvao','Art/Mare/SM_MareBag','Art/Barro/SM_Bevel','/Engine/BasicShapes/Cylinder','/Engine/BasicShapes/Cube']
table={}
for asset in assets:
 mesh=u.load_asset(asset if asset.startswith('/') else '/Game/Fuga/'+asset)
 if not mesh: print('MISS',asset);continue
 name=mesh.get_name()
 bbox=mesh.get_bounding_box()
 print('MESH',name,mesh.get_num_sections(0),bbox)
 sections=[]
 with (models/(name+'.bin')).open('wb') as f:
  for i in range(mesh.get_num_sections(0)):
   vs,idx,norm,uv,tang=u.ProceduralMeshLibrary.get_section_from_static_mesh(mesh,0,i)
   material=mesh.get_material(i)
   sections.append([material.get_name() if material else 'default',len(vs),len(idx)])
   for v,n in zip(vs,norm):f.write(struct.pack('<6f',v.x*.01,v.z*.01,v.y*.01,n.x,n.z,n.y))
   f.write(struct.pack('<%dI'%len(idx),*idx))
 table[name]=sections
 (models/'meshes.json').write_text(json.dumps(table,separators=(',',':')))
