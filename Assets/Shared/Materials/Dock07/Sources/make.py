from pathlib import Path
import subprocess as sp,sys,json,shutil,os
D=Path(__file__).resolve().parent
os.chdir(D.parent/'rua-vtd/vtd')
from PIL import Image,ImageOps
out=D/'textures';out.mkdir(exist_ok=True)
for k,v in dict(ivory="plastered_wall",navy="163748",paint="EEB036",gate="326474",lamp="293F45",**{p.name:"custom" for p in (D/"sources").iterdir()}).items():
 if len(sys.argv)>1 and k not in sys.argv:continue
 r=dict(maps="flat",size=1024,layers=[],height_normal_strength=0.0)
 if v=='custom':r['layers']=[dict(name=k,textures='sources/'+k,height_normal=2)]
 elif len(v)>6:r['layers']=[dict(name=k,textures='scan:'+v,scan_res='1k')]
 else:
  r.update(height_normal_strength=2,layers=[dict(name=k,material='steel_painted',params=dict(color=[x/255 for x in bytes.fromhex(v)],roughness=.47))])
 if k=='bin':
  r.update(maps='maps',ambient_occlusion='maps/ambient_occlusion.png',wear='medium')
  for name,mat,opacity in [('edge_chips','steel_bare',.87),('rust_edges','iron_rusted',.66),('cavity_dirt',None,.54),('ground_dirt',None,.64)]:
   r['layers'].append(dict(name=name,opacity=opacity,mask=dict(source='preset',name=name),**(dict(material=mat) if mat else dict(fill=dict(basecolor=[.21,.17,.13],roughness=.88,metallic=0,height=.5)))))
 p=D/(k+'.json');p.write_text(json.dumps(r,indent=2))
 with (D/(k+'-run.log')).open('w') as f:
  if sp.call([sys.executable,'tools/layer_composite.py',p,'--out',D/k],stdout=f,stderr=sp.STDOUT):print('FAIL',k,flush=True);continue
 for m in ['basecolor','normal','metallic','roughness','orm']:
  shutil.copyfile(D/k/(m+'.png'),out/(k+'_'+m+'.png'))
 a,b,c=Image.open(D/k/'normal.png').split()
 Image.merge('RGB',(a,ImageOps.invert(b),c)).save(out/(k+'_dx.png'))
 print('OK',k,flush=True)


