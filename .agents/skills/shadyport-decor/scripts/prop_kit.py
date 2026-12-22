"""Blender helpers for decoration pieces: boxes with bevels, UVs on a shared sheet, three levels of detail.

A piece folder holds prop.json, regions.json, the T_<family>_*.png sheet and its own build.py:

    import sys; sys.path.append('<root>/.agents/skills/shadyport-decor/scripts')
    from prop_kit import Kit
    kit = Kit(__file__)
    def build(lod):                      # part name -> (mesh, pivot in metres)
        body = kit.mesh(); kit.box(body, (x0, y0, z0), (x1, y1, z1), .003, {'-x': kit.planar(...)}, 'worn')
        return {'Body': (body, (0, 0, 0))}
    kit.finish(build)

Blender axes in metres: front -X, right of the viewer -Y, floor at z 0. Blender (x, y, z) is Unreal (-x, y, z).
"""
import json
import os
import bpy
from mathutils import Vector

AX = {'-x': (0, 0), '+x': (0, 1), '-y': (1, 0), '+y': (1, 1), '-z': (2, 0), '+z': (2, 1)}


def normal(face):
    v = [0, 0, 0]
    v[AX[face][0]] = 1 if AX[face][1] else -1
    return tuple(v)


class Mesh:
    def __init__(self): self.faces = []

    def poly(self, points, normals, uv):
        """points, one normal per point, uv in sheet pixels. The winding follows the normals."""
        p = [Vector(q) for q in points]
        n = [Vector(q) for q in normals]
        if (p[1] - p[0]).cross(p[2] - p[0]).dot(sum(n, Vector())) < 0: p, n, uv = p[::-1], n[::-1], uv[::-1]
        self.faces.append((p, n, uv))


