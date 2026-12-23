"""The bronze horse of the SHELF page, picture and model approved by the player on 2026-12-23.

source/statuette.glb has the horse and its oval base (Tripo, one generation, cut to 130 000 triangles). The marble is made here.
Importing draws the full detail on the upper board. light() returns the light version, about 1 440 triangles.
"""
import bpy, bmesh, math, os
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree
D, S = bpy.data, bpy.context.scene
HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/') + '/'
WY, ZU = 4.10, 1.36
SCALE, TALL = .24, .029                       # metres for one unit of the source, height of the marble
LONG, DEEP = .105, .052                       # half of the marble
PLACE = Matrix.Translation((.74, WY - .135, ZU)) @ Matrix.Rotation(math.radians(6), 4, 'Z')
HORSE = PLACE @ Matrix.Translation((0, 0, TALL)) @ Matrix.Scale(SCALE, 4) @ Matrix.Translation((-.0175, 0, -.1085))
FLOOR = .190                                  # top of the oval base in the source


def marble():
    m = D.materials.new('statuette marble'); m.use_nodes = True; t = m.node_tree; b = t.nodes['Principled BSDF']; N, L = t.nodes.new, t.links.new
    b.inputs['Roughness'].default_value = .2
    at = N('ShaderNodeTexCoord'); far = N('ShaderNodeTexNoise'); far.inputs['Scale'].default_value = 16; far.inputs['Detail'].default_value = 6; L(at.outputs['Object'], far.inputs[0])
    mix = N('ShaderNodeMix'); mix.data_type = 'RGBA'; mix.blend_type = 'LINEAR_LIGHT'; mix.inputs[0].default_value = .035; L(at.outputs['Object'], mix.inputs[6]); L(far.outputs[1], mix.inputs[7])
    total = None
    for scale, width, power in ((13, .0045, .50), (30, .005, .13)):
        v = N('ShaderNodeTexVoronoi'); v.feature = 'DISTANCE_TO_EDGE'; v.inputs['Scale'].default_value = scale; L(mix.outputs[2], v.inputs[0])
        r = N('ShaderNodeMapRange'); r.inputs[1].default_value = 0; r.inputs[2].default_value = width; r.inputs[3].default_value = power; r.inputs[4].default_value = 0; L(v.outputs[0], r.inputs[0])
        # veins fade in and out instead of closing cells
        f = N('ShaderNodeTexNoise'); f.inputs['Scale'].default_value = scale * 1.4; L(at.outputs['Object'], f.inputs[0]); q = N('ShaderNodeMapRange'); q.inputs[1].default_value = .50; q.inputs[2].default_value = .66; L(f.outputs[0], q.inputs[0])
        k = N('ShaderNodeMath'); k.operation = 'MULTIPLY'; L(r.outputs[0], k.inputs[0]); L(q.outputs[0], k.inputs[1])
        if total: a = N('ShaderNodeMath'); L(total, a.inputs[0]); L(k.outputs[0], a.inputs[1]); total = a.outputs[0]
        else: total = k.outputs[0]
    c = N('ShaderNodeMix'); c.data_type = 'RGBA'; c.inputs[6].default_value = (.011, .011, .012, 1); c.inputs[7].default_value = (.62, .60, .56, 1); L(total, c.inputs[0]); L(c.outputs[2], b.inputs['Base Color']); return m


def block(edge):
    """The marble with a cut edge around the top, origin under its middle."""
    a, b, e = LONG, DEEP, edge; rings = [[(-a, -b, 0), (a, -b, 0), (a, b, 0), (-a, b, 0)], [(-a, -b, TALL - e), (a, -b, TALL - e), (a, b, TALL - e), (-a, b, TALL - e)], [(-a + e, -b + e, TALL), (a - e, -b + e, TALL), (a - e, b - e, TALL), (-a + e, b - e, TALL)]]
    me = D.meshes.new('marble'); me.from_pydata(sum(rings, []), [], [(3, 2, 1, 0), (8, 9, 10, 11)] + [(4 * j + i, 4 * j + (i + 1) % 4, 4 * j + 4 + (i + 1) % 4, 4 * j + 4 + i) for j in range(2) for i in range(4)])
    o = D.objects.new('marble', me); S.collection.objects.link(o); return o


