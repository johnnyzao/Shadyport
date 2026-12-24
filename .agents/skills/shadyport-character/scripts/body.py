"""Shared by the body scripts: arguments, geometry, and the map that lets one set of numbers serve every body.

Metres, Z up, face towards -Y, the character's left on +X. Heights in these scripts are written on a tall reference body
(crown 1.828). `Marks` finds the joints, the eyes and the crown of the character at hand and turns its points into that body."""
import math
import sys

import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

FINGERS = ('hand', 'thumb', 'index', 'middle', 'ring', 'pinky')
ARM = ('upperarm', 'lowerarm') + FINGERS
LEG = ('thigh', 'calf', 'foot', 'ball')
BUDGET = 12388          # whole dressed character, near level
REFERENCE = dict(floor=0., foot_l=.0888, calf_l=.4944, thigh_l=.9305, spine_05=1.3662, upperarm_l=1.4481, neck_01=1.5371, chin=1.609, eye=1.7132, crown=1.828)
EYE_X = .0323           # half the distance between the eyes on the reference body


def args():
    return sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []


def ease(t):
    t = np.clip(t, 0, 1)
    return t * t * (3 - 2 * t)


def bump(a, c, w):
    return np.exp(-((a - c) / w) ** 2)


def rig():
    found = [o for o in bpy.data.objects if o.type == 'ARMATURE']
    if len(found) != 1:
        raise SystemExit(f'one skeleton expected, found {[o.name for o in found]}')
    return found[0]


def points(ob):
    a = np.empty(len(ob.data.vertices) * 3)
    ob.data.vertices.foreach_get('co', a)
    m = np.array(ob.matrix_world)
    return a.reshape(-1, 3) @ m[:3, :3].T + m[:3, 3]


def triangles(ob):
    ob.data.calc_loop_triangles()
    return np.array([t.vertices[:] for t in ob.data.loop_triangles]).reshape(-1, 3)


def tree(P, T):
    return BVHTree.FromPolygons([tuple(p) for p in P], [tuple(int(i) for i in t) for t in T])


def shares(ob, starts):
    """How much each vertex follows the bones whose names begin with `starts`."""
    names = {g.index: g.name for g in ob.vertex_groups}
    out = np.zeros(len(ob.data.vertices))
    for v in ob.data.vertices:
        for g in v.groups:
            if names[g.group].startswith(tuple(starts)):
                out[v.index] += g.weight
    return out


class Marks:
    """Where this body differs from the reference. eyes: the eyeball object, or the centre of the left one in metres."""

    def __init__(self, rig_ob, skin, eyes):
        bone = {b.name: np.array(rig_ob.matrix_world @ b.head_local) for b in rig_ob.data.bones}
        P = points(skin)
        self.crown = P[:, 2].max()
        if isinstance(eyes, bpy.types.Object):
            E = points(eyes)
            E = E[E[:, 0] > 0]
            self.eye = (E.min(0) + E.max(0)) / 2
        else:
            self.eye = np.array(eyes, float)
        head = P[(P[:, 2] > self.eye[2] - .15) & (abs(P[:, 0]) < .008)]
        front = head[head[:, 1] < head[:, 1].min() + .05]
        here = dict(floor=0., eye=self.eye[2], crown=self.crown, **{k: bone[k][2] for k in REFERENCE if k in bone})
        scale = (self.crown - self.eye[2]) / (REFERENCE['crown'] - REFERENCE['eye'])
        here['chin'] = self.eye[2] - (REFERENCE['eye'] - REFERENCE['chin']) * scale
        keys = sorted(REFERENCE, key=REFERENCE.get)
        self.there = np.array([REFERENCE[k] for k in keys])
        self.here = np.array([here[k] for k in keys])
        if (np.diff(self.here) <= 0).any():
            raise SystemExit(f'joints out of order: {here}')
        self.wide = EYE_X / self.eye[0]
        self.front = front[:, 1].min() if len(front) else 0

    def z(self, z):
        """Height of this body for a height of the reference."""
        return np.interp(z, self.there, self.here)

    def canon(self, P):
        """Points of this body moved to the reference: heights by joints, the head also in width and depth."""
        Q = np.array(P, float)
        Q[:, 2] = np.interp(P[:, 2], self.here, self.there)
        h = ease((Q[:, 2] - 1.56) / .05)
        Q[:, 0] *= 1 + (self.wide - 1) * h
        Q[:, 1] = Q[:, 1] * (1 - h) + ((P[:, 1] - self.eye[1]) * self.wide - .102) * h
        return Q


