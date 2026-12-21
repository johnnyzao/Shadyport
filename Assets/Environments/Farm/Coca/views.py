import json
from PIL import Image,ImageDraw
from pathlib import Path
p=Path(__file__).resolve().parent
c=json.loads((p/'manifest.json').read_text())['colors']
im=Image.new('RGB',(840,900),'#25313b')
d=ImageDraw.Draw(im)
for i,(name,faces) in enumerate(json.loads((p/'faces.json').read_text()).items()):
    for j,(a,b,z,s) in enumerate([(0,2,1,1),(0,2,1,-1),(1,2,0,1),(1,2,0,-1),(0,1,2,1),(0,1,2,-1)]):
        for k,vs in sorted(faces,key=lambda f:s*sum(v[z] for v in f[1])/len(f[1])):
            d.polygon([(60+i*120+s*v[a]*1.4,75+j*150-(v[b]-(45 if b==2 else 0))*1.4) for v in vs],fill=tuple(int(x**.45*255) for x in c[k]))
im.save(p/'views.png')
