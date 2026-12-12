"""Generate the Maré GT and the case with Blender 4.5 in metres.

Run blender --background --python-exit-code 1 --python Tools/mare.py.
The car points along +X. The wheel faces Blender -Y, which becomes +Y in Unreal.
"""
from math import copysign, cos, pi, sin
from pathlib import Path
import sys

import bpy

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from baia import COLORS


OUT = Path(__file__).resolve().parents[1] / "Assets/Veiculos/Modelos/Mare"
bpy.ops.wm.read_factory_settings(use_empty=True)
palette = {}
for name, color in (COLORS | {"Clay": COLORS["mint"]}).items():
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = tuple((channel / 255)**2.2 for channel in bytes.fromhex(color)) + (1.0,)
    palette[name] = mat


def activate(obj):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj


def finish_piece(obj, color, label):
    obj.name = label
    obj.data.materials.append(palette[color])
    for face in obj.data.polygons:
        face.use_smooth = True
    return obj


def box(label, color, center, size, radius, rotation=(0, 0, 0)):
    bpy.ops.mesh.primitive_cube_add(size=1, location=center)
    obj = bpy.context.object
    obj.scale = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.rotation_euler = rotation
    bevel = obj.modifiers.new("Rounded edges", "BEVEL")
    bevel.width = radius
    bevel.segments = 4
    bpy.ops.object.modifier_apply(modifier=bevel.name)
    finish_piece(obj, color, label)
    normals = obj.modifiers.new("Face normals", "WEIGHTED_NORMAL")
    bpy.ops.object.modifier_apply(modifier=normals.name)
    return obj


def ellipsoid(label, color, center, radii, rotation=(0, 0, 0)):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=24, ring_count=12, location=center)
    obj = bpy.context.object
    obj.scale = radii
    obj.rotation_euler = rotation
    return finish_piece(obj, color, label)


def curve(label, color, points, radius):
    data = bpy.data.curves.new(label, "CURVE")
    data.dimensions = "3D"
    data.resolution_u = 5
    data.bevel_depth = radius
    data.bevel_resolution = 2
    data.use_fill_caps = True
    spline = data.splines.new("BEZIER")
    spline.bezier_points.add(len(points) - 1)
    for point, position in zip(spline.bezier_points, points):
        point.co = position
        point.handle_left_type = point.handle_right_type = "AUTO"
    obj = bpy.data.objects.new(label, data)
    bpy.context.collection.objects.link(obj)
    activate(obj)
    bpy.ops.object.convert(target="MESH")
    return finish_piece(bpy.context.object, color, label)


def ring_surface(label, color, rings, closed=False):
    count = len(rings[0])
    faces = [
        (row*count+i, row*count+(i+1)%count, (row+1)%len(rings)*count+(i+1)%count,
         (row+1)%len(rings)*count+i)
        for row in range(len(rings) if closed else len(rings)-1) for i in range(count)
    ]
    if not closed:
        faces.extend((tuple(reversed(range(count))), tuple(range((len(rings)-1)*count, len(rings)*count))))
    mesh = bpy.data.meshes.new(label)
    mesh.from_pydata([v for ring in rings for v in ring], [], faces)
    mesh.update()
    obj = bpy.data.objects.new(label, mesh)
    bpy.context.collection.objects.link(obj)
    activate(obj)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    return finish_piece(obj, color, label)


def coachwork(label, color, profile, roundness):
    # Each cross-section sets X, half-width, belly and crown.
    section = []
    for index in range(24):
        angle = index * pi / 12
        section.append((copysign(abs(cos(angle))**roundness, cos(angle)),
                        copysign(abs(sin(angle))**roundness, sin(angle))))
    rings = [[(x, width*y, low+(high-low)*(z+1)/2) for y, z in section]
             for x, width, low, high in profile]
    obj = ring_surface(label, color, rings)
    mod = obj.modifiers.new("Clay surface", "SUBSURF")
    mod.levels = 2
    bpy.ops.object.modifier_apply(modifier=mod.name)
    return obj


def cut(obj, cutter):
    activate(obj)
    mod = obj.modifiers.new("Recess", "BOOLEAN")
    mod.operation = "DIFFERENCE"
    mod.object = cutter
    bpy.ops.object.modifier_apply(modifier=mod.name)
    bpy.data.objects.remove(cutter, do_unlink=True)


