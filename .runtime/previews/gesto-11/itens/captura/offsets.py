from scipy.spatial.transform import Rotation as R
import numpy as np,json
ref=json.load(open("ref.json"))
out={}
for fn in ['poses','extra']:
 data=json.load(open(fn+'.json'))
 for name,clips in data['clips'].items():
  values=[]
  for k,frames in clips.items():
   for f in frames[1:]:
    if not f['visible'] and not f['parts']:continue
    def pos(n):
     if n=='pelvis': return np.array(f['pelvisPos'])
     b=ref[n];p=b['parent']
     return pos(p)+R.from_quat(f['bones'][p]).apply(b['offset'])
    q=R.from_quat(f['bones']['hand_r']).inv()
    o=f['item']
    values.append([*q.apply(o[:3]-pos('hand_r')),*(q*R.from_quat(o[3:7])).as_quat(canonical=True),*o[7:]])
  if not values:continue
  a=np.array(values); median=np.median(a,axis=0)
  print(name,len(a),np.round(median,3),np.percentile(np.linalg.norm(a[:,:3]-median[:3],axis=1),[50,90,100]).round(3))
  out[name]=median.tolist()
json.dump(out,open('grips.json','w'))
