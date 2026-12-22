"""Builds the tied loot sack: blender -b --factory-startup --python-exit-code 1 -P Assets/Equipment/LootSack/build.py

Centimetres in the source, metres in Blender. Front is -Y, the origin sits under the centre of the base.
"""
import bpy, math, sys
import numpy as np
from pathlib import Path
from mathutils import Vector
D = Path(__file__).resolve().parent; OUT = D.parents[2]/'output/loot-sack'; OUT.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
TAU = 2*math.pi; SEAM = math.radians(57); N = 160
sm = lambda a, b, x: (lambda t: t*t*(3-2*t))(min(1, max(0, (x-a)/(b-a))))
# Outline from the concept: height, radius, v of the atlas.
OUTLINE = [(0, .02, .02), (0, 3.5, .07), (0, 6.3, .105), (.10, 6.95, .115), (.45, 7.28, .125), (1.1, 7.48, .15), (2.4, 7.72, .21), (3.9, 7.86, .275),
           (4.35, 7.88, .30), (4.42, 7.80, .302), (6, 7.86, .37), (8, 7.72, .45), (10, 7.25, .525), (11.6, 6.45, .585), (13, 5.25, .635), (14, 4.1, .675),
           (14.7, 3.2, .70), (15.2, 2.72, .715), (15.8, 2.62, .73), (16.4, 2.75, .745), (17.2, 3.15, .77), (18.2, 3.75, .80), (19.2, 4.2, .835), (19.6, 4.32, .85),
           (19.66, 4.24, .855), (19.55, 4.15, .85), (18.6, 3.75, .82), (17.4, 2.85, .78), (16.4, 2.2, .75), (15.7, 1.6, .74), (15.4, .02, .735)]
P = np.array(OUTLINE); arc = np.concatenate([[0], np.cumsum(np.maximum(.02, np.hypot(np.diff(P[:, 0]), np.diff(P[:, 1]))))])
rows = np.unique(np.concatenate([arc, np.linspace(0, arc[-1], 74)]))
Z, R, V = (np.interp(rows, arc, P[:, i]) for i in range(3)); RIM = arc[24]
# Round off the corners of the outline, except at the base and the rim.
fine = np.linspace(0, arc[-1], 1200); r0 = np.interp(fine, arc, P[:, 1]); w = np.hanning(75); soft = np.convolve(np.pad(r0, 37, 'edge'), w/w.sum(), 'valid')
z0 = np.interp(fine, arc, P[:, 0]); mix = np.clip((z0-4.6)/1.2, 0, 1)*np.clip((RIM-.3-fine)/.8, 0, 1)
R = np.interp(rows, fine, r0*(1-mix)+soft*mix)
rng = np.random.default_rng(5)
# Pleats start at the tie, uneven in width and depth, and fade over the belly.
count = 13; centre = (np.arange(count)+rng.uniform(-.28, .28, count))/count*TAU
depth, reach, width = rng.uniform(.5, 1.0, count), rng.uniform(5, 10.5, count), rng.uniform(.085, .15, count)
lean = rng.uniform(-.018, .018, count)
wave = [(k, rng.uniform(0, TAU), a) for k, a in ((2, .12), (3, .18), (5, .12), (7, .07))]
def surface(i, th):
    z, r, s = Z[i], R[i], rows[i]; inner = s > RIM
    if 4.4 < z <= 15.6 and not inner:
        for c, d, l, w, k in zip(centre, depth, reach, width, lean):
            down = 15.4-z
            a = (th-c-k*down+math.pi) % TAU-math.pi; ww = w*(1+.10*down)
            fade = max(0, 1-down/l)**1.3
            r -= 1.35*d*fade*math.exp(-(a/ww)**2)*min(1, r/5.2)
            r += .42*d*fade*math.exp(-((abs(a)-1.9*ww)/ww)**2)
    if z > 15.2:
        # Scalloped mouth: soft lobes that open towards the rim.
        k = sm(15.6, 19.4, z); lobe = math.sin(6*th+.7+.30*math.sin(2*th+1))
        r *= 1+.17*k*lobe+.03*k*math.sin(11*th+2)
        if z < 17.4: r += .22*(1-abs(z-16)/1.6 if abs(z-16) < 1.6 else 0)*math.sin(13*th)
        z += k*(.36*math.sin(6*th+2.0)+.28*math.sin(3*th+.4))
    belly = math.exp(-((z-6.5)/5)**2) if not inner else 0
    for k, p, a in wave: r += belly*a*math.sin(k*th+p+.18*z)
    if z < 4.4 and r > 6: r += .05*math.sin(9*th+1)*sm(0, 2, z)
    x, y = r*math.sin(th), -r*math.cos(th)
    # The filling leans a little to one side and the base settles on the ground.
    return x+.10*math.sin(z*.22), y, z
