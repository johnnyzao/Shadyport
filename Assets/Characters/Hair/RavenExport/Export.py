"""Run from Blender 4.5 on a hair-only Raven style, after BuildWriter.ps1."""
import bpy
import hashlib
import json
import numpy as np
from pathlib import Path
import subprocess

source = Path(bpy.data.filepath)
style = source.stem
samples = {"Buzz": 8, "Sweep": 28, "Curtain": 28, "Knot": 40, "Crest": 28}[style]
folder = Path(__file__).resolve().parents[4] / "output/raven-hair-styles/export"
name = "Raven" + style
obj, = [o for o in bpy.context.scene.objects if o.type == "CURVES"]
assert np.allclose(obj.matrix_world, np.eye(4))
hair = obj.data
n = len(hair.curves)
assert 0 < n <= 500000 and all(len(c.points) == samples for c in hair.curves)
positions = np.empty(n * samples * 3, "f")
hair.position_data.foreach_get("vector", positions)
radii = np.empty(n * samples, "f")
hair.attributes["radius"].data.foreach_get("value", radii)
assert np.isfinite(positions).all() and np.isfinite(radii).all() and radii.min() >= 0
# Undo the Tactical fit. The V26 temple correction is specific to its bob.
xyz = (positions.reshape(n, samples, 3)*100 - [0,2.43,160.16])/[.98,.98,1.015]+[0,.16,153.13]
target = min(samples, 24 if style == "Knot" else 16)
mask = np.zeros((n, samples), bool)
mask[:, [0,1,-1]] = True
rows = np.arange(n)[:,None]
idx = np.arange(samples)[None,:]
for count in range(3, samples+1):
    left = np.maximum.accumulate(np.where(mask,idx,0),axis=1)
    right = np.minimum.accumulate(np.where(mask,idx,samples-1)[:,::-1],axis=1)[:,::-1]
    chord = xyz[rows,right]-xyz[rows,left]
    rel = xyz-xyz[rows,left]
    t = np.clip((rel*chord).sum(2)/np.maximum((chord*chord).sum(2),1e-12),0,1)
    error = np.linalg.norm(rel-chord*t[:,:,None],axis=2)
    if count >= target and error.max() <= .05:
        target = count
        break
    mask[np.arange(n),np.where(mask,-1,error).argmax(1)] = True
binary = folder / (name + ".bin")
archive = folder / (name + ".abc")
with binary.open("wb") as stream:
    np.array([n,target],"<i4").tofile(stream)
    (xyz[mask][:,[1,0,2]]*[-1,1,1]).astype("<f4").tofile(stream)
    (radii[mask.ravel()]*149).astype("<f4").tofile(stream)
subprocess.run([str(folder/"Linear.exe"),str(binary),str(archive),name],check=True)
report = dict(asset=name, curves=n, source_samples=samples, samples=target,
              max_error_mm=float(error.max()*10), bytes=archive.stat().st_size,
              source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),
              abc_sha256=hashlib.sha256(archive.read_bytes()).hexdigest())
print(report)
archive.with_suffix(".json").write_text(json.dumps(report,indent=2))
binary.unlink()

