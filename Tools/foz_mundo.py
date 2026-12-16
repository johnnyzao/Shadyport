"""Cenário comum da Foz. A cidade usa os modelos guardados pela revisão de arte."""
import unreal as ue
from foz import build, port
from foz_arribas import relief
from foz_anel import ilha
from foz_aldeia import agua,leito
from foz_agua import cascata
from foz_superficie import superficie
from foz_vida import Ambiente,alcance
from foz_materiais import construir


def bloquear(actor,mesh):
    actor.set_actor_enable_collision(True)
    mesh.set_collision_profile_name("BlockAll")
    mesh.set_collision_enabled(ue.CollisionEnabled.QUERY_AND_PHYSICS)
    if not actor.get_actor_enable_collision() or not mesh.is_query_collision_enabled():
        raise RuntimeError("Missing collision: "+actor.get_actor_label())


def montar(spawn, *, jogavel):
    assets=ue.EditorAssetLibrary
    ambiente=Ambiente()
    groups=build(ambiente,jogavel=jogavel)

    def headland(color, positions, uvs=None, shader=None):
        # A malha física tem dados próprios. O voo pode manter o cenário aberto.
        if jogavel and shader:
            surface=assets.load_asset("/Game/Shadyport/Art/Foz/SM_Arriba_"+color)
        else:
            surface=superficie(color,positions,uvs,shader,"SM_Solo_" if jogavel else "SM_Arriba_")
        if not surface:
            raise RuntimeError("Missing surface "+color)
        if jogavel and not shader:
            body=surface.get_editor_property("body_setup")
            body.set_editor_property("collision_trace_flag",ue.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            if not assets.save_loaded_asset(surface,only_if_is_dirty=False):
                raise RuntimeError(color)
            obj=spawn(ue.StaticMeshActor,"Arriba "+color)
            obj.static_mesh_component.set_static_mesh(surface)
            bloquear(obj,obj.static_mesh_component)
            return
        component = spawn(ue.ShadyportScenery,"Arriba "+color).get_editor_property("pieces")
        component.set_static_mesh(surface)
        if shader:
            component.set_cast_shadow(False)
            component.set_material(0,shader)
        component.add_instance(ue.Transform())


    island = ilha()
    island["terracotta"].extend(leito())
    for color, faces in relief().items():
        positions = [(*port(x,y),z) for face in faces for x,y,z in face]
        positions.extend(v for face in island[color] for v in face)
        headland(color, positions)

    positions,uvs=zip(*(corner for face in agua() for corner in face))
    headland("Ribeiro",positions,uvs,assets.load_asset("/Game/Shadyport/Art/Foz/M_Queda") if jogavel else cascata(ue))

    def lotes():
        for key,pecas in groups.items():
            shape,color=key[:2]
            solid=jogavel and key[2]
            if shape=="Sphere":
                for pequena in (True,False):
                    parte=[p for p in pecas if (max(p[3:6])<36)==pequena]
                    if parte:
                        yield (shape,color,solid),parte
            else:
                yield (shape,color,solid),pecas


    for (shape, color, solid), pieces in lotes():
        obj = spawn(ue.ShadyportScenery, shape+" "+color)
        mesh = obj.get_editor_property("pieces")
        # A floresta usa a esfera de 168 triângulos do Barro. Preservam-se o
        # relevo de fundo, os cilindros largos dos cais e as suas silhuetas originais.
        if shape=="Sphere" and max(max(p[3:6]) for p in pieces)<36:
            model=assets.load_asset("/Game/Shadyport/Art/Barro/SM_Pebble")
        elif shape=="Cylinder" and max(max(p[3:5]) for p in pieces)<14:
            model=assets.load_asset("/Game/Shadyport/Art/Barro/SM_Reed")
        else:
            model = assets.load_asset("/Engine/BasicShapes/"+("Cube" if shape == "Box" else shape))
        mat = assets.load_asset("/Game/Shadyport/Art/Barro/M_"+color)
        if not model or not mat:
            raise RuntimeError((shape, color))
        mesh.set_static_mesh(model)
        mesh.set_material(0,mat)
        if solid:
            bloquear(obj,mesh)
        if color == "wave" or shape=="Sphere" and color=="cloud":
            mesh.set_cast_shadow(False)
        mesh.add_instances([ue.Transform(location=ue.Vector(100*x,100*y,100*z),
            rotation=ue.Rotator(pitch=p,yaw=yaw,roll=r),scale=ue.Vector(w,d,h))
            for x,y,z,w,d,h,yaw,p,r in pieces], False,False,False)
        if mesh.get_instance_count() != len(pieces):
            raise RuntimeError(color)

    if jogavel:
        folder="/Game/Shadyport/Art/Foz/"
        kits={k:(assets.load_asset(folder+"SM_Rua_"+k),
                 assets.load_asset(folder+("M_Fumo" if k=="Fumo" else "M_Rua")))
              for k in ambiente.modelos}
        if not all(all(v) for v in kits.values()):
            raise RuntimeError("Missing Foz resources. Run Tools/Foz.ps1 -Build")
    else:
        kits=construir(ue,superficie)
    for nome,items in ambiente.modelos.items():
        model,mat=kits[nome]
        obj=spawn(ue.ShadyportScenery,"Foz "+nome)
        comp=obj.get_editor_property("pieces")
        comp.set_static_mesh(model)
        comp.set_material(0,mat)
        if nome not in ("Telha","Barro","Paragem"):
            comp.set_cast_shadow(False)
        limite=alcance(nome)
        if limite:
            comp.set_cull_distances(85*limite,100*limite)
        comp.add_instances([ue.Transform(location=ue.Vector(100*x,100*y,100*z),
            rotation=ue.Rotator(yaw=a),scale=ue.Vector(w,d,h))
            for x,y,z,w,d,h,a,_,_ in items],False,False,False)
        assert comp.get_instance_count()==len(items)

    for x,y,z,frio in ambiente.luzes:
        lamp=spawn(ue.PointLight,"Foz candeeiro",x,y,z)
        l=lamp.get_component_by_class(ue.PointLightComponent)
        l.set_mobility(ue.ComponentMobility.MOVABLE)
        l.set_cast_shadows(False)
        l.set_editor_property("use_inverse_squared_falloff",False)
        l.set_editor_property("light_falloff_exponent",2.5)
        l.set_editor_property("max_draw_distance",7800.)
        l.set_editor_property("max_distance_fade_range",2400.)
        l.set_attenuation_radius(1100.)
        l.set_light_color(ue.LinearColor(.57,.84,1.,1.) if frio else ue.LinearColor(1.,.51,.18,1.))
        l.set_intensity(3.1 if frio else 4.8)
    ue.log("SHADYPORT_RUA modelos=%d instancias=%d luzes=%d" % (len(ambiente.modelos),
        sum(map(len,ambiente.modelos.values())),len(ambiente.luzes)))
    if not jogavel:
        spawn(ue.PlayerStart, "Voo livre", -89, 408, 9.3, 5, -31)
    iluminar(spawn)
    ue.log("FOZ_MUNDO jogavel=%s groups=%d instances=%d" % (jogavel,sum(1 for _ in lotes()),sum(map(len,groups.values()))))


def iluminar(spawn):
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
