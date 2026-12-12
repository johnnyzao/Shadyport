"""Writes Maps/Foz and the study’s terrain surfaces. Run with the project's Unreal Python commandlet."""
from pathlib import Path
import sys
import unreal as ue

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).parent))
from foz import MAP
from foz_mundo import montar

assets = ue.EditorAssetLibrary
levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
marker = "FugaFozStudy"
if assets.does_asset_exist(MAP):
    if not levels.load_level(MAP):
        raise RuntimeError(MAP)
    old = [a for a in actors.get_all_level_actors() if a.actor_has_tag(marker)]
    if not old or not actors.destroy_actors(old):
        raise RuntimeError("Missing or locked Foz actors")
elif not levels.new_level(MAP):
    raise RuntimeError(MAP)
world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property("default_game_mode", ue.GameModeBase.static_class())


def spawn(cls, label, x=0, y=0, z=0, pitch=0, yaw=0):
    a = actors.spawn_actor_from_class(cls, ue.Vector(x*100,y*100,z*100),
                                     ue.Rotator(pitch=pitch,yaw=yaw))
    a.set_actor_label(label)
    a.set_editor_property("tags", [marker])
    return a


montar(spawn,jogavel=False)
actors.select_nothing()
if not levels.save_current_level():
    raise RuntimeError("Foz not saved")
ue.log("FUGA_FOZ OK")
