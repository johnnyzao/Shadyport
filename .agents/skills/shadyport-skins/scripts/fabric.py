import argparse
import json
import subprocess
import sys
from pathlib import Path

import cv2
import numpy as np
from PIL import Image

parser = argparse.ArgumentParser(description="Textile finish of the bandana's horizontal atlas")
parser.add_argument("print_png", type=Path)
parser.add_argument("out", type=Path)
parser.add_argument("--vtd", type=Path, required=True)
parser.add_argument("--cli", type=Path)
parser.add_argument("--preset", type=int, choices=range(1,6), required=True)
parser.add_argument("--recipe", type=Path, default=Path(__file__).resolve().parents[1]/"assets/bandana.json")
parser.add_argument("--ink-mask", type=Path)
args = parser.parse_args()
sys.path.insert(0,str(args.vtd.resolve()/"tools"))
import layer_composite as vt

def read(path, mode):
    with Image.open(path) as image:
        if image.size != (2048,512):
            raise ValueError("This profile requires a 2048 × 512 atlas")
        if "A" in image.getbands() and image.getchannel("A").getextrema()[0] < 255:
            raise ValueError("The fabric profile requires an opaque image")
        return np.asarray(image.convert(mode),dtype="f")/255

def save(name,z):
    Image.fromarray(np.round(np.clip(z,0,1)*255).astype("uint8")).save(args.out/name)

a = read(args.print_png,"RGB")
pigment = read(args.ink_mask,"L") if args.ink_mask else cv2.GaussianBlur(
    np.clip((a.mean(2)-.38)*3,0,1),(5,5),.85)
warp,fill,rough,ink,relief = json.loads(args.recipe.read_text())[args.preset-1]
args.out.mkdir(parents=True,exist_ok=False)
y,x=np.mgrid[:512,:2048].astype('f')
rng=np.random.default_rng(970)
def noise(h,w):
 return cv2.resize(rng.standard_normal((h,w)).astype('f'),(2048,512),interpolation=cv2.INTER_CUBIC)
grain=noise(512,2048)
slub=noise(100,32)*.65+noise(17,480)*.35
cloud=noise(12,48)
edge=np.minimum(y,511-y)
def bell(x,w):return np.exp(-(x/w)**2)
thread=bell((x%16)-8,5.6)*(bell(edge-10,1.35)+bell(edge-29,1.15))
hem=.16*bell(edge-9,6)-.11*bell(edge-16,1.8)-.05*bell(edge-29,2)+.32*thread
u=2*np.pi*x*warp/2048+.16*slub
t=2*np.pi*y*fill/512+.14*cloud
weave=.10*np.cos(u)*np.cos(t)+.047*np.cos(u+t)+.021*np.sin(u-t)
h=weave+.013*grain+.015*slub
n=vt.rnm(vt.normal_from_height(hem+relief*pigment,1.65),vt.normal_from_height(h,1.12))

save('NormalGL.png',vt.encode_normal(n))
save('NormalDX.png',vt.encode_normal(n*[1,-1,1]))
ao=1-.065*np.maximum(0,-weave*6)-.16*bell(edge-16,2)-.09*bell(edge-29,2)
r=rough-ink*pigment+.022*grain+.019*slub+.016*cloud-.1*thread
save('ao.png',ao);save('rough.png',r)
color=a*(1+.035*cloud+.035*slub+.44*weave+.016*grain)[:,:,None]
color+=thread[:,:,None]*[.31,.27,.21]
save('BaseColor.png',color)
cli = args.cli or args.vtd/"target/release"/("vtd.exe" if sys.platform=="win32" else "vtd")
subprocess.run([cli,"pbr","pack-orm","--ao",args.out/"ao.png","--roughness",
                args.out/"rough.png","--output",args.out/"ORM.png"],check=True)
orm=read(args.out/"ORM.png","RGB")
if orm[:,:,2].any() or not np.allclose(orm[:,:,:2], np.stack([ao,r],2).clip(0,1), atol=.002):
    raise ValueError("Invalid ORM channels")
