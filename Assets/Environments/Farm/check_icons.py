import ast,json
from PIL import Image
from pathlib import Path
D=Path(__file__).parent
for p in D.glob('*.py'):ast.parse(p.read_text(encoding='utf-8-sig'))
assert len(list((D/'Icons').glob('*.png')))==56
for i in range(150,178):
 for suf in ('','_Card'):
  im=Image.open(D/'Icons'/f'T_Farm_{i}{suf}.png')
  im.load()
  assert im.size==((256,256) if suf or i>=160 else (256,512) if i==150 else (512,256))
  if not suf:assert im.getchannel('A').getextrema()==(0,255)
print('56 PNG OK')
