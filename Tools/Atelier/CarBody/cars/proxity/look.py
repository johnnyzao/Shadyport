"""The shared view.py, which also opens the sliding doors and the two rear leaves of the van.
blender -b --factory-startup -P look.py -- <fleet folder> proxity <output folder> 0|1|2|3   (OPEN=0..1 how far, default 1; HIDE=part,part leaves parts out)"""
import os
import sys
from pathlib import Path

sys.path.insert(0, ".")
import motion  # noqa: E402

source = Path("view.py").read_text(encoding="utf-8")
line = 'if st=="2" and n in R: ax,d=R[n]; o.rotation_euler[ax]=np.radians(d if ax==2 else -d)'
assert line in source, "the shared view changed"
new = '''if st=="2": move(o,n,R)'''


def move(o, n, R):
    import numpy as np
    from mathutils import Vector
    if n in os.environ.get("HIDE", "").split(","):
        o.hide_render = True
    t = float(os.environ.get("OPEN", 1))
    if n == "Hood":
        o.rotation_euler[1] = -np.radians(R[n][1])
    d, yaw = motion.at(n, t)
    o.location += Vector((d[0] / 100, -d[1] / 100, d[2] / 100))
    if yaw:
        o.rotation_euler[2] = -np.radians(yaw)


exec(compile(source.replace(line, new), "view.py", "exec"))