# ---- full detail
_before = set(D.objects); bpy.ops.import_scene.gltf(filepath=HERE + 'source/statuette.glb'); BRONZE = next(o for o in set(D.objects) - _before if o.type == 'MESH')
for t in (BRONZE.data.materials[0].node_tree,):      # brighter bronze as in the picture, and green on the top of the base
    N, L = t.nodes.new, t.links.new; b = t.nodes['Principled BSDF']; s = b.inputs['Base Color'].links[0].from_socket; g = N('ShaderNodeVectorMath'); g.operation = 'SCALE'; g.inputs['Scale'].default_value = 1.4; L(s, g.inputs[0])
    at = N('ShaderNodeTexCoord'); xyz = N('ShaderNodeSeparateXYZ'); L(at.outputs['Object'], xyz.inputs[0]); near = N('ShaderNodeMapRange'); near.inputs[1].default_value = .197; near.inputs[2].default_value = .193; L(xyz.outputs[2], near.inputs[0])
    low = N('ShaderNodeMapRange'); low.inputs[1].default_value = .186; low.inputs[2].default_value = .189; L(xyz.outputs[2], low.inputs[0])
    big = N('ShaderNodeTexNoise'); big.inputs['Scale'].default_value = 9; big.inputs['Detail'].default_value = 10; big.inputs['Roughness'].default_value = .72; L(at.outputs['Object'], big.inputs[0]); cut = N('ShaderNodeMapRange'); cut.inputs[1].default_value = .53; cut.inputs[2].default_value = .64; cut.inputs[4].default_value = .75; L(big.outputs[0], cut.inputs[0])
    k = [N('ShaderNodeMath') for _ in range(2)]
    for m in k: m.operation = 'MULTIPLY'
    L(near.outputs[0], k[0].inputs[0]); L(low.outputs[0], k[0].inputs[1]); L(k[0].outputs[0], k[1].inputs[0]); L(cut.outputs[0], k[1].inputs[1])
    x = N('ShaderNodeMix'); x.data_type = 'RGBA'; x.inputs[7].default_value = (.075, .235, .175, 1); L(k[1].outputs[0], x.inputs[0]); L(g.outputs[0], x.inputs[6]); L(x.outputs[2], b.inputs['Base Color'])
BRONZE.parent = None; BRONZE.matrix_world = HORSE @ BRONZE.matrix_world
STONE = block(.0022); STONE.data.materials.append(marble()); chip = D.materials.new('statuette chip'); chip.use_nodes = True
chip.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.20, .19, .175, 1); chip.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = .85; STONE.data.materials.append(chip)
for i, (x, y, r) in enumerate(((-LONG, -DEEP, .0062), (.078, -DEEP - .0012, .0040))):      # a chip on a corner and one on the edge
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2, radius=r, location=(x, y, TALL + .0012)); c = bpy.context.object; c.data.materials.append(chip)
    for v in c.data.vertices: v.co *= 1 + .22 * math.sin(v.index * 7.3 + i)
    m = STONE.modifiers.new('c', 'BOOLEAN'); m.operation = 'DIFFERENCE'; m.solver = 'EXACT'; m.material_mode = 'TRANSFER'; m.object = c
    bpy.context.view_layer.objects.active = STONE; bpy.ops.object.modifier_apply(modifier='c'); D.objects.remove(c)
STONE.matrix_world = PLACE