def studio(width=900, height=900):
    """Plain grey pictures to judge shape."""
    s = bpy.context.scene
    s.render.engine = 'BLENDER_WORKBENCH'
    sh = s.display.shading
    sh.light, sh.color_type, sh.single_color = 'STUDIO', 'SINGLE', (.62, .60, .58)
    sh.show_cavity, sh.cavity_type, sh.show_backface_culling = True, 'BOTH', False
    s.display.render_aa = '8'
    s.render.resolution_x, s.render.resolution_y = width, height
    s.view_settings.view_transform = 'Standard'
    s.world = s.world or bpy.data.worlds.new('W')
    s.world.color = (.05, .05, .06)
    c = bpy.data.cameras.new('camera')
    c.type, c.clip_end = 'ORTHO', 50
    o = bpy.data.objects.new('camera', c)
    s.collection.objects.link(o)
    s.camera = o
    return o


def shot(cam, centre, angle, scale, path):
    a = math.radians(angle)
    d = Vector((math.sin(a), -math.cos(a), 0))
    cam.location = Vector(centre) + d * 6
    cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    cam.data.ortho_scale = scale
    bpy.context.scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)


def only(ob):
    for q in list(bpy.context.selected_objects):
        q.select_set(False)
    ob.hide_set(False)
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob


# Raven's own heights, for the tables measured on her: armpits and the face paint sheet
RAVEN = dict(floor=0., foot_l=.0811, calf_l=.4754, thigh_l=.9047, spine_05=1.298, upperarm_l=1.3744, neck_01=1.4564, eye=1.62785, crown=1.732)
RAVEN_EYE = (.02875, -.07977, 1.62785)


def like_raven(P, rig_ob, crown, eye):
    """Points of this body moved to Raven's: heights by joints, the head also in width and depth."""
    here = dict(floor=0., eye=eye[2], crown=crown, **{b.name: (rig_ob.matrix_world @ b.head_local).z for b in rig_ob.data.bones if b.name in RAVEN})
    keys = sorted(RAVEN, key=RAVEN.get)
    Q = np.array(P, float)
    Q[:, 2] = np.interp(P[:, 2], [here[k] for k in keys], [RAVEN[k] for k in keys])
    h, k = ease((Q[:, 2] - 1.47) / .03), RAVEN_EYE[0] / eye[0]
    Q[:, 0] *= 1 + (k - 1) * h
    Q[:, 1] = Q[:, 1] * (1 - h) + ((P[:, 1] - eye[1]) * k + RAVEN_EYE[1]) * h
    return Q


def weights(ob):
    W = np.zeros((len(ob.data.vertices), len(ob.vertex_groups)))
    for v in ob.data.vertices:
        for g in v.groups:
            W[v.index, g.group] = g.weight
    return W / np.maximum(W.sum(1, keepdims=True), 1e-9)


def set_weights(ob, W, rows):
    """Four strongest bones of each row, adding up to one."""
    for i in rows:
        i = int(i)
        o = np.argsort(-W[i])[:4]
        t = W[i, o].sum()
        for g in [g.group for g in ob.data.vertices[i].groups]:
            ob.vertex_groups[g].remove([i])
        for j in o:
            if W[i, j] / t > 1e-4:
                ob.vertex_groups[int(j)].add([i], float(W[i, j] / t), 'REPLACE')


def export(ob, rig_ob, path):
    """The one way out to Unreal. Changing any of these options turns the character or breaks its shading."""
    only(rig_ob)
    ob.hide_set(False)
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=str(path), use_selection=True, apply_unit_scale=True, axis_forward='-Y', axis_up='Z', object_types={'ARMATURE', 'MESH'},
                             use_mesh_modifiers=False, mesh_smooth_type='FACE', bake_anim=False, path_mode='STRIP', colors_type='LINEAR', use_triangles=True, add_leaf_bones=False)
