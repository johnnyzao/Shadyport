"""Create the local front end. Run once with the Unreal Python commandlet."""
import os
import unreal as ue

practice = os.environ.get("SHADYPORT_CREATE_RANGE") == "1"
path = "/Game/Shadyport/Maps/" + ("Treino" if practice else "Menu")
levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
if ue.EditorAssetLibrary.does_asset_exist(path) or not levels.new_level(path):
    raise RuntimeError("The gallery level already exists or could not be created")
world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property("default_game_mode", ue.ShadyportGalleryMode.static_class())


def spawn(cls, x, y, z, pitch=0, yaw=0):
    return actors.spawn_actor_from_class(cls, ue.Vector(x, y, z), ue.Rotator(pitch=pitch, yaw=yaw))


spawn(ue.PlayerStart, -800, 0, 130)
spawn(ue.SkyAtmosphere, 0, 0, 0)
for angle, yaw, intensity in ((-49, 32, 4.2), (-28, -142, 1.65)):
    sun = spawn(ue.DirectionalLight, 0, 0, 1800, angle, yaw)
    light = sun.get_component_by_class(ue.DirectionalLightComponent)
    light.set_mobility(ue.ComponentMobility.MOVABLE)
    light.set_editor_property("intensity", intensity)
    light.set_editor_property("forward_shading_priority", int(yaw > 0))
    light.set_editor_property("atmosphere_sun_light", yaw > 0)
    light.set_editor_property("cast_shadows", yaw > 0)
sky = spawn(ue.SkyLight, 0, 0, 1600)
sky.get_component_by_class(ue.SkyLightComponent).set_mobility(ue.ComponentMobility.MOVABLE)
actors.select_nothing()
if not levels.save_current_level():
    raise RuntimeError("Could not save gallery")
ue.log("SHADYPORT_GALLERY_MAP OK "+path)
