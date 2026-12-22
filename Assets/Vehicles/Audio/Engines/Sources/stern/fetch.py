"""Download the finished takes once each. Signed addresses are never printed."""
import json,sys,urllib.request
d=json.loads(open(sys.argv[1],encoding="utf-8").read()); prompts={g["generation_id"]:g["prompt"] for g in d["generations"] if "generation_id" in g} or {g.get("id"):g["prompt"] for g in d["generations"]}
seen={};n={"start":0,"load":0}
for g in d["generation_links"]:
    i=g["generation_id"]
    if i in seen: continue
    u=g["download_url"]; assert u.startswith("https://elevenlabsusercontent.com/")
    k="load" if "Stationary" in prompts[i] else "start"; n[k]+=1; seen[i]=f"{k}{n[k]}.mp3"
    open(sys.argv[2]+"/"+seen[i],"wb").write(urllib.request.urlopen(urllib.request.Request(u,headers={"User-Agent":"Mozilla/5.0"}),timeout=60).read())
    print(seen[i],i)
