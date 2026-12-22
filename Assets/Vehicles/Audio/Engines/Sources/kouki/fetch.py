"""Save the takes named in a creative_get_flow_run_status answer. Prints no address. fetch.py STATUS FOLDER"""
import json,sys,urllib.request
from pathlib import Path
d=json.loads(Path(sys.argv[1]).read_text(encoding='utf-8')); out=Path(sys.argv[2]); names=dict(zip(
 'h6LE1AjcX2vk8HDjT4IK SXJm9pj9smd7zSBXrAeb EME3gQWNHAu6t8veJUol RNZY1Fr1tGSCYcvKmUqL lbkMf29I3UzzeSWfH95y 52HD4YerTJId460N9bHj 8dJkg1FZdho1RLtlYS7B C7yaUvyF68LNsZd8726E'.split(),
 'start1 start2 start3 start4 load1 load2 load3 load4'.split()))
for g in d['generation_links']:
    n=names[g['generation_id']]; p=out/(n+'.mp3'); u=g.get('download_url')
    if p.exists() or not u: continue
    assert u.startswith('https://elevenlabsusercontent.com/')
    p.write_bytes(urllib.request.urlopen(urllib.request.Request(u,headers={'User-Agent':'Mozilla/5.0'}),timeout=60).read()); print(n,p.stat().st_size)
