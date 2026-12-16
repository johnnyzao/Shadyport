"""Run in a separate Unreal Editor process with -ExecutePythonScript."""
import os
import sys
import traceback
from pathlib import Path
import unreal as ue

sys.dont_write_bytecode=True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from baia import COLORS, STARTS, TARGETS, MAP
from foz import nucleo
from foz_mundo import montar
from barro import SKIP, REPLACE
from sounds import generate
from effects import build_effects
import drive_audio

assets = ue.EditorAssetLibrary
levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
marker = os.path.join(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir()), "Baia.ok")

def spawn(cls, x, y, z, pitch=0, yaw=0):
    return actors.spawn_actor_from_class(cls, ue.Vector(x*100,y*100,z*100),
                                        ue.Rotator(pitch=pitch, yaw=yaw, roll=0))

def material(name):
    folder = "/Game/Shadyport/Art/Palette"
    path = folder + "/M_" + name
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_" + name, folder, ue.Material, ue.MaterialFactoryNew())
    if name in ("floor", "road", "slate", "pane", "light", "mint", "steel", "cyan", "glass", "rubber"):
        mat.set_editor_property("used_with_instanced_static_meshes", True)
    edit = ue.MaterialEditingLibrary
    rgb = bytes.fromhex(COLORS[name])
    def tint(pin, intensity, y):
        node = edit.create_material_expression(mat, ue.MaterialExpressionConstant3Vector, -320, y)
        node.set_editor_property("constant", ue.LinearColor(*[intensity*(v/255)**2.2 for v in rgb], 1))
        if not edit.connect_material_property(node, "", pin):
            raise RuntimeError("Material connection " + name)
    tint(ue.MaterialProperty.MP_BASE_COLOR, 1, 0)
    tint(ue.MaterialProperty.MP_EMISSIVE_COLOR, 2.8 if name in ("light","cyan") else .23, 200)
    if name in ("steel","pane","floor","rubber"):
        for pin,value in ((ue.MaterialProperty.MP_ROUGHNESS, {"steel":.32,"pane":.12,"floor":.43,"rubber":.86}[name]),
                          (ue.MaterialProperty.MP_METALLIC, .7 if name=="steel" else .13)):
            node=edit.create_material_expression(mat,ue.MaterialExpressionConstant,-320,400+int(value*100))
            node.set_editor_property("r",value)
            edit.connect_material_property(node,"",pin)
    # Headless builds save the graph. The renderer compiles it on first use.
    if "-nullrhi" not in ue.SystemLibrary.get_command_line().lower():
        edit.recompile_material(mat)
    if not assets.save_loaded_asset(mat):
        raise RuntimeError(path)
    return mat

def import_audio():
    # Keep the source files with the assets so reimport is reproducible.
    directory = Path(__file__).resolve().parents[1] / "Assets/Partilhados/Audio"
    for path in generate(directory):
        task = ue.AssetImportTask()
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", True)
        task.set_editor_property("filename", str(path))
        task.set_editor_property("destination_path", "/Game/Shadyport/Audio")
        ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        if not assets.does_asset_exist("/Game/Shadyport/Audio/"+path.stem):
            raise RuntimeError("Audio import failed " + path.stem)

