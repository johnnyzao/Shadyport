from base import *
new=Path('estiva.glb').read_bytes()
jlen=struct.unpack_from('<I',new,12)[0]
out=json.loads(new[20:20+jlen]);binary=new[28+jlen:]
mask=np.maximum.reduce([cv.imread(str(i),0) for i in Path('mascaras').glob('*.png')])
ims={im['bufferView']:im['name'] for im in doc['images']}
assert doc['nodes']==out['nodes'] and doc['materials']==out['materials']
for i,v in enumerate(out['bufferViews']):
 a=v.get('byteOffset',0);raw=binary[a:a+v['byteLength']]
 if i not in ims:assert raw==data(i);continue
 im=cv.imdecode(np.frombuffer(raw,np.uint8),-1)
 old=unpack(i)
 assert raw==Path(ims[i]+'.png').read_bytes()
 inside=np.any(old!=im,axis=2)
 assert not np.any(inside & (mask==0))
 print(ims[i],inside.sum(),'different pixels, 0 outside')
print('Non-image views identical',len(views)-len(ims),'of',len(views)-len(ims))
print('Combined mask',np.count_nonzero(mask),'of',mask.size)
