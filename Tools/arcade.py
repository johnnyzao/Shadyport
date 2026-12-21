"""Blender 4.5: original decorative sci-fi collectibles. Units in metres."""
import bpy
import sys
import math
from pathlib import Path
from mathutils import Vector
from math import pi, sin, cos

root = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root / "Tools"))
sys.dont_write_bytecode=True
from bay import COLORS
out=root / "Assets/Weapons/Studies/Arcade"
out.mkdir(parents=True,exist_ok=True)
scratch=Path(sys.argv[sys.argv.index("--")+1])
bpy.ops.wm.read_factory_settings(use_empty=True)
palette={}
for key,hexcode in COLORS.items():
    material=bpy.data.materials.new(key)
    material.use_nodes=True
    bs=material.node_tree.nodes.get("Principled BSDF")
    rgb=tuple((v/255.)**2.2 for v in bytes.fromhex(hexcode))+(1.,)
    bs.inputs["Base Color"].default_value=rgb
    bs.inputs["Metallic"].default_value=.65 if key=="steel" else .15
    bs.inputs["Roughness"].default_value=.27
    if key in ("cyan","light"):
        bs.inputs["Emission Color"].default_value=rgb
        bs.inputs["Emission Strength"].default_value=2.
    palette[key]=material

def piece(c,xyz,size,kind="box",angle=0,bevel=.012):
    if kind=="box":
        bpy.ops.mesh.primitive_cube_add(size=1)
    elif kind=="ball":
        bpy.ops.mesh.primitive_uv_sphere_add(segments=28,ring_count=14,radius=.5)
    elif kind=="orb":
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2,radius=.5)
    elif kind=="ring":
        bpy.ops.mesh.primitive_torus_add(major_radius=.43,minor_radius=.07,major_segments=40,minor_segments=10)
    ob=bpy.context.object
    ob.data.materials.append(palette[c])
    ob.scale=size
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    if kind=="box":
        mod=ob.modifiers.new("Soft edge","BEVEL")
        mod.width=min(bevel,min(size)*.39)
        mod.segments=3
        bpy.ops.object.modifier_apply(modifier=mod.name)
    if kind in ("ball","ring"):
        for face in ob.data.polygons: face.use_smooth=True
    ob.location=xyz
    ob.rotation_euler=angle if isinstance(angle,tuple) else (0,angle,0)

def halo(x,z,d,c,axis="x",y=0):
    piece(c,(x,y,z),(d,d,d),"ring",(0,pi/2,0) if axis=="x" else (pi/2,0,0))

def stripe(x,z,n,c):
    for i in range(n):
        for y in (-.051,.051):
            piece(c,(x+.022*i,y,z),(.011,.009,.038),angle=-.31)

def finish(name):
    bpy.ops.object.select_all(action="SELECT")
    bpy.context.view_layer.objects.active=bpy.context.selected_objects[0]
    bpy.ops.object.join()
    ob=bpy.context.object
    ob.name="SM_"+name
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    lo=[min(v.co[k] for v in ob.data.vertices) for k in range(3)]
    hi=[max(v.co[k] for v in ob.data.vertices) for k in range(3)]
    off=Vector(((hi[0]+lo[0])/2,(hi[1]+lo[1])/2,lo[2]))
    for v in ob.data.vertices: v.co-=off
    bpy.ops.export_scene.gltf(filepath=str(out/(name+".glb")),export_format="GLB",use_selection=True)
    bpy.ops.export_scene.fbx(filepath=str(scratch/("SM_"+name+".fbx")),use_selection=True,add_leaf_bones=False,
        use_mesh_modifiers=True,axis_forward="-Y",axis_up="Z",bake_anim=False,mesh_smooth_type="FACE")
    print("ARCADE",name,ob.dimensions[:])
    bpy.ops.object.delete()

