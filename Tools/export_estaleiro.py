"""Prepare the approved GLBs for Unreal. Run with Blender -- <staging directory>."""
from pathlib import Path
import bpy, json, math, sys, struct, zlib
import numpy as np
from mathutils import Matrix

root = Path(__file__).resolve().parents[1]
stage = Path(sys.argv[sys.argv.index('--') + 1])
palette = {}
bpy.ops.wm.read_factory_settings(use_empty=True)

def export(obj, name):
    obj.name = 'SM_' + name
    mesh = obj.data
    uv = mesh.uv_layers.new(name='Surface') if not mesh.uv_layers else mesh.uv_layers[0]
    for face in mesh.polygons:
        # Box projection in model space keeps seams consistent on adjacent panels.
        normal = face.normal
        axis = max(range(3), key=lambda k: abs(normal[k]))
        ii, jj = [(1, 2), (0, 2), (0, 1)][axis]
        for loop in face.loop_indices:
            p = mesh.vertices[mesh.loops[loop].vertex_index].co
            uv.data[loop].uv = p[ii]*5, p[jj]*5
    for slot in obj.material_slots:
        mat = slot.material
        key = mat.name.split('.')[0]
        rgb = list(mat.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value[:3])
        palette[key] = rgb
    bpy.ops.export_scene.fbx(filepath=str(stage / (obj.name + '.fbx')), use_selection=True,
        axis_forward='-Y', axis_up='Z', bake_anim=False, mesh_smooth_type='FACE', add_leaf_bones=False)
    print('ESTALEIRO', name, obj.dimensions[:])
    bpy.ops.object.delete()

for path in sorted((root / 'Assets/Armas/Estaleiro/Modelos').glob('*.glb')):
    bpy.ops.import_scene.gltf(filepath=str(path))
    obj, = bpy.context.selected_objects
    obj.data.transform(Matrix.Rotation(math.pi,4,'Z') @ obj.matrix_world)
    obj.matrix_world = Matrix.Identity(4)
    obj.data.update()
    bpy.context.view_layer.update()
    export(obj, path.stem)

# Two removable enamel tags. Both share the same attachment origin.
for title, tint, sides in [('Farol','brass',8),('Mare','glaze',4)]:
    bits=[]
    for z,rad,depth,col,n in [(0,.006,.003,'brass',16),(-.016,.013,.004,'rub',sides),(-.016,.010,.005,tint,sides),(-.016,.005,.006,'paper',4)]:
        bpy.ops.mesh.primitive_cylinder_add(vertices=n,radius=rad,depth=depth,location=(0,0,z),rotation=(math.pi/2,0,0))
        part=bpy.context.object
        part.data.materials.append(bpy.data.materials[col])
        bits.append(part)
    for part in bits: part.select_set(True)
    bpy.context.view_layer.objects.active=bits[0]
    bpy.ops.object.join()
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    export(bpy.context.object, 'Tag'+title)
(stage/'palette.json').write_text(json.dumps(palette))

# Tileable pigment, grain and woven rubber in a single-channel surface map.
def chunk(tag, data):
    return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))
def pattern(name, values):
    pixels=np.clip(values,0,255).astype('uint8')
    data=b''.join(b'\0'+row.tobytes() for row in pixels)
    header=struct.pack('>2I5B',256,256,8,0,0,0,0)
    (stage/('T_'+name+'.png')).write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',header)+chunk(b'IDAT',zlib.compress(data))+chunk(b'IEND',b''))
y,x=np.indices((256,256))*math.tau/256
grain=np.random.default_rng(7).normal(size=(256,256))
pattern('Clay',245+grain*7+3*np.cos(x*7+y*5))
pattern('Timber',228+grain*6+19*np.sin(y*31+2*np.sin(x)+np.cos(x*3+y*4))+9*np.cos(11*y+np.sin(x*2)))
pattern('Weave',227+grain*4+21*np.sin(23*(x+y))*np.sin(23*(x-y)))

