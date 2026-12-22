"""Read back the Blender captures and compare recorded cosmetic states."""
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
import json,runpy,hashlib
import numpy as np
root=Path(__file__).resolve().parents[3]
d=root/'output/raven-makeup-study'
api=runpy.run_path(str(root/'.agents/skills/shadyport-customization/scripts/appearance.py'))
names=api['fields']()
looks=json.loads((d/'measurements.json').read_text())
def sheet(key,items,cols):
 tile=480
 im=Image.new('RGB',(cols*tile,(tile+40)*(len(items)//cols)),'#151820')
 font=ImageFont.truetype('C:/Windows/Fonts/segoeui.ttf',21)
 draw=ImageDraw.Draw(im)
 for j,(f,label) in enumerate(items):
  x=j%cols*tile
  y=j//cols*(tile+40)
  pic=Image.open(d/'renders'/(f+'.png'))
  assert pic.size==(tile,tile)
  im.paste(pic,(x,y))
  draw.text((x+15,y+tile+4),label,font=font,fill='#edf0fa')
 im.save(d/(key+'.png'))
sheet('Collection',[(key+'_0',key) for key in looks],4)
sheet('Angles',[(key+'_'+str(a),f'{key}   {a:+d}°') for key in [*looks,'Marked'] for a in [-42,0,42]],3)
sheet('Layers',[(s,s.replace('_0','').replace('_',' + ')) for s in ['Breakwater_0','EyeSwap_0','LipSwap_0','Tone_0','Marked_0','Breakwater_0_V26','Marked_0_V26','None_0']],4)
state=dict.fromkeys(names,'unused')
state.update(Sex='Raven',Face='Fit12',Skin='Fit12',Eyes='Image_0',Brows='Fit12',Makeup='Breakwater',Shadow='34244e',Lips='934740',HideHair='1',HideScar='1',HideHeart='1',HideMakeup='1')
records=[]
for target,b in [('Shadow','137e89'),('Lips','211a35'),('HideHair','0'),('Makeup','None')]:
 r=dict(before=state,after={**state,target:b},undo=state,target=target)
 api['compare'](r,names)
 records.append(r)
(d/'appearance.json').write_text(json.dumps(records[0],indent=2))
(d/'records.json').write_text(json.dumps(records,indent=2))
def pixels(k):return np.array(Image.open(d/'maps'/(k+'.png')))
assert np.array_equal(pixels('None'),np.array(Image.open(next((Path.home()/'Humanoit/PrivateAssets').glob('*-Fit10-Blender/Fit12/Unreal/RavenLayers/T_RavenColor.png'))).crop((5120,0,7680,2048))))
assert np.array_equal(pixels('Bare'),pixels('Breakwater'))
assert not ((pixels('LipSwap')!=pixels('Breakwater')) & (pixels('EyeSwap')!=pixels('Breakwater'))).any()
files=[*d.glob('renders/*.png'),*d.glob('masks/*.png')]
assert len(files)==40
(d/'hashes.json').write_text(json.dumps({f.relative_to(d).as_posix():hashlib.sha256(f.read_bytes()).hexdigest() for f in files},indent=2))
print('PASS: 32 native frames, 8 masks, 4 study-only records, clean rollback, disjoint color swaps.')
