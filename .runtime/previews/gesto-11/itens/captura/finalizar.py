from pathlib import Path
import json,re
p=Path('poses.json')
s=p.read_text()
# These two actions have no pre-roll. Their time zero is the pose immediately preceding them.
keys=iter(['reload','jump']*7)
assert s.count('],{"time":0.016667')==14
s=re.sub(r'\],\{"time":0.016667',lambda m:'],"'+next(keys)+'":[{"time":0.016667',s)
d=json.loads(s)
for a in d['clips'].values():
    for k,prev in [('reload','aim'),('jump','run')]:
        a[k].insert(0,dict(a[prev][-1],time=0))
p.write_text(json.dumps(d,separators=(',',':')))