def light(count=1445):
    made = []; o = block(.0022); o.data.transform(PLACE); made.append(o)
    # Oval base: straight sides with round ends, rim, foot and top. The source is not a true oval, so every point is measured on it.
    prof = [(.1085, .3595, .1730), (.1300, .3595, .1730), (.1370, .3500, .1640), (.1880, .3385, .1545), (.1925, .3330, .1490)]; n = 9; vs = []
    to = HORSE.inverted() @ BRONZE.matrix_world; seen = BVHTree.FromPolygons([to @ v.co for v in BRONZE.data.vertices], [tuple(p.vertices) for p in BRONZE.data.polygons])
    for z, a, b in prof:
        for s in (1, -1):
            for k in range(n + 1):
                g = math.pi * k / n; way = Vector((s * math.sin(g), -s * math.cos(g), 0)); mid = Vector((.0175 + s * (a - b), 0, 0)); far = []
                for up in (-.002, 0, .002):       # the top ring stays under the round of the edge
                    hit = seen.ray_cast(mid + way * .3 + Vector((0, 0, min(max(z, .1125), .1875) + up)), -way, .3); far.append((hit[0] - mid).xy.length if hit[0] else b)
                q = mid + way * (sorted(far)[1] - (.0045 if z > .19 else 0)); vs.append((q.x, q.y, z))
    m = 2 * (n + 1); fs = [(j * m + k, j * m + (k + 1) % m, j * m + m + (k + 1) % m, j * m + m + k) for j in range(len(prof) - 1) for k in range(m)] + [tuple(range(m * (len(prof) - 1), m * len(prof)))]
    me = D.meshes.new('oval'); me.from_pydata(vs, [], fs); me.transform(HORSE); o = D.objects.new('oval', me); S.collection.objects.link(o); made.append(o)
    for o in made:
        b = bmesh.new(); b.from_mesh(o.data); bmesh.ops.triangulate(b, faces=b.faces); b.to_mesh(o.data); b.free()
    # The horse: closed, smoothed over the grooves of the hair and then reduced, open under its feet.
    b = bmesh.new(); b.from_mesh(BRONZE.data); b.transform(HORSE.inverted() @ BRONZE.matrix_world); bmesh.ops.remove_doubles(b, verts=b.verts, dist=1e-6)
    bmesh.ops.bisect_plane(b, geom=b.verts[:] + b.edges[:] + b.faces[:], plane_co=(0, 0, FLOOR + .006), plane_no=(0, 0, 1), clear_inner=True)
    bmesh.ops.holes_fill(b, edges=[e for e in b.edges if e.is_boundary]); me = D.meshes.new('horse'); b.to_mesh(me); b.free()
    o = D.objects.new('horse', me); S.collection.objects.link(o); r = o.modifiers.new('r', 'REMESH'); r.mode = 'VOXEL'; r.voxel_size = .007
    def baked(): return D.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    me = baked(); o.modifiers.clear(); o.data = me; left = count - sum(len(q.data.polygons) for q in made)
    d = o.modifiers.new('d', 'DECIMATE'); d.ratio = (left + 8) / sum(len(p.vertices) - 2 for p in me.polygons); d.use_collapse_triangulate = True; me = baked(); o.modifiers.clear()
    b = bmesh.new(); b.from_mesh(me); bmesh.ops.delete(b, geom=[f for f in b.faces if f.normal.z < -.9 and f.calc_center_median().z < FLOOR + .012], context='FACES')
    for v in b.verts:
        if v.co.z < FLOOR + .012: v.co.z = FLOOR
    b.transform(HORSE); b.to_mesh(me); b.free(); o.data = me; made.append(o)
    for o in made:                            # the horse is all smooth, the bases keep their edges
        b = bmesh.new(); b.from_mesh(o.data)
        for f in b.faces: f.smooth = True
        for e in b.edges: e.smooth = o is made[-1] or not e.is_manifold or e.calc_face_angle(0) < math.radians(38)
        b.to_mesh(o.data); b.free()
    return made
