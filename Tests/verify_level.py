"""Validate the saved actors. Use -ExecutePythonScript=... for live Chaos traces."""
import sys
from pathlib import Path
import unreal as ue

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools"))
from baia import MAP, STARTS, TARGETS, COLORS
from barro import SKIP
from foz import nucleo, port
from foz_anel import retorno
sys.path.insert(0,str(Path(__file__).resolve().parent))
from foz_circuito import route, samples
from sounds import CUES


def check(condition, message):
    if not condition:
        raise RuntimeError(message)


def positions(actors):
    return sorted(tuple(round(coord / 100, 2) for coord in (p.x, p.y, p.z))
                  for p in (a.get_actor_location() for a in actors))


def verify():
    levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
    check(levels.load_level(MAP), "Failed to load Baia")
    all_actors = ue.get_editor_subsystem(ue.EditorActorSubsystem).get_all_level_actors()
    generated = [a for a in all_actors if a.actor_has_tag("ShadyportGenerated")]
    world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
    check(world.get_world_settings().get_editor_property("default_game_mode")==ue.ShadyportGameMode.static_class(),
          "O modo principal da cidade não está ativo")
    city = [a for a in generated if a.actor_has_tag("FozWorld")]
    meshes = [a for a in generated if isinstance(a, ue.StaticMeshActor) and a not in city]
    expected_count = sum(b.label not in SKIP for b in nucleo())
    check(len(meshes) == expected_count, f"Expected {expected_count} meshes, found {len(meshes)}")
    check(not any(a.get_actor_label()=="Muralha" and a.get_actor_location().y>0 for a in meshes),
          "Antiga muralha sul")
    check(sum(isinstance(a,ue.PointLight) for a in city)==115,"Candeeiros em falta")
    batches=[a for a in city if isinstance(a,ue.ShadyportScenery)]
    check(any(a.get_actor_enable_collision() for a in batches),"Missing city collision")
    check(all(a.get_editor_property("pieces").get_instance_count()>0 for a in batches),"Instâncias em falta")
    check(not any(a.actor_has_tag("ShadyportFozStudy") for a in all_actors),"Voo no nível de jogo")
    if "-run=pythonscript" in ue.SystemLibrary.get_command_line().lower():
        ue.log_warning("FOZ_PISO requer o editor com -ExecutePythonScript, sem -run=pythonscript")
    else:
        verify_floor(world)
    check(all(a.static_mesh_component.get_material(0) is not None for a in meshes),
          "A mesh has no material")
    starts = [a for a in generated if isinstance(a, ue.PlayerStart)]
    for side, name in ((-1, "Poente"), (1, "Nascente")):
        actual = positions(a for a in starts if str(a.get_editor_property("player_start_tag")) == name)
        expected = sorted((x, y, z) for x, y, z, team in STARTS if team == side)
        check(actual == expected, f"{name}: {actual} instead of {expected}")
    for tag, expected in (("Practice", sorted(TARGETS)), ("CaseStart", [(10, 0, 2.65)]),
                          ("Ferry", [(167, 0, 1)])):
        actual = positions(a for a in generated if a.actor_has_tag(tag))
        check(actual == expected, f"{tag}: {actual} instead of {expected}")
    for name in COLORS:
        check(ue.EditorAssetLibrary.load_asset("/Game/Shadyport/Art/Palette/M_" + name), name)
    for name in CUES:
        cue = ue.EditorAssetLibrary.load_asset("/Game/Shadyport/Audio/" + name)
        check(isinstance(cue, ue.SoundWave), name)
    for name in ("EngineLoop","Horn","Siren","CatchBag"):
        check(isinstance(ue.load_asset("/Game/Shadyport/Audio/"+name),ue.SoundWave),name)
    fleet = Path(__file__).resolve().parents[1] / "Content/Shadyport/Frota"
    for model in ("bica", "cais", "trovao", "vertice", "regente", "mare", "lambo", "vento", "faisca", "urus"):
        check((fleet / (model + ".fvc")).is_file(), model)
    for asset in ("Audio/MS_Pulse","Effects/NS_Ricochet"):
        check(ue.load_asset("/Game/Shadyport/"+asset),asset)
    ue.log(f"SHADYPORT_MAP PASS meshes={len(meshes)} starts={len(starts)} targets={len(TARGETS)} "
           f"materials={len(COLORS)} sounds={len(CUES)+4}")


def verify_floor(world):
    def floor(x, y, z):
        start = ue.Vector(100*x, 100*y, 100*z+145)
        def hits(offset):
            return ue.SystemLibrary.line_trace_single(
                world, start, ue.Vector(100*x, 100*y, 100*z+offset),
                ue.TraceTypeQuery.ECC_VISIBILITY, False, [], ue.DrawDebugTrace.NONE, False
            ) is not None
        # Bound the first blocking surface from both sides, in centimetres.
        check(hits(-24), f"Sem piso em {x:.2f} {y:.2f} {z:.2f}")
        check(not hits(24), f"Obstáculo em {x:.2f} {y:.2f} {z:.2f}")

    count = 0
    for _, points in route(retorno(port)):
        for section in samples(points, (-3, 0, 3)):
            for point in section:
                floor(*point)
                count += 1
    for y in range(185, 226):
        floor(-101, y, (y-185)/10)
    for x in range(144, 170):
        floor(x, 0, 0)
    floor(80, 495, 48)
    floor(-534, 637, 5.94)
    ue.log(f"FOZ_PISO PASS {count} amostras, saída sul, tabuleiro alto e ferry")


verify()