class Kit:
    def __init__(self, script):
        self.folder = os.path.dirname(os.path.abspath(script))
        self.spec = json.load(open(self.folder + '/prop.json', encoding='utf-8'))
        self.sheet = os.path.normpath(os.path.join(self.folder, self.spec.get('sheet', '.')))
        self.regions = json.load(open(self.sheet + '/regions.json'))
        self.size = self.spec.get('atlas', 1024)
        bpy.ops.wm.read_factory_settings(use_empty=True)
        self.material = self._material()

    def _material(self):
        m = bpy.data.materials.new('M_' + self.spec['family'])
        m.use_nodes = m.use_backface_culling = True
        nt, b = m.node_tree, m.node_tree.nodes['Principled BSDF']

        def image(tag, data):
            t = nt.nodes.new('ShaderNodeTexImage')
            t.image = bpy.data.images.load(f"{self.sheet}/T_{self.spec['family']}_{tag}.png")
            t.image.colorspace_settings.name = 'Non-Color' if data else 'sRGB'
            return t
        nt.links.new(image('BaseColor', False).outputs[0], b.inputs['Base Color'])
        split = nt.nodes.new('ShaderNodeSeparateColor')
        nt.links.new(image('ORM', True).outputs[0], split.inputs[0])
        nt.links.new(split.outputs[1], b.inputs['Roughness'])
        nt.links.new(split.outputs[2], b.inputs['Metallic'])
        bump = nt.nodes.new('ShaderNodeNormalMap')
        nt.links.new(image('Normal', True).outputs[0], bump.inputs['Color'])
        nt.links.new(bump.outputs[0], b.inputs['Normal'])
        group = bpy.data.node_groups.new('glTF Material Output', 'ShaderNodeTree')
        group.interface.new_socket('Occlusion', in_out='INPUT', socket_type='NodeSocketFloat')
        node = nt.nodes.new('ShaderNodeGroup')
        node.node_tree = group
        nt.links.new(split.outputs[0], node.inputs[0])
        return m

    @staticmethod
    def mesh(): return Mesh()

    def planar(self, region, ua, va, uo=0, vo=0, ppm=None, su=1, sv=-1, fit=None):
        """Flat projection into a region. ua, va: axes 0 to 2. uo, vo: origin in metres.
        fit=(length_u, length_v) stretches to the region, ppm keeps a scale in pixels per metre."""
        x, y, w, h = self.regions[region]
        ku, kv = (w/fit[0], h/fit[1]) if fit else (ppm, ppm)
        return lambda q: (min(max(x + su*(q[ua] - uo)*ku, x - 3), x + w + 3), min(max(y + sv*(q[va] - vo)*kv, y - 3), y + h + 3))

    def box(self, mesh, lo, hi, bevel, uv, edge=None):
        """uv: {face: projection}. Faces left out are not built: drop what nobody can see.
        Bevels join only built faces. edge='worn' uses the 'bevel' region, a face name reuses that face."""
        lim = (lo, hi)
        ax = 'xyz'

        def vert(f, g, h):
            q = [0, 0, 0]
            q[AX[f][0]] = lim[AX[f][1]][AX[f][0]]
            for e in (g, h):
                a, s = AX[e]
                q[a] = lim[s][a] + ((-bevel if s else bevel) if e in uv else 0)
            return tuple(q)
        for f in uv:
            a, b = [k for k in range(3) if k != AX[f][0]]
            p = [vert(f, i + ax[a], j + ax[b]) for i, j in ('--', '+-', '++', '-+')]
            mesh.poly(p, [normal(f)]*4, [uv[f](q) for q in p])
        if not bevel: return
        faces = list(uv)
        for i, f in enumerate(faces):
            for g in faces[i + 1:]:
                if AX[f][0] == AX[g][0]: continue
                k = 3 - AX[f][0] - AX[g][0]
                p = [vert(f, g, '-' + ax[k]), vert(f, g, '+' + ax[k]), vert(g, f, '+' + ax[k]), vert(g, f, '-' + ax[k])]
                if edge == 'worn':
                    x, y, w, h = self.regions['bevel']
                    length = min(1, abs(p[0][k] - p[1][k])/self.spec.get('bevel_m', .83))*w
                    t = [(x, y + 2), (x + length, y + 2), (x + length, y + h - 2), (x, y + h - 2)]
                else:
                    own = edge if edge in (f, g) else f
                    t = [uv[own](q) for q in p]
                mesh.poly(p, [normal(f)]*2 + [normal(g)]*2, t)
        for X in ('-x', '+x'):
            for Y in ('-y', '+y'):
                for Z in ('-z', '+z'):
                    if not (X in uv and Y in uv and Z in uv): continue
                    p = [vert(X, Y, Z), vert(Y, X, Z), vert(Z, X, Y)]
                    if edge == 'worn':
                        x, y, w, h = self.regions['bevel']
                        t = [(x + 4, y + 4), (x + 8, y + 4), (x + 6, y + 8)]
                    else: t = [uv[edge or X](q) for q in p]
                    mesh.poly(p, [normal(X), normal(Y), normal(Z)], t)

    def _object(self, mesh, name, pivot):
        points, faces, normals, uvs = [], [], [], []
        for p, n, u in mesh.faces:
            faces.append(list(range(len(points), len(points) + len(p))))
            points += [q - Vector(pivot) for q in p]
            normals += n
            uvs += u
        me = bpy.data.meshes.new(name)
        me.from_pydata(points, [], faces)
        me.materials.append(self.material)
        layer = me.uv_layers.new(name='UVMap')
        for i, (x, y) in enumerate(uvs): layer.data[i].uv = (x/self.size, 1 - y/self.size)
        for q in me.polygons: q.use_smooth = True
        me.normals_split_custom_set(normals)
        o = bpy.data.objects.new(name, me)
        o.location = pivot
        bpy.context.scene.collection.objects.link(o)
        return o

    def finish(self, build):
        """Build the three levels, write SM_<id>_LOD<n>.glb, <id>.blend with packed maps and report.json."""
        name, report = self.spec['id'], {}
        for lod in range(3):
            obs = [self._object(m, f'SM_{name}_{part}_LOD{lod}', pivot) for part, (m, pivot) in build(lod).items()]
            count = [sum(len(p.vertices) - 2 for p in o.data.polygons) for o in obs]
            pts = [o.location + v.co for o in obs for v in o.data.vertices]
            report[f'LOD{lod}'] = dict(zip([o.name for o in obs], count), total=sum(count),
                                       size_cm=[round((max(p[k] for p in pts) - min(p[k] for p in pts))*100, 2) for k in range(3)])
            bpy.ops.object.select_all(action='DESELECT')
            for o in obs: o.select_set(True)
            bpy.context.view_layer.objects.active = obs[0]
            bpy.ops.export_scene.gltf(filepath=f'{self.folder}/SM_{name}_LOD{lod}.glb', use_selection=True,
                                      export_tangents=True, export_apply=False, export_image_format='AUTO')
            for o in obs: o.hide_render = lod > 0; o.hide_set(lod > 0)
        bpy.ops.file.pack_all()
        bpy.ops.wm.save_as_mainfile(filepath=f'{self.folder}/{name}.blend')
        json.dump(report, open(self.folder + '/report.json', 'w'), indent=1)
        print('REPORT', json.dumps(report))
