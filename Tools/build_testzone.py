"""Build the standalone admin level and import the shop photographs."""
import sys
from pathlib import Path
import unreal as ue
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).parent))
from foz_world import illuminate

levels=ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors=ue.get_editor_subsystem(ue.EditorActorSubsystem)
path="/Game/Shadyport/Maps/TestZone"
def spawn(cls,label,x=0,y=0,z=0,pitch=0,yaw=0):
    actor=actors.spawn_actor_from_class(cls,ue.Vector(x*100,y*100,z*100),ue.Rotator(pitch=pitch,yaw=yaw,roll=0))
    actor.set_actor_label(label)
    return actor

if not ue.EditorAssetLibrary.does_asset_exist(path):
    assert levels.new_level(path)
    world=ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode",ue.ShadyportGameMode.static_class())
    spawn(ue.PlayerStart,"Entrada",-51.2,360,1).set_editor_property("player_start_tag","Nascente")
    illuminate(spawn)
    assert levels.save_current_level()

source=Path(__file__).resolve().parents[1]/"Assets/Interface/TestZone"
destination="/Game/Shadyport/Art/Barro/HUD/TestZone"
icons=sorted(source.glob("T_*.png"))
tasks = []
for icon in icons:
    task = ue.AssetImportTask()
    for key, value in {
        'filename': str(icon),
        'destination_path': destination,
        'automated': True,
        'save': False,
        'replace_existing': True,
        'replace_existing_settings': True,
    }.items():
        task.set_editor_property(key, value)
    tasks.append(task)

ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for icon in icons:
    path = f'{destination}/{icon.stem}'
    texture = ue.EditorAssetLibrary.load_asset(path)
    assert isinstance(texture, ue.Texture2D), path
    texture.set_editor_property('compression_settings', ue.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('lod_group', ue.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('mip_gen_settings', ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property('never_stream', True)
    texture.set_editor_property('srgb', True)
    assert ue.EditorAssetLibrary.save_loaded_asset(texture, False), path
    ue.log(f'SHADYPORT_TESTZONE_ICON imported {path}')
