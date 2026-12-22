"""Thin layer over prop_kit for the shop furniture. Builds in Unreal axes and centimetres: X forward, Y, Z up.

Faces: f front (+X), k back (-X), t top, b bottom, l and r left and right seen from the front (+Y and -Y).
A face takes a region name, or (region, options): ppc pixels per cm, ou/ov offset in pixels, turn 90 degrees,
flip u, vflip v, span the (lo, hi) box used for the fit when several boxes share one picture.
"""
import os
import sys
import bpy
_p = os.path.dirname(os.path.abspath(__file__))
while not os.path.isdir(_p + '/.agents'): _p = os.path.dirname(_p)
sys.path.append(_p + '/.agents/skills/shadyport-decor/scripts')
from prop_kit import Kit, normal

FACE = dict(f='-x', k='+x', l='+y', r='-y', t='+z', b='-z')
# Blender axis and sign that u and v follow, seen from outside with the piece upright.
UV = {'-x': ((1, -1), (2, -1)), '+x': ((1, 1), (2, -1)), '+y': ((0, -1), (2, -1)), '-y': ((0, 1), (2, -1)), '+z': ((1, -1), (0, -1)), '-z': ((1, -1), (0, 1))}


class Shop(Kit):
    def __init__(self, script):
        super().__init__(script)
        self.glass = None

    def _project(self, face, region, lo, hi, ppc=None, ou=0, ov=0, turn=False, flip=False, vflip=False, span=None):
        x, y, w, h = self.regions[region]
        if span: lo, hi = self._to(*span)
        (ua, us), (va, vs) = UV[face]
        if turn: (ua, us), (va, vs) = (va, vs), (ua, -us)
        lu, lv = hi[ua] - lo[ua], hi[va] - lo[va]
        ku, kv = (ppc*100, ppc*100) if ppc else (w/lu, h/lv)

        def at(q):
            u = (q[ua] - lo[ua] if us > 0 else hi[ua] - q[ua])*ku
            v = (q[va] - lo[va] if vs > 0 else hi[va] - q[va])*kv
            u, v = (lu*ku - u if flip else u) + ou, (lv*kv - v if vflip else v) + ov
            return min(max(x + u, x - 3), x + w + 3), min(max(y + v, y - 3), y + h + 3)
        return at

    @staticmethod
    def _to(lo, hi): return (-hi[0]/100, lo[1]/100, lo[2]/100), (-lo[0]/100, hi[1]/100, hi[2]/100)

    def bx(self, mesh, lo, hi, faces, bevel=0, edge='bevel'):
        """edge: strip for the bevels, or a face letter to reuse its picture."""
        a, b = self._to(lo, hi)
        uv = {}
        for k, v in faces.items():
            region, opt = (v, {}) if isinstance(v, str) else v
            uv[FACE[k]] = self._project(FACE[k], region, a, b, **opt)
        keep = self.regions['bevel']
        if edge in FACE: name = FACE[edge]
        else: self.regions['bevel'], name = self.regions[edge], 'worn'
        self.box(mesh, a, b, bevel/100, uv, name)
        self.regions['bevel'] = keep

    def quad(self, mesh, points, n, region, corners=((0, 0), (1, 0), (1, 1), (0, 1))):
        """Free polygon in cm. corners: place of each point in the region, 0 to 1."""
        if len(points) > 4:     # tangents need triangles or quads: fan, the shape has to be convex
            ns = [n]*len(points) if isinstance(n[0], (int, float)) else n
            for i in range(1, len(points) - 1): self.quad(mesh, [points[k] for k in (0, i, i + 1)], [ns[k] for k in (0, i, i + 1)], region, [corners[k] for k in (0, i, i + 1)])
            return
        x, y, w, h = self.regions[region]
        mesh.poly([(-p[0]/100, p[1]/100, p[2]/100) for p in points], [(-m[0], m[1], m[2]) for m in ([n]*len(points) if isinstance(n[0], (int, float)) else n)],
                  [(x + u*w, y + v*h) for u, v in corners])

    def clear(self):
        """Second material for panes: thin, smooth, no maps."""
        if not self.glass:
            m = self.glass = bpy.data.materials.new('M_ShopGlass')
            m.use_nodes = m.use_backface_culling = True
            b = m.node_tree.nodes['Principled BSDF']
            b.inputs['Base Color'].default_value, b.inputs['Alpha'].default_value = (.42, .46, .45, 1), .07
            b.inputs['Roughness'].default_value, b.inputs['Metallic'].default_value = .06, 0
            m.surface_render_method = 'BLENDED'
        return self.glass

    def _object(self, mesh, name, pivot):
        o = super()._object(mesh, name, pivot)
        if '_Glass_' in name: o.data.materials[0] = self.clear()
        return o