# Retro space toy, pearl shell with three hovering bands.
piece("rubber",(-.09,0,-.076),(.067,.064,.17),angle=.37)
piece("coral",(-.109,0,-.119),(.077,.071,.052),angle=.37)
piece("coral",(-.041,0,.026),(.285,.133,.154),"ball")
piece("foam",(-.042,0,.045),(.302,.14,.098),"ball")
piece("cyan",(-.078,0,.092),(.118,.074,.072),"ball")
piece("steel",(.12,0,.035),(.179,.067,.067),"ball")
for i in range(3): halo(.084+i*.047,.035,.15-.026*i,["amber","coral","bag"][i])
piece("cyan",(.216,0,.035),(.085,)*3,"ball")
for y in [-.069,.069]:
    halo(-.07,.04,.056,"steel","y",y)
    piece("amber",(-.07,y,.04),(.037,.013,.037),"ball")
finish("Orbita")

# Crescent with floating faceted sun and a white racing stripe.
piece("slate",(-.15,0,-.056),(.086,.082,.226),angle=.28)
piece("bag",(-.17,0,-.134),(.095,.092,.032),angle=.28)
piece("blue",(-.1,0,.045),(.36,.1,.118),bevel=.04)
piece("mint",(-.13,0,.096),(.29,.11,.041))
stripe(-.229,.045,4,"light")
for d,c in ((.33,"blue"),(.255,"mint"),(.19,"cyan")): halo(.137,.061,d,c,"y")
piece("bag",(.137,0,.061),(.135,)*3,"orb")
for i in range(8):
    a=pi*.25*i
    piece("foam",(.137+.146*cos(a),0,.061+.146*sin(a)),(.029,.059,.044),angle=-a)
finish("Eclipse")

# Long floating neon plank with a striped fin and twin tails.
piece("slate",(-.16,0,-.093),(.078,.074,.209),angle=.36)
piece("amber",(-.183,0,-.145),(.09,.08,.063),angle=.36)
piece("rubber",(0,0,0),(.782,.088,.096),bevel=.026)
piece("cyan",(.107,0,.065),(.594,.055,.036))
piece("foam",(.017,0,.111),(.756,.113,.053),angle=.028)
piece("amber",(-.109,0,.012),(.361,.105,.119),bevel=.037)
piece("red",(-.318,0,.127),(.092,.061,.17),angle=-.65)
for x in (.12,.21,.30):
    piece("blue",(x,0,.024),(.032,.118,.145),angle=-.3)
stripe(-.225,.014,5,"rubber")
for s in (-1,1):
    piece("coral",(.367,.058*s,.058),(.171,.034,.045),angle=.24)
finish("Arrasto")

# Bioluminescent jellyfish.
piece("steel",(-.079,0,-.099),(.09,.08,.172),angle=.36)
piece("mint",(-.098,0,-.155),(.11,.092,.047),angle=.36)
piece("blue",(0,0,.007),(.45,.17,.176),"ball")
piece("cyan",(.004,0,.045),(.444,.175,.094),"ball")
piece("mint",(-.028,0,.082),(.371,.182,.123),"ball")
for i in range(3):
    piece("coral",(-.128+.076*i,0,.117),(.045,.044,.11-i*.013),angle=-.47)
for s in [-1,1]:
    piece("rubber",(.088,s*.082,.074),(.057,.026,.067),"ball")
    piece("foam",(.097,s*.095,.082),(.019,.009,.024),"ball")
for i in range(3):
    piece("cyan",(.234+i*.019,(i-1)*.043,.003-i*.017),(.142,.026,.026),"ball",.12*i)
finish("Medusa")

# A metallic star baton with an open centre.
piece("slate",(-.145,0,0),(.523,.059,.061))
for i in range(6):
    halo(-.362+i*.035,0,.078,"steel" if i%2 else "coral")
piece("bag",(.058,0,0),(.142,.098,.097))
halo(.234,0,.307,"amber","y")
halo(.234,0,.23,"cyan","y")
for i in range(5):
    a=pi*.4*i+pi*.1
    piece("coral",(.234+.147*cos(a),0,.147*sin(a)),(.161,.073,.098),"orb",-a)
piece("light",(.234,0,0),(.117,)*3,"orb")
finish("Estrela")