def dress(parts, tag):
    from barro import batches, PALETTE
    bucket=batches(parts)
    folder="/Game/Shadyport/Art/Barro"
    def clay(key):
        path=folder+"/M_"+key
        if assets.does_asset_exist(path):
            return assets.load_asset(path)
        m=ue.AssetToolsHelpers.get_asset_tools().create_asset(
            "M_"+key,folder,ue.Material,ue.MaterialFactoryNew())
        edit=ue.MaterialEditingLibrary
        rgb=[(v/255.)**2.2 for v in bytes.fromhex(PALETTE[key])]
        for i,(prop,gain) in enumerate(((ue.MaterialProperty.MP_BASE_COLOR,1),
                                        (ue.MaterialProperty.MP_EMISSIVE_COLOR,.32 if key!="cloud" else .85))):
            c=edit.create_material_expression(m,ue.MaterialExpressionConstant3Vector,-300,225*i)
            c.set_editor_property("constant",ue.LinearColor(*(v*gain for v in rgb),1))
            assert edit.connect_material_property(c,"",prop)
        for i,(prop,value) in enumerate(((ue.MaterialProperty.MP_ROUGHNESS,.85),(ue.MaterialProperty.MP_SPECULAR,.18))):
            c=edit.create_material_expression(m,ue.MaterialExpressionConstant,-320,460+i*110)
            c.set_editor_property("r",value)
            assert edit.connect_material_property(c,"",prop)
        if not assets.save_loaded_asset(m): raise RuntimeError(path)
        return m
    mats={k:clay(k) for k in PALETTE}
    for mat in mats.values():
        if not mat.get_editor_property("used_with_instanced_static_meshes"):
            mat.set_editor_property("used_with_instanced_static_meshes",True)
            if not assets.save_loaded_asset(mat): raise RuntimeError(mat.get_name())
    shapes={name:assets.load_asset(folder+"/SM_"+name) for name in ("Bevel","Soap","Lip","Reed","Pebble")}
    shapes["Box"]=assets.load_asset("/Engine/BasicShapes/Cube")
    for (shape,color,range_m),pieces in bucket.items():
        a=spawn(ue.ShadyportScenery,0,0,0)
        tag(a,"Barro "+shape+" "+color+" "+str(range_m))
        mesh=a.get_editor_property("pieces")
        mesh.set_static_mesh(shapes[shape])
        mesh.set_material(0,mats[color])
        if range_m:
            mesh.set_cull_distances(int(range_m*85),range_m*100)
        if not range_m or range_m<42:
            mesh.set_cast_shadow(False)
        transforms=[ue.Transform(location=ue.Vector(100*x,100*y,100*z),
            rotation=ue.Rotator(pitch=p,yaw=yaw,roll=r),scale=ue.Vector(w,d,h))
            for x,y,z,w,d,h,yaw,p,r in pieces]
        mesh.add_instances(transforms,False,False,False)
        if mesh.get_instance_count()!=len(pieces): raise RuntimeError("Missing "+color)
    ue.log("CLAY_BATCH groups=%d instances=%d"%(len(bucket),sum(map(len,bucket.values()))))
    return mats

