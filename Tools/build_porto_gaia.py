"""Monta Porto/Gaia, ou a Marina com -Cidade=Marina, a partir de Assets/Mapas/<cidade>/planta.json.

Corre num editor separado com -ExecutePythonScript. Reescreve o nível inteiro.
"""
import json
import sys
import traceback
from collections import defaultdict
from math import atan2, cos, degrees, dist, floor, hypot, pi, sin
from pathlib import Path

import unreal as ue

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Tools"))
from foz_mundo import bloquear, iluminar
from foz_vida import alcance

CIDADE = "Marina" if "-cidade=marina" in ue.SystemLibrary.get_command_line().lower() else "PortoGaia"
MAP = "/Game/Shadyport/Maps/" + CIDADE
ART = f"/Game/Shadyport/Art/{CIDADE}/"
BARRO = "/Game/Shadyport/Art/Barro/"
CELL = 160  # metros por grupo de instâncias, para o motor esconder o que fica fora da vista
CHAO, BECO, RUA, PASSEIO = 3.97, 4.0, 4.02, 4.14
PLANTA = json.loads((ROOT / "Assets/Mapas" / CIDADE / "planta.json").read_text(encoding="utf-8"))
CORES = PLANTA["cores"]

assets = ue.EditorAssetLibrary
levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
listas = ue.GeometryScript_PolygonList


def carregar(path):
    asset = assets.load_asset(path)
    if not asset:
        raise RuntimeError("Falta " + path)
    return asset


def spawn(cls, label, x=0, y=0, z=0, pitch=0, yaw=0, extra=()):
    a = actors.spawn_actor_from_class(cls, ue.Vector(x*100, y*100, z*100), ue.Rotator(pitch=pitch, yaw=yaw, roll=0))
    if not a:
        raise RuntimeError(label)
    a.set_actor_label(label)
    # FozWorld evita que o jogo trate este cenário como horizonte pintado do bairro antigo.
    a.set_editor_property("tags", ["ShadyportGenerated", "FozWorld", *extra])
    return a


# ------------------------------------------------------------------ chão contínuo
def simples(pontos):
    return ue.GeometryScript_SimplePolygon.conv_array_of_vector2d_to_geometry_script_simple_polygon(
        [ue.Vector2D(x*100, y*100) for x, y in pontos])


def positivo(p):
    area = sum(a[0]*b[1]-b[0]*a[1] for a, b in zip(p, p[1:]+p[:1]))
    return p if area > 0 else p[::-1]


def uniao(poligonos):
    return listas.polygons_union(listas.create_polygon_list_from_simple_polygons([simples(positivo(p)) for p in poligonos]))


def faixa(pontos, largura):
    """Retângulo por troço e um círculo em cada vértice."""
    r, saida = largura/2, []
    for a, b in zip(pontos, pontos[1:]):
        c = dist(a, b)
        if c < .01:
            continue
        nx, ny = -(b[1]-a[1])/c*r, (b[0]-a[0])/c*r
        saida.append([(a[0]+nx, a[1]+ny), (a[0]-nx, a[1]-ny), (b[0]-nx, b[1]-ny), (b[0]+nx, b[1]+ny)])
    for x, y in pontos:
        saida.append([(x+r*cos(k*pi/12), y+r*sin(k*pi/12)) for k in range(24)])
    return saida


def triangulo(buf, a, b, c, n):
    """O Unreal vê a face cujo -(b-a)x(c-a) aponta para quem olha."""
    u, v = [q-p for p, q in zip(a, b)], [q-p for p, q in zip(a, c)]
    k = (u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0])
    if -sum(p*q for p, q in zip(k, n)) < 0:
        b, c = c, b
    buf.extend((a, b, c))


def juntar(malha, vertices):
    if not vertices:
        return
    buf = ue.GeometryScriptSimpleMeshBuffers()
    buf.vertices = [ue.Vector(x*100, y*100, z*100) for x, y, z in vertices]
    buf.triangles = [ue.IntVector(i, i+1, i+2) for i in range(0, len(vertices), 3)]
    buf.uv0 = [ue.Vector2D(x/4, y/4) for x, y, _ in vertices]
    malha.append_buffers_to_mesh(buf)


