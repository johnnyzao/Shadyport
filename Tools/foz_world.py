"""Light and collision shared by the city maps and the TestZone."""
import unreal as ue


def block(actor,mesh):
    actor.set_actor_enable_collision(True)
    mesh.set_collision_profile_name("BlockAll")
    mesh.set_collision_enabled(ue.CollisionEnabled.QUERY_AND_PHYSICS)
    if not actor.get_actor_enable_collision() or not mesh.is_query_collision_enabled():
        raise RuntimeError("Missing collision: "+actor.get_actor_label())


def illuminate(spawn):
    atm = spawn(ue.SkyAtmosphere, "Céu")
    atm.get_component_by_class(ue.SkyAtmosphereComponent).set_editor_property(
        "sky_luminance_factor", ue.LinearColor(1.48,2.43,3.8,1))
    for angle,yaw,intensity in ((-35,53,2.52),(-32,-145,.48)):
        sun = spawn(ue.DirectionalLight, "Luz", 0,0,70,angle,yaw)
        light = sun.get_component_by_class(ue.DirectionalLightComponent)
        light.set_mobility(ue.ComponentMobility.MOVABLE)
        light.set_editor_property("forward_shading_priority",int(yaw>0))
        light.set_editor_property("atmosphere_sun_light",yaw>0)
        light.set_editor_property("intensity",intensity)
        light.set_editor_property("light_source_angle",3)
        light.set_editor_property("cast_shadows",yaw>0)
        if yaw>0:
            light.set_editor_property("dynamic_shadow_distance_movable_light",160000)
            light.set_editor_property("dynamic_shadow_cascades",4)
    sky = spawn(ue.SkyLight, "Luz do céu", 0,0,55)
    fill = sky.get_component_by_class(ue.SkyLightComponent)
    fill.set_mobility(ue.ComponentMobility.MOVABLE)
    fill.set_editor_property("intensity",.67)
