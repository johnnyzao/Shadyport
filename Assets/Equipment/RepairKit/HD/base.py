import numpy as np, cv2 as cv,json,struct
from pathlib import Path
src=Path('v2.glb').read_bytes()
sz=struct.unpack_from('<I',src,12)[0]
doc=json.loads(src[20:20+sz])
# The approved GLB embeds the original atlas labels.
for image in doc['images']:
 image['name']=image['name'].replace('estiva','repairkit')
blob=src[28+sz:]
views=doc['bufferViews']
def data(i):
 v=views[i];a=v.get('byteOffset',0);return blob[a:a+v['byteLength']]
def unpack(i):return cv.imdecode(np.frombuffer(data(i),np.uint8),-1)
if __name__=='__main__':
 for im in doc['images']:
  k=im['name'];a=unpack(im['bufferView']);b=cv.imread('../repairkit-pbr-v2/'+k+'.png',-1)
  print(k,a.shape,b.shape,np.max(cv.absdiff(a[:,:,:3],b[:,:,:3])))