def export(name):
    bpy.ops.object.select_all(action="SELECT")
    bpy.context.view_layer.objects.active = bpy.context.selected_objects[0]
    bpy.ops.object.join()
    obj = bpy.context.object
    obj.name = name
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    bpy.ops.export_scene.fbx(filepath=str(OUT / (name+".fbx")), use_selection=True,
                             add_leaf_bones=False, bake_anim=False, mesh_smooth_type="FACE",
                             axis_forward="-Y", axis_up="Z")
    print(name, tuple(round(d, 3) for d in obj.dimensions), len(obj.data.polygons),
          [slot.name for slot in obj.material_slots])
    bpy.ops.object.delete()


def body():
    shell = coachwork("Coachwork", "Clay", (
        (-2.23,.56,.27,.68), (-2.20,.80,.19,.77), (-2.10,.93,.16,.815),
        (-1.84,.99,.14,.845), (-1.45,1.00,.12,.868), (-1.07,.962,.115,.85),
        (-.63,.93,.11,.80), (.14,.923,.11,.775), (.82,.949,.115,.78),
        (1.37,.982,.12,.79), (1.70,.985,.14,.77), (1.99,.907,.168,.725),
        (2.16,.763,.205,.660), (2.195,.53,.26,.582),
    ), .48)
    for side in (-1, 1):
        for x in (-1.41, 1.51):
            bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=.428, depth=.78,
                                                location=(x, side*.97, .259), rotation=(pi/2, 0, 0))
            cut(shell, bpy.context.object)
    cut(shell, box("Boot aperture", "Clay", (-1.753,0,.907), (.566,1.294,.714), .047))

    # Place the rubber gasket across the lip and line the actual hollow space.
    box("Cargo floor", "rubber", (-1.75,0,.559), (.53,1.244,.045), .016)
    box("Boot front wall", "rubber", (-1.485,0,.688), (.04,1.22,.261), .015)
    box("Boot rear wall", "rubber", (-2.015,0,.678), (.044,1.22,.241), .017)
    for side in (-1, 1):
        box("Boot side lining", "rubber", (-1.75,side*.639,.69), (.545,.044,.257), .019)
        curve("Boot gasket", "slate", [(-2.01,side*.54,.787),(-1.966,side*.637,.816),
                                      (-1.565,side*.637,.836),(-1.50,side*.54,.85)], .012)

    coachwork("Glazing", "glass", (
        (-1.50,.50,.767,.827),(-1.36,.71,.764,.89),(-1.16,.764,.753,1.055),
        (-.89,.747,.746,1.283),(-.58,.717,.746,1.384),(-.26,.714,.745,1.411),
        (.17,.729,.743,1.38),(.39,.748,.731,1.279),(.66,.775,.717,1.056),
        (1.03,.74,.701,.821),(1.095,.59,.709,.76),
    ), .47)
    coachwork("Rounded roof", "Clay", (
        (-.94,.39,1.245,1.269),(-.78,.53,1.274,1.355),(-.59,.608,1.282,1.406),
        (-.27,.639,1.28,1.431),(.05,.636,1.258,1.415),(.26,.622,1.229,1.373),
        (.427,.589,1.211,1.308),(.47,.52,1.209,1.253),
    ), .52)

    box("Rear valance", "rubber", (-2.07,0,.286), (.23,1.53,.237), .108)
    box("Plate recess", "slate", (-2.207,0,.451), (.041,.49,.14), .019)
    box("Rear plate", "paving", (-2.233,0,.452), (.026,.369,.084), .011)
    box("Front intake", "rubber", (2.134,0,.397), (.166,1.16,.196), .072)
    for z in (.368,.423):
        box("Grille slat", "slate", (2.213,0,z), (.022,.81,.019), .008)
    for side in (-1, 1):
        curve("Roof pillar", "Clay", [(-.33,side*.59,1.386),(-.32,side*.68,1.27),
                                      (-.31,side*.715,1.069),(-.31,side*.725,.807)], .035)
        curve("Cantrail", "Clay", [(-1.40,side*.68,.837),(-1.09,side*.65,1.104),
                                   (-.71,side*.616,1.343),(-.21,side*.629,1.405),
                                   (.26,side*.636,1.345),(.64,side*.726,1.017),
                                   (.99,side*.717,.804)], .038)
        ellipsoid("Mirror stem", "rubber", (.447,side*.804,.819), (.087,.15,.043))
        ellipsoid("Side mirror", "Clay", (.446,side*.926,.859), (.129,.127,.066))
        ellipsoid("Mirror glass", "slate", (.341,side*.93,.858), (.026,.093,.041))
        box("Door pull", "slate", (-.613,side*.927,.677), (.195,.035,.038), .017)
        box("Sill", "slate", (.043,side*.842,.175), (1.92,.17,.082), .031)
        ellipsoid("Headlamp housing", "slate", (1.967,side*.688,.645), (.249,.125,.061),
                  (side*.12,.34,-side*.27))
        ellipsoid("Headlamp clay lens", "foam", (1.983,side*.694,.670), (.202,.084,.043),
                  (side*.12,.34,-side*.27))
        curve("Tail lamp recess", "slate", [(-2.153,side*.647,.573),(-2.189,side*.763,.593),
                                           (-2.18,side*.812,.662),(-2.131,side*.697,.731)], .056)
        curve("Tail lamp", "red", [(-2.199,side*.647,.573),(-2.229,side*.763,.593),
                                    (-2.222,side*.812,.662),(-2.174,side*.697,.731)], .035)
        box("Exhaust surround", "steel", (-2.184,side*.592,.289), (.08,.23,.102), .037)
        box("Exhaust pipe", "rubber", (-2.226,side*.592,.289), (.022,.164,.057), .021)
    for z in (.527,.553):
        curve("Tide badge", "foam", [(-2.215,-.077,z),(-2.221,-.026,z+.01),
                                     (-2.222,.025,z-.01),(-2.217,.077,z)], .007)
    export("SM_MareBody")


