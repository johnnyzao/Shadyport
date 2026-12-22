"""Save the eight takes named in a creative_get_flow_run_status answer. Prints no address. fetch.py STATUS"""
import json,sys,urllib.request
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
t=Path(sys.argv[1]).read_text(encoding='utf-8'); d,_=json.JSONDecoder().raw_decode(t[t.index('{'):])
names=dict(zip('FmyMgCBdDmhmYGJwBZ5E VYbpnFV0NJicKyzyYKgv 2VjaSkShjvDOnvJIIosx qsZNQ7nE9FakQehBr0sx CfpCDrNyn59iKoKZX35L 7PTmhzNiwSvznSu6o7yq JAfmjuVh9rZMZKyImpTj ecSCv4MOPGons2aRb27w'.split(),'start1 start2 start3 start4 load1 load2 load3 load4'.split()))
out=Path(__file__).parent.parent/'originals'; urls={names[g['generation_id']]:g.get('download_url') for g in d['generation_links'] if g['generation_id'] in names}
def get(k):
    n,u=k; assert u and u.startswith('https://elevenlabsusercontent.com/'),n
    p=out/(n+'.mp3')
    if not p.exists(): p.write_bytes(urllib.request.urlopen(urllib.request.Request(u,headers={'User-Agent':'Mozilla/5.0'}),timeout=60).read())
    return n,p.stat().st_size
with ThreadPoolExecutor(8) as e: print(*e.map(get,urls.items()))