verts, faces, uvs = [], [], []
for i in range(len(rows)):
    for j in range(N): verts.append(surface(i, SEAM+j/N*TAU))
for i in range(len(rows)-1):
    for j in range(N):
        a, b = i*N+j, i*N+(j+1) % N
        faces.append((a, b, b+N, a+N)); u0, u1 = j/N, (j+1)/N
        uvs += [(u0, V[i]), (u1, V[i]), (u1, V[i+1]), (u0, V[i+1])]
def rope(points, radius, taper=False):
    """Round rope swept along the points. The strands are three shallow lobes that turn with the atlas."""
    p = np.array(points, float); s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))])
    m = max(6, int(s[-1]/.16)); q = np.stack([np.interp(np.linspace(0, s[-1], m), s, p[:, i]) for i in range(3)], 1)
    for _ in range(3): q[1:-1] = (q[:-2]+2*q[1:-1]+q[2:])/4
    tan = np.gradient(q, axis=0); tan /= np.linalg.norm(tan, axis=1, keepdims=True)
    up = np.cross(tan[0], (.31, .52, .79)); up /= np.linalg.norm(up); start = len(verts); K = 12
    for i in range(m):
        up = up-tan[i]*up.dot(tan[i]); up /= np.linalg.norm(up); side = np.cross(tan[i], up); L = i/(m-1)*s[-1]
        for j in range(K):
            a = j/K*TAU; rr = radius*(1+.10*math.cos(3*(a-L/radius*.42)))*(1.12 if taper and i > m-3 else 1)
            verts.append(tuple(q[i]+(up*math.cos(a)+side*math.sin(a))*rr))
    for i in range(m-1):
        for j in range(K):
            a, b = start+i*K+j, start+i*K+(j+1) % K; faces.append((a, b, b+K, a+K))
            x0, x1 = (i/(m-1)*s[-1]/14.8, (i+1)/(m-1)*s[-1]/14.8); y0, y1 = .885+j/K*.11, .885+(j+1)/K*.11
            uvs.extend([(x0, y0), (x0, y1), (x1, y1), (x1, y0)])
    for i, o in ((0, 1), (m-1, -1)):
        ring = [start+i*K+j for j in range(K)]; faces.append(tuple(ring[::-o])); uvs.extend([(.3+.01*math.cos(j/K*TAU), .94+.02*math.sin(j/K*TAU)) for j in range(K)])
G = .36
circle = lambda z, r, tilt: [((r+.05*math.sin(3*a))*math.sin(a), -(r+.05*math.sin(3*a))*math.cos(a), z+tilt*math.cos(a)) for a in np.linspace(0, TAU, 73)]
rope(circle(15.55, 2.98, -.10), G); rope(circle(16.18, 3.02, .06), G)
f = -3.32      # front of the tie
rope([(-.95, f+.35, 16.25), (-.55, f-.10, 16.2), (-.05, f-.55, 15.95), (.35, f-.45, 15.45), (.30, f-.02, 15.05), (-.15, f+.02, 15.0)], G)
rope([(.95, f+.35, 15.5), (.55, f-.05, 15.55), (.05, f-.32, 15.75), (-.35, f-.28, 16.25), (-.10, f+.05, 16.6), (.30, f+.05, 16.35)], G)
rope([(.1, f-.25, 15.75), (-.5, f-.45, 15.45), (-1.05, f-.75, 14.75), (-1.45, f-1.55, 13.6), (-1.85, f-2.35, 12.3), (-2.25, f-3.05, 10.9)], G*.94, True)
rope([(.0, f-.25, 15.55), (.45, f-.50, 15.1), (.85, f-1.0, 14.3), (1.05, f-1.85, 13.1), (1.2, f-2.75, 11.8), (1.4, f-3.35, 10.6)], G*.94, True)
mesh = bpy.data.meshes.new('SM_LootSack'); mesh.from_pydata([tuple(c*.01 for c in p) for p in verts], [], faces); mesh.validate()
layer = mesh.uv_layers.new(name='UVMap')
assert len(layer.data) == len(uvs); layer.data.foreach_set('uv', [c for p in uvs for c in p])
mesh.shade_smooth()
o = bpy.data.objects.new('SM_LootSack', mesh); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.objects.active = o; o.select_set(True)
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.normals_make_consistent(inside=False); bpy.ops.object.mode_set(mode='OBJECT')
mat = bpy.data.materials.new('M_LootSack'); mat.use_nodes = True; mesh.materials.append(mat)
t, l = mat.node_tree.nodes, mat.node_tree.links; bsdf = t['Principled BSDF']; bsdf.inputs['Specular IOR Level'].default_value = .3
def image(stem, srgb):
    n = t.new('ShaderNodeTexImage'); n.image = bpy.data.images.load(str(D/f'T_LootSack_{stem}.png')); n.image.pack()
    n.image.colorspace_settings.name = 'sRGB' if srgb else 'Non-Color'; return n
