"""Assemble the editable GLBs in three independent metric Blender scenes."""
from pathlib import Path
import bpy
import math
from mathutils import Vector

root=Path(__file__).resolve().parents[1] / "Assets"
model_folders = {
    "Garagem": root / "Veiculos/Modelos/Garagem",
    "Estaleiro": root / "Armas/Estaleiro/Modelos",
    "Guarda-roupa": root / "Vestuario/Modelos",
}
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
first=bpy.context.scene

def create_scene(number,folder,names,positions,width,angle,tilt):
    scene=first if number==1 else bpy.data.scenes.new(folder)
    scene.name=f"{number:02} · {folder}"
    bpy.context.window.scene=scene
    scene.unit_settings.system="METRIC"
    scene.render.resolution_x=1920
    scene.render.resolution_y=1080
    scene.render.resolution_percentage=100
    scene.render.engine="BLENDER_EEVEE_NEXT"
    scene.world=bpy.data.worlds.new(folder)
    scene.world.color=(.15,.20,.26)
    scene.view_settings.view_transform="AgX"
    scene.view_settings.exposure=.35
    for name,pos in zip(names,positions,strict=True):
        bpy.ops.object.select_all(action="DESELECT")
        bpy.ops.import_scene.gltf(filepath=str(model_folders[folder]/(name+".glb")))
        objects=list(bpy.context.selected_objects)
        assert objects and all(ob.type=="MESH" for ob in objects)
        group=bpy.data.collections.new(name)
        scene.collection.children.link(group)
        pivot=bpy.data.objects.new(name+" · conjunto",None)
        pivot.empty_display_size=width*.015
        group.objects.link(pivot)
        for obj in objects:
            for collection in list(obj.users_collection): collection.objects.unlink(obj)
            group.objects.link(obj)
            obj.parent=pivot
            for slot in obj.material_slots:
                mat=slot.material
                bs=mat.node_tree.nodes.get("Principled BSDF")
                if bs: mat.diffuse_color=bs.inputs["Base Color"].default_value
        pivot.location=pos
        pivot.rotation_euler.z=math.radians(angle)
    studio=bpy.data.collections.new("Estúdio · "+folder)
    scene.collection.children.link(studio)
    def link(kind,data,at,target):
        obj=bpy.data.objects.new(kind,data)
        studio.objects.link(obj)
        obj.location=at
        obj.rotation_euler=(Vector(target)-Vector(at)).to_track_quat("-Z","Y").to_euler()
        return obj
    target=Vector((0,0,(.88,.55,1.40)[number-1]))
    elevation=math.radians(tilt)
    cam=link("Vista geral",bpy.data.cameras.new(folder),target+Vector((0,-math.cos(elevation),math.sin(elevation)))*width*1.32,target)
    cam.data.type="ORTHO"
    cam.data.ortho_scale=width
    scene.camera=cam
    for i,coords in enumerate([(-.38,-.45,.65),(.44,-.23,.37),(.15,.55,.64)]):
        lamp=bpy.data.lights.new(folder+" luz",type="AREA")
        lamp.shape="DISK"
        lamp.size=width*.52
        lamp.energy=width**2*(10,6,9)[i]
        link("Luz",lamp,target+Vector(coords)*width,target)
    bpy.ops.mesh.primitive_cube_add(size=1,location=(0,0,-.061))
    floor=bpy.context.object
    floor.name="Base · "+folder
    floor.dimensions=(width*3,width*3,.1)
    mat=bpy.data.materials.new("Basalto")
    mat.diffuse_color=(.044,.067,.095,1)
    mat.use_nodes=True
    mat.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value=mat.diffuse_color
    floor.data.materials.append(mat)
    for coll in list(floor.users_collection): coll.objects.unlink(floor)
    studio.objects.link(floor)
    bpy.ops.object.select_all(action="DESELECT")

create_scene(1,"Garagem",["Faisca","Vertice","Linha-de-Agua","Alisio","Quebra-Mar","Cabra-Montez","Estiva"],
    [(-6,-3,0),(0,-3,0),(6,-3,0),(-9,3,0),(-3,3,0),(3,3,0),(9,3,0)],26,-37,30)
create_scene(2,"Estaleiro",["Vaga","Salina","Falesia","Duna","Brasa","Norte","Basalto"],
    [(-1.22,0,.23),(0,0,.23),(1.22,0,.23),(-1.48,0,.83),(-.58,0,.83),(.2,0,.83),(1.38,0,.83)],4.28,0,6)
create_scene(3,"Guarda-roupa",["Mare-Alta","Farol","Oficina"],
    [(-.93,0,0),(0,0,0),(.93,0,0)],3.08,110,7)
bpy.context.window.scene=first
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=="VIEW_3D":
            space=area.spaces.active
            space.overlay.show_overlays=False
            space.shading.type="SOLID"
            space.shading.color_type="MATERIAL"
            space.shading.show_cavity=True
            space.shading.show_shadows=True
            space.region_3d.view_perspective="CAMERA"
            space.region_3d.view_camera_zoom=8
            space.region_3d.view_distance=21
bpy.ops.wm.save_as_mainfile(filepath=str(root/"Partilhados/Shadyport.blend"),compress=True)
print("SHADYPORT_STUDIO",[(s.name,len(s.objects)) for s in bpy.data.scenes])