def wheel():
    # Rotate about Y. Tyre shoulder and concave hub remain readable when spinning.
    profile = ((-.124,.269),(-.136,.302),(-.134,.348),(-.109,.374),(-.067,.385),
               (.064,.385),(.108,.376),(.133,.351),(.138,.302),(.119,.269))
    rings = [[(r*cos(i*pi/24), -y, r*sin(i*pi/24)) for i in range(48)] for y,r in profile]
    ring_surface("Tyre", "rubber", rings, closed=True)
    ellipsoid("Wheel barrel", "slate", (0,0,0), (.28,.131,.28))
    profile = ((.105,.238),(.124,.24),(.147,.253),(.147,.270),(.12,.278),(.099,.267))
    rings = [[(r*cos(i*pi/24), -y, r*sin(i*pi/24)) for i in range(48)] for y,r in profile]
    ring_surface("Rim lip", "paving", rings, closed=True)
    for index in range(5):
        angle = index*2*pi/5
        box("Spoke", "paving", (.153*cos(angle),-.139,.153*sin(angle)), (.207,.038,.057), .015,
            (0,-angle,0))
    ellipsoid("Hub", "steel", (0,-.153,0), (.094,.029,.094))
    ellipsoid("Centre cap", "slate", (0,-.179,0), (.048,.017,.048))
    export("SM_MareWheel")


def lid():
    # Centre of the original 53 × 128 cm panel. Runtime rotates it around the forward edge.
    box("Decklid", "Clay", (0,0,.005), (.53,1.28,.052), .023)
    box("Inner liner", "rubber", (0,0,-.021), (.492,1.213,.037), .016)
    box("Release handle", "slate", (-.198,0,.031), (.052,.22,.022), .01)
    for side in (-1, 1):
        box("Hinge end", "steel", (.222,side*.466,-.021), (.077,.084,.041), .013)
    export("SM_MareLid")


def bag():
    # 32 × 68 × 46 cm case, centred on the bag's gameplay origin. Details stay close to the shell.
    box("Case shell", "bag", (0,0,.005), (.31,.68,.45), .067)
    box("Closure seam", "ochre", (.012,0,.005), (.015,.678,.447), .007)
    for side in (-1, 1):
        for z in (-.123,-.034,.055,.144):
            box("Moulded ribs", "bag", (side*.151,0,z), (.019,.501,.023), .009)
        for y in (-.225,.225):
            box("Case feet", "rubber", (side*.079,y,-.217), (.076,.092,.032), .013)
    for y in (-.176,.176):
        box("Latches", "slate", (.019,y,.224), (.062,.054,.024), .009)
    curve("Carry handle", "rubber", [(0,-.137,.227),(0,-.121,.279),(0,-.065,.283),
                                    (0,.065,.283),(0,.121,.279),(0,.137,.227)], .017)
    export("SM_MareBag")


OUT.mkdir(parents=True, exist_ok=True)
body()
wheel()
lid()
bag()