l.new(image('BaseColor', True).outputs[0], bsdf.inputs['Base Color'])
rm = t.new('ShaderNodeSeparateColor'); l.new(image('RM', False).outputs[0], rm.inputs[0]); l.new(rm.outputs[1], bsdf.inputs['Roughness']); l.new(rm.outputs[2], bsdf.inputs['Metallic'])
nm = t.new('ShaderNodeNormalMap'); l.new(image('Normal', False).outputs[0], nm.inputs['Color']); l.new(nm.outputs[0], bsdf.inputs['Normal'])
print('SACK', [round(x*100, 2) for x in o.dimensions], 'tris', sum(len(p.vertices)-2 for p in mesh.polygons))
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.wm.save_as_mainfile(filepath=str(D/'LootSack.blend'), compress=True)
bpy.ops.export_scene.gltf(filepath=str(D/'LootSack.glb'), export_format='GLB', use_selection=True, export_tangents=False)
bpy.ops.export_scene.fbx(filepath=str(D/'SM_LootSack.fbx'), use_selection=True, object_types={'MESH'}, axis_forward='-Y', axis_up='Z', bake_anim=False, mesh_smooth_type='FACE', path_mode='STRIP')
# Study light, never saved.
sc = bpy.context.scene; sc.render.engine = 'CYCLES'; sc.cycles.samples = 24; sc.cycles.use_denoising = True; sc.view_settings.view_transform = 'Standard'
sc.world = bpy.data.worlds.new('w'); sc.world.use_nodes = True; sc.world.node_tree.nodes['Background'].inputs[0].default_value = (.8, .8, .8, 1); sc.world.node_tree.nodes['Background'].inputs[1].default_value = .75
bpy.ops.mesh.primitive_plane_add(size=6); g = bpy.data.materials.new('g'); g.diffuse_color = (.8, .8, .8, 1); g.use_nodes = True; g.node_tree.nodes['Principled BSDF'].inputs[0].default_value = (.82, .82, .82, 1); bpy.context.object.data.materials.append(g)
bpy.ops.object.light_add(type='AREA', location=(-.5, -.5, .8)); a = bpy.context.object; a.data.size = .5; a.data.energy = 7; a.rotation_euler = (Vector((0, 0, .1))-a.location).to_track_quat('-Z', 'Y').to_euler()
bpy.ops.object.camera_add(); cam = sc.camera = bpy.context.object; cam.data.lens = 85; cam.data.clip_start = .01
def shot(name, az, el, dist, look=.100, res=700, lens=85):
    az, el = math.radians(az), math.radians(el); cam.data.lens = lens
    cam.location = Vector((math.sin(az)*math.cos(el), -math.cos(az)*math.cos(el), math.sin(el)))*dist+Vector((0, 0, look))
    cam.rotation_euler = (Vector((0, 0, look))-cam.location).to_track_quat('-Z', 'Y').to_euler()
    sc.render.resolution_x = sc.render.resolution_y = res; sc.render.filepath = str(OUT/f'{name}.png'); bpy.ops.render.render(write_still=True)
only = sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
views = dict(front=(0, 15, .70), back=(180, 15, .70), side=(90, 5, .70), top=(20, 55, .70), macro=(8, 12, .27, .145), base=(15, 10, .27, .035))
for k, w in views.items():
    if not only or k in only: shot(k, *w)