def guardar(nome, malha, cor, solido):
    path = ART + "SM_" + nome
    malha.set_per_face_normals()
    if assets.does_asset_exist(path):
        surface = assets.load_asset(path)
        _, result = ue.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(
            malha, surface, ue.GeometryScriptCopyMeshToAssetOptions(), ue.GeometryScriptMeshWriteLOD())
    else:
        opts = ue.GeometryScriptCreateNewStaticMeshAssetOptions()
        opts.enable_collision = False
        surface, result = ue.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(malha, path, opts)
    if not surface or result != ue.GeometryScriptOutcomePins.SUCCESS:
        raise RuntimeError("Falhou " + path)
    surface.set_material(0, carregar(BARRO + "M_" + cor))
    if solido:
        surface.get_editor_property("body_setup").set_editor_property(
            "collision_trace_flag", ue.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    if not assets.save_loaded_asset(surface, only_if_is_dirty=False):
        raise RuntimeError("Não guardou " + path)
    a = spawn(ue.StaticMeshActor, nome)
    a.static_mesh_component.set_static_mesh(surface)
    if solido:
        bloquear(a, a.static_mesh_component)
    else:
        a.set_actor_enable_collision(False)
        a.static_mesh_component.set_cast_shadow(False)
    ue.log(f"PG_MALHA {nome} triangulos={malha.get_triangle_count()}")


def triangular(lista, topo):
    """Malha da tampa, ou None se a triangulação encontrar arestas cruzadas."""
    malha = ue.DynamicMesh()
    res = ue.GeometryScript_Primitives.append_polygon_list_triangulation(
        malha, ue.GeometryScriptPrimitiveOptions(), ue.Transform(location=ue.Vector(0, 0, topo*100)),
        lista, ue.GeometryScriptPolygonsTriangulationOptions())
    erro = isinstance(res, tuple) and any(r is True for r in res)
    return None if erro or malha.get_triangle_count() < 2 else malha


def superficie(nome, lista, topo, cor, base=None):
    """Tampa da lista de polígonos e, com base, o lancil à volta."""
    malha = triangular(lista, topo)
    if not malha:
        # Arestas quase coincidentes nos cruzamentos: fecha e abre 3 cm e volta a tentar.
        opts = ue.GeometryScriptPolygonOffsetOptions()
        opts.join_type = ue.GeometryScriptPolyOffsetJoinType.MITER
        for passo in (listas.polygons_morphology_close, listas.polygons_morphology_open):
            res = passo(lista, opts, 3)
            lista = next(r for r in (res if isinstance(res, tuple) else (res,)) if not isinstance(r, bool))
        malha = triangular(lista, topo)
        ue.log(f"PG_LIMPO {nome} {bool(malha)}")
    if not malha:
        raise RuntimeError("Triangulação de " + nome)
    if base is not None:
        lados = []
        for i in range(listas.get_polygon_count(lista)):
            furos = listas.get_polygon_hole_count(lista, i)
            furos = next(int(f) for f in (furos if isinstance(furos, tuple) else (furos,)) if not isinstance(f, bool))
            for h in range(-1, furos):
                res = listas.get_polygon_vertices(lista, i, h)
                vs = next(list(r) for r in (res if isinstance(res, tuple) else (res,)) if not isinstance(r, bool))
                vs = [(v.x/100, v.y/100) for v in vs]
                area = sum(a[0]*b[1]-b[0]*a[1] for a, b in zip(vs, vs[1:]+vs[:1]))
                # Para fora do polígono: à direita do sentido positivo, e ao contrário nos furos.
                k = 1 if (area > 0) == (h < 0) else -1
                for a, b in zip(vs, vs[1:]+vs[:1]):
                    n = ((b[1]-a[1])*k, -(b[0]-a[0])*k, 0)
                    p, q = (*a, topo), (*b, topo)
                    r, s = (*a, base), (*b, base)
                    triangulo(lados, p, q, r, n)
                    triangulo(lados, q, s, r, n)
        juntar(malha, lados)
    guardar(nome, malha, cor, True)


def solo():
    terra = uniao([t["pontos"] for t in PLANTA["terra"]])
    for t in PLANTA["terra"]:
        superficie("Chao_" + "".join(c for c in t["zona"] if c.isascii() and c.isalnum()),
                   uniao([t["pontos"]]), CHAO, t["cor"], -5)
    ruas = uniao([p for r in PLANTA["ruas"] for p in faixa(r["pontos"], r["largura"])])
    cortes = uniao([p for c in PLANTA["cortes"] for p in faixa(c, 13.6)])
    largo = uniao([p for r in PLANTA["ruas"] if r["passeio"] for p in faixa(r["pontos"], r["largura"]+2*r["passeio"])])
    passeios = listas.polygons_intersection(listas.polygons_difference(listas.polygons_difference(largo, ruas), cortes), terra)
    superficie("Ruas", ruas, RUA, "shale", CHAO-.4)
    superficie("Passeios", passeios, PASSEIO, "pearl", CHAO-.1)
    superficie("Becos", listas.polygons_difference(uniao([p for b in PLANTA["becos"] for p in faixa(b, 3.2)]), largo), BECO, "sand")
    for nome, cor in (("Horizonte_longe", "far"), ("Horizonte_monte", "hill"), ("Horizonte_pinhal", "pine")):
        vs = PLANTA["horizonte"][cor]
        tri = [tuple(vs[k:k+3]) for k in range(0, len(vs), 3)]
        malha = ue.DynamicMesh()
        juntar(malha, [p for k in range(0, len(tri), 3) for p in (*tri[k:k+3], *tri[k:k+3][::-1])])
        guardar(nome, malha, cor, False)


# ------------------------------------------------------------------ volumes e fachadas
def transformacao(x, y, z, w, d, h, yaw, pitch=0, roll=0):
    return ue.Transform(location=ue.Vector(100*x, 100*y, 100*z),
                        rotation=ue.Rotator(pitch=pitch, yaw=yaw, roll=roll), scale=ue.Vector(w, d, h))


def grupo(nome, malha, material, trans, *, solido=False, alcance_m=0, sombra=True, extra=()):
    a = spawn(ue.ShadyportScenery, nome, extra=extra)
    c = a.get_editor_property("pieces")
    c.set_static_mesh(malha)
    c.set_material(0, material)
    if solido:
        bloquear(a, c)
    if alcance_m:
        c.set_cull_distances(int(alcance_m*85), int(alcance_m*100))
    c.set_cast_shadow(sombra)
    c.add_instances(trans, False, False, False)
    if c.get_instance_count() != len(trans):
        raise RuntimeError(nome)


def volumes():
    cubo, cilindro, esfera = (carregar("/Engine/BasicShapes/" + n) for n in ("Cube", "Cylinder", "Sphere"))
    junco, seixo = carregar(BARRO + "SM_Reed"), carregar(BARRO + "SM_Pebble")
    mats = {c: carregar(BARRO + "M_" + c) for c in CORES if assets.does_asset_exist(BARRO + "M_" + c)}
    grupos, total, fora = defaultdict(list), 0, 0
    for forma, cor, solida, x, y, z, w, d, h, yaw, pitch, roll, eti in PLANTA["pecas"]:
        cor = CORES[cor]
        if eti in ("vidro", "toldo", "porta") or eti == "via" and cor != "ivory":
            fora += 1  # trocado pelos módulos de fachada e pelo chão contínuo
            continue
        if eti == "via":
            z -= .19
        elif eti == "ponte":
            z -= .17
        elif eti == "Empena":
            z -= .28  # os degraus da empena ficam dentro da telha em vez de a furar
        miudo = not solida and max(w, d, h) < 4.5
        grupos[forma, cor, bool(solida), miudo, floor(x/CELL), floor(y/CELL)].append(
            transformacao(x, y, z, w, d, h, yaw, pitch, roll))
        total += 1
    for (forma, cor, solida, miudo, i, j), trans in grupos.items():
        grande = max(max(t.scale3d.x, t.scale3d.y) for t in trans)
        malha = cubo if forma == 0 else (cilindro if solida or grande > 14 else junco) if forma == 1 else seixo if grande < 36 else esfera
        extra = {"bark": ["Wood"], "garage": ["Metal"], "ink": ["Metal"], "petrol": ["Metal"]}.get(cor, [])
        grupo(f"{('Caixa', 'Cilindro', 'Copa')[forma]} {cor} {'solido' if solida else 'miudo' if miudo else 'leve'} {i} {j}",
              malha, mats[cor], trans, solido=solida, alcance_m=230 if miudo else 0, sombra=not miudo and cor != "wave", extra=extra)
    if total+fora != len(PLANTA["pecas"]):
        raise RuntimeError("Peças perdidas")

    kits = defaultdict(list)
    for nome, x, y, z, w, d, h, yaw in PLANTA["kits"]+postes():
        kits[nome, floor(x/CELL), floor(y/CELL)].append(transformacao(x, y, z, w, d, h, yaw))
    for (nome, i, j), trans in kits.items():
        grupo(f"Foz {nome} {i} {j}", carregar("/Game/Shadyport/Art/Foz/SM_Rua_" + nome), carregar("/Game/Shadyport/Art/Foz/M_Rua"),
              trans, alcance_m=alcance(nome), sombra=nome in ("Telha", "Barro", "Paragem"))
    grupo("Mar", cubo, mats["wave"], [transformacao(0, 500, -2.7, 25000, 25000, 2, 0)], sombra=False)
    ue.log(f"PG_VOLUMES pecas={total} trocadas={fora} grupos={len(grupos)} modulos={sum(map(len, kits.values()))} gruposModulos={len(kits)}")


def postes():
    """Candeeiro de 30 em 30 metros, alternando o lado, longe dos cruzamentos."""
    def afastado(x, y, propria):
        for r in PLANTA["ruas"]:
            if r is propria:
                continue
            for a, b in zip(r["pontos"], r["pontos"][1:]):
                dx, dy = b[0]-a[0], b[1]-a[1]
                t = max(0, min(1, ((x-a[0])*dx+(y-a[1])*dy)/(dx*dx+dy*dy or 1)))
                if hypot(x-a[0]-t*dx, y-a[1]-t*dy) < r["largura"]/2+r["passeio"]+1:
                    return False
        return True
    saida = []
    for r in PLANTA["ruas"]:
        if not r["passeio"] or r["nome"] == "Estrada da ilha":
            continue
        resto, lado = 12., 1
        for a, b in zip(r["pontos"], r["pontos"][1:]):
            c = dist(a, b)
            while resto < c:
                t = resto/c
                nx, ny = -(b[1]-a[1])/c*lado, (b[0]-a[0])/c*lado
                m = r["largura"]/2+.55
                x, y = a[0]+(b[0]-a[0])*t+nx*m, a[1]+(b[1]-a[1])*t+ny*m
                if afastado(x, y, r):
                    saida.append(["Poste", x, y, PASSEIO, 1, 1, 1, degrees(atan2(-ny, -nx))-90])
                resto += 30
                lado = -lado
            resto -= c
    return saida


def marcadores():
    tipos = {"entrada": "PGEntrada", "caixa": "PGCaixa", "assalto": "PGAssalto", "balcao": "PGBalcao"}
    for p in PLANTA["pontos"]:
        spawn(ue.TargetPoint, p["nome"], p["x"], p["y"], PASSEIO, extra=[tipos[p["t"]]] + (["PGNovo"] if p["novo"] else []))
        if p["t"] == "entrada":
            spawn(ue.PlayerStart, "Início " + p["nome"], p["x"], p["y"], PASSEIO+1.05)


def construir():
    if assets.does_asset_exist(MAP):
        if not levels.load_level(MAP):
            raise RuntimeError("Não abriu " + MAP)
        antigos = [a for a in actors.get_all_level_actors() if a.actor_has_tag("ShadyportGenerated")]
        if not antigos or not actors.destroy_actors(antigos):
            raise RuntimeError("Não limpou o mapa gerado")
    elif not levels.new_level(MAP):
        raise RuntimeError("Não criou " + MAP)
    world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
    if not world.get_path_name().startswith(MAP):
        raise RuntimeError("Mapa errado: " + world.get_path_name())
    world.get_world_settings().set_editor_property("default_game_mode", ue.ShadyportGameMode.static_class())
    solo()
    volumes()
    marcadores()
    iluminar(lambda cls, label, x=0, y=0, z=0, pitch=0, yaw=0: spawn(cls, label, x, y, z, pitch, yaw))
    actors.select_nothing()
    if not levels.save_current_level():
        raise RuntimeError("Não guardou o mapa")
    ue.log(f"PG_PRONTO atores={len(actors.get_all_level_actors())}")


try:
    construir()
except Exception:
    ue.log_error("PG_FALHOU\n" + traceback.format_exc())
    raise