def build():
    if '-sceneryonly' not in ue.SystemLibrary.get_command_line().lower():
        import_audio()
        build_effects()
        drive_audio.build()
    if assets.does_asset_exist(MAP):
        if not levels.load_level(MAP):
            raise RuntimeError("Cannot load Baia")
        previous = [a for a in actors.get_all_level_actors() if a.actor_has_tag("ShadyportGenerated")]
        if not previous:
            raise RuntimeError("Refusing to edit a map without generated actors")
        if not actors.destroy_actors(previous):
            raise RuntimeError("Failed to clear the generated city")
    elif not levels.new_level(MAP):
        raise RuntimeError("Cannot create Baia")
    def tag(a, name, extra=None):
        a.set_actor_label(name)
        a.set_editor_property("tags", ["ShadyportGenerated"] + ([extra] if extra else []))
    materials = {key: material(key) for key in COLORS}
    cube = assets.load_asset("/Engine/BasicShapes/Cube.Cube")
    if not cube:
        raise RuntimeError("Missing engine cube")
    parts=nucleo()
    # Foz provides the façades. Retain the workshop, ferry and service signage.
    clay=dress([p for p in parts if p.label!="Quarteirão"],tag)
    for item in parts:
        if item.label in SKIP:
            assert not item.solid
            continue
        a = spawn(ue.StaticMeshActor, item.x,item.y,item.z+item.dz/2,item.pitch)
        tag(a,item.label,{"pane":"Glass","glass":"Glass","timber":"Wood","steel":"Metal"}.get(item.color))
        mesh = a.static_mesh_component
        mesh.set_static_mesh(cube)
        key=REPLACE.get(item.label)
        if item.color=="foam" and item.label.startswith("Toldo"): key="ivory"
        mesh.set_material(0, clay[key] if key else materials[item.color])
        a.set_actor_scale3d(ue.Vector(item.dx,item.dy,item.dz))
        if not item.solid:
            a.set_actor_enable_collision(False)
    for i,(x,y,z,side) in enumerate(STARTS):
        a = spawn(ue.PlayerStart,x,y,z)
        tag(a,"Garagem " + str(i))
        a.set_editor_property("player_start_tag","Poente" if side<0 else "Nascente")
    for i,(x,y,z) in enumerate(TARGETS):
        tag(spawn(ue.TargetPoint,x,y,z),"Treino " + str(i),"Practice")
    tag(spawn(ue.TargetPoint,10,0,2.65),"Mala","CaseStart")
    tag(spawn(ue.TargetPoint,167,0,1),"Ferry","Ferry")
    def sign(label,x,y,z,size,yaw=180):
        a=spawn(ue.TextRenderActor,x,y,z,0,yaw)
        tag(a,"Sinal " + label)
        text=a.get_component_by_class(ue.TextRenderComponent)
        text.set_text(label)
        text.set_world_size(size*100)
        text.set_horizontal_alignment(ue.HorizTextAligment.EHTA_CENTER)
    sign("EXCHANGE",-17.3,0,5.59,1.08)
    sign("TIDE   MARKET",53.35,0,4.04,1.07)
    sign("FERRY",163.36,0,3.84,.85)
    for side in (-1,1):
        sign("<<   VAULT" if side>0 else "VAULT   >>",-88.73,115*side,3.91,1.35)
        sign("DOCK   AVENUE",-82,98.28*side,3.93,1.62,-90*side)
    def cidade(cls,label,x=0,y=0,z=0,pitch=0,yaw=0):
        obj=spawn(cls,x,y,z,pitch,yaw)
        tag(obj,label,"FozWorld")
        return obj
    world=ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode",ue.ShadyportGameMode.static_class())
    montar(cidade,jogavel=True)
    for side in (-1,1):
        for n,lane in enumerate((-4,0,4),1):
            a=spawn(ue.TextRenderActor,-121.26,side*115+lane,3.36,0,180)
            tag(a,"Pista " + str(n))
            text=a.get_component_by_class(ue.TextRenderComponent)
            text.set_text("0"+str(n))
            text.set_world_size(.73*100)
            text.set_horizontal_alignment(ue.HorizTextAligment.EHTA_CENTER)
        for lane in (-4,0,4):
            a=spawn(ue.PointLight,-123,side*115+lane,3)
            tag(a,"Iluminação da pista")
            lamp=a.get_component_by_class(ue.PointLightComponent)
            lamp.set_mobility(ue.ComponentMobility.MOVABLE)
            lamp.set_editor_property("intensity",32.)
            lamp.set_editor_property("attenuation_radius",490.)
            lamp.set_editor_property("cast_shadows",False)
        a=spawn(ue.PointLight,-132,side*115,4.7)
        tag(a,"Luz da oficina")
        lamp = a.get_component_by_class(ue.PointLightComponent)
        lamp.set_mobility(ue.ComponentMobility.MOVABLE)
        lamp.set_editor_property("intensity",70.0)
        lamp.set_editor_property("attenuation_radius",1900.0)
    actors.select_nothing()
    if not levels.save_current_level():
        raise RuntimeError("Could not save Baia")
    with open(marker, "w", encoding="utf-8") as file:
        file.write(MAP)

try:
    build()
except Exception:
    ue.log_error(traceback.format_exc())
    raise
