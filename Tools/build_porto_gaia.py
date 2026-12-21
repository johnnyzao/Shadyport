"""Monta Porto/Gaia, ou a Marina com -Cidade=Marina, a partir de Assets/Maps/<cidade>/plan.json.

Runs in a separate editor with -ExecutePythonScript. Rewrites the whole level.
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
from foz_world import block, illuminate
from foz_life import reach

CITY = "Marina" if "-cidade=marina" in ue.SystemLibrary.get_command_line().lower() else "PortoGaia"
MAP = "/Game/Shadyport/Maps/" + CITY
ART = f"/Game/Shadyport/Art/{CITY}/"
CLAY = "/Game/Shadyport/Art/Clay/"
CELL = 160  # metres per instance group, so the engine hides what is out of view
GROUND, ALLEY, STREET, SIDEWALK = 3.97, 4.0, 4.02, 4.14
PLAN = json.loads((ROOT / "Assets/Maps" / CITY / "plan.json").read_text(encoding="utf-8"))
COLORS = PLAN["cores"]

assets = ue.EditorAssetLibrary
levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
listings = ue.GeometryScript_PolygonList


def load(path):
    asset = assets.load_asset(path)
    if not asset:
        raise RuntimeError("Falta " + path)
    return asset


def spawn(cls, label, x=0, y=0, z=0, pitch=0, yaw=0, extra=()):
    a = actors.spawn_actor_from_class(cls, ue.Vector(x*100, y*100, z*100), ue.Rotator(pitch=pitch, yaw=yaw, roll=0))
    if not a:
        raise RuntimeError(label)
    a.set_actor_label(label)
    # FozWorld stops the game treating this scenery as the painted horizon of the old neighbourhood.
    a.set_editor_property("tags", ["ShadyportGenerated", "FozWorld", *extra])
    return a


# ------------------------------------------------------------------ continuous ground
def simple(points):
    return ue.GeometryScript_SimplePolygon.conv_array_of_vector2d_to_geometry_script_simple_polygon(
        [ue.Vector2D(x*100, y*100) for x, y in points])


def positivo(p):
    area = sum(a[0]*b[1]-b[0]*a[1] for a, b in zip(p, p[1:]+p[:1]))
    return p if area > 0 else p[::-1]


def union(polygons):
    return listings.polygons_union(listings.create_polygon_list_from_simple_polygons([simple(positivo(p)) for p in polygons]))


def band(points, width):
    """Retângulo por troço e um círculo em cada vértice."""
    r, exit = width/2, []
    for a, b in zip(points, points[1:]):
        c = dist(a, b)
        if c < .01:
            continue
        nx, ny = -(b[1]-a[1])/c*r, (b[0]-a[0])/c*r
        exit.append([(a[0]+nx, a[1]+ny), (a[0]-nx, a[1]-ny), (b[0]-nx, b[1]-ny), (b[0]+nx, b[1]+ny)])
    for x, y in points:
        exit.append([(x+r*cos(k*pi/12), y+r*sin(k*pi/12)) for k in range(24)])
    return exit


def triangle(buf, a, b, c, n):
    """O Unreal vê a face cujo -(b-a)x(c-a) aponta para quem olha."""
    u, v = [q-p for p, q in zip(a, b)], [q-p for p, q in zip(a, c)]
    k = (u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0])
    if -sum(p*q for p, q in zip(k, n)) < 0:
        b, c = c, b
    buf.extend((a, b, c))


def merge(mesh, vertices):
    if not vertices:
        return
    buf = ue.GeometryScriptSimpleMeshBuffers()
    buf.vertices = [ue.Vector(x*100, y*100, z*100) for x, y, z in vertices]
    buf.triangles = [ue.IntVector(i, i+1, i+2) for i in range(0, len(vertices), 3)]
    buf.uv0 = [ue.Vector2D(x/4, y/4) for x, y, _ in vertices]
    mesh.append_buffers_to_mesh(buf)


def save(name, mesh, color, solid_block):
    path = ART + "SM_" + name
    mesh.set_per_face_normals()
    if assets.does_asset_exist(path):
        surface = assets.load_asset(path)
        _, result = ue.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(
            mesh, surface, ue.GeometryScriptCopyMeshToAssetOptions(), ue.GeometryScriptMeshWriteLOD())
    else:
        opts = ue.GeometryScriptCreateNewStaticMeshAssetOptions()
        opts.enable_collision = False
        surface, result = ue.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh, path, opts)
    if not surface or result != ue.GeometryScriptOutcomePins.SUCCESS:
        raise RuntimeError("Failed " + path)
    surface.set_material(0, load(CLAY + "M_" + color))
    if solid_block:
        surface.get_editor_property("body_setup").set_editor_property(
            "collision_trace_flag", ue.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    if not assets.save_loaded_asset(surface, only_if_is_dirty=False):
        raise RuntimeError("Did not save " + path)
    a = spawn(ue.StaticMeshActor, name)
    a.static_mesh_component.set_static_mesh(surface)
    if solid_block:
        block(a, a.static_mesh_component)
    else:
        a.set_actor_enable_collision(False)
        a.static_mesh_component.set_cast_shadow(False)
    ue.log(f"PG_MALHA {name} triangulos={mesh.get_triangle_count()}")


def triangular(listing, top):
    """Malha da tampa, ou None se a triangulação encontrar arestas cruzadas."""
    mesh = ue.DynamicMesh()
    res = ue.GeometryScript_Primitives.append_polygon_list_triangulation(
        mesh, ue.GeometryScriptPrimitiveOptions(), ue.Transform(location=ue.Vector(0, 0, top*100)),
        listing, ue.GeometryScriptPolygonsTriangulationOptions())
    error = isinstance(res, tuple) and any(r is True for r in res)
    return None if error or mesh.get_triangle_count() < 2 else mesh


def skin(name, listing, top, color, base=None):
    """Tampa da lista de polígonos e, com base, o lancil à volta."""
    mesh = triangular(listing, top)
    if not mesh:
        # Nearly coincident edges at the crossings: closes and opens 3 cm and tries again.
        opts = ue.GeometryScriptPolygonOffsetOptions()
        opts.join_type = ue.GeometryScriptPolyOffsetJoinType.MITER
        for step in (listings.polygons_morphology_close, listings.polygons_morphology_open):
            res = step(listing, opts, 3)
            listing = next(r for r in (res if isinstance(res, tuple) else (res,)) if not isinstance(r, bool))
        mesh = triangular(listing, top)
        ue.log(f"PG_LIMPO {name} {bool(mesh)}")
    if not mesh:
        raise RuntimeError("Triangulation of " + name)
    if base is not None:
        sides = []
        for i in range(listings.get_polygon_count(listing)):
            holes = listings.get_polygon_hole_count(listing, i)
            holes = next(int(f) for f in (holes if isinstance(holes, tuple) else (holes,)) if not isinstance(f, bool))
            for h in range(-1, holes):
                res = listings.get_polygon_vertices(listing, i, h)
                vs = next(list(r) for r in (res if isinstance(res, tuple) else (res,)) if not isinstance(r, bool))
                vs = [(v.x/100, v.y/100) for v in vs]
                area = sum(a[0]*b[1]-b[0]*a[1] for a, b in zip(vs, vs[1:]+vs[:1]))
                # Outside the polygon: to the right of the positive direction, and the opposite in holes.
                k = 1 if (area > 0) == (h < 0) else -1
                for a, b in zip(vs, vs[1:]+vs[:1]):
                    n = ((b[1]-a[1])*k, -(b[0]-a[0])*k, 0)
                    p, q = (*a, top), (*b, top)
                    r, s = (*a, base), (*b, base)
                    triangle(sides, p, q, r, n)
                    triangle(sides, q, s, r, n)
        merge(mesh, sides)
    save(name, mesh, color, True)


def soil():
    terra = union([t["pontos"] for t in PLAN["terra"]])
    for t in PLAN["terra"]:
        skin("Chao_" + "".join(c for c in t["zona"] if c.isascii() and c.isalnum()),
                   union([t["pontos"]]), GROUND, t["cor"], -5)
    streets = union([p for r in PLAN["ruas"] for p in band(r["pontos"], r["largura"])])
    cuts = union([p for c in PLAN["cortes"] for p in band(c, 13.6)])
    wide = union([p for r in PLAN["ruas"] if r["passeio"] for p in band(r["pontos"], r["largura"]+2*r["passeio"])])
    sidewalks = listings.polygons_intersection(listings.polygons_difference(listings.polygons_difference(wide, streets), cuts), terra)
    skin("Ruas", streets, STREET, "shale", GROUND-.4)
    skin("Passeios", sidewalks, SIDEWALK, "pearl", GROUND-.1)
    skin("Becos", listings.polygons_difference(union([p for b in PLAN["becos"] for p in band(b, 3.2)]), wide), ALLEY, "sand")
    for name, color in (("Horizonte_longe", "far"), ("Horizonte_monte", "hill"), ("Horizonte_pinhal", "pine")):
        vs = PLAN["horizonte"][color]
        tri = [tuple(vs[k:k+3]) for k in range(0, len(vs), 3)]
        mesh = ue.DynamicMesh()
        merge(mesh, [p for k in range(0, len(tri), 3) for p in (*tri[k:k+3], *tri[k:k+3][::-1])])
        save(name, mesh, color, False)


# ------------------------------------------------------------------ volumes e fachadas
def transform(x, y, z, w, d, h, yaw, pitch=0, roll=0):
    return ue.Transform(location=ue.Vector(100*x, 100*y, 100*z),
                        rotation=ue.Rotator(pitch=pitch, yaw=yaw, roll=roll), scale=ue.Vector(w, d, h))


def group(name, mesh, material, trans, *, solid_block=False, reach_m=0, shadow=True, extra=()):
    a = spawn(ue.ShadyportScenery, name, extra=extra)
    c = a.get_editor_property("pieces")
    c.set_static_mesh(mesh)
    c.set_material(0, material)
    if solid_block:
        block(a, c)
    if reach_m:
        c.set_cull_distances(int(reach_m*85), int(reach_m*100))
    c.set_cast_shadow(shadow)
    c.add_instances(trans, False, False, False)
    if c.get_instance_count() != len(trans):
        raise RuntimeError(name)


def volumes():
    cube, cylinder, sphere = (load("/Engine/BasicShapes/" + n) for n in ("Cube", "Cylinder", "Sphere"))
    reed, pebble = load(CLAY + "SM_Reed"), load(CLAY + "SM_Pebble")
    mats = {c: load(CLAY + "M_" + c) for c in COLORS if assets.does_asset_exist(CLAY + "M_" + c)}
    groups, total, outside = defaultdict(list), 0, 0
    for shape, color, filled, x, y, z, w, d, h, yaw, pitch, roll, eti in PLAN["pecas"]:
        color = COLORS[color]
        if eti in ("vidro", "toldo", "porta") or eti == "via" and color != "ivory":
            outside += 1  # replaced by the facade modules and the continuous ground
            continue
        if eti == "via":
            z -= .19
        elif eti == "ponte":
            z -= .17
        elif eti == "Empena":
            z -= .28  # the gable steps stay inside the tile instead of piercing it
        small = not filled and max(w, d, h) < 4.5
        groups[shape, color, bool(filled), small, floor(x/CELL), floor(y/CELL)].append(
            transform(x, y, z, w, d, h, yaw, pitch, roll))
        total += 1
    for (shape, color, filled, small, i, j), trans in groups.items():
        large = max(max(t.scale3d.x, t.scale3d.y) for t in trans)
        mesh = cube if shape == 0 else (cylinder if filled or large > 14 else reed) if shape == 1 else pebble if large < 36 else sphere
        extra = {"bark": ["Wood"], "garage": ["Metal"], "ink": ["Metal"], "petrol": ["Metal"]}.get(color, [])
        group(f"{('Caixa', 'Cilindro', 'Copa')[shape]} {color} {'solido' if filled else 'miudo' if small else 'leve'} {i} {j}",
              mesh, mats[color], trans, solid_block=filled, reach_m=230 if small else 0, shadow=not small and color != "wave", extra=extra)
    if total+outside != len(PLAN["pecas"]):
        raise RuntimeError("Lost pieces")

    kits = defaultdict(list)
    for name, x, y, z, w, d, h, yaw in PLAN["kits"]+posts():
        kits[name, floor(x/CELL), floor(y/CELL)].append(transform(x, y, z, w, d, h, yaw))
    for (name, i, j), trans in kits.items():
        group(f"Foz {name} {i} {j}", load("/Game/Shadyport/Art/Foz/SM_Street_" + name), load("/Game/Shadyport/Art/Foz/M_Street"),
              trans, reach_m=reach(name), shadow=name in ("Rooftile", "Clay", "Stop"))
    group("Mar", cube, mats["wave"], [transform(0, 500, -2.7, 25000, 25000, 2, 0)], shadow=False)
    ue.log(f"PG_VOLUMES pecas={total} trocadas={outside} grupos={len(groups)} modulos={sum(map(len, kits.values()))} gruposModulos={len(kits)}")


def posts():
    """Candeeiro de 30 em 30 metros, alternando o lado, longe dos cruzamentos."""
    def apart(x, y, own):
        for r in PLAN["ruas"]:
            if r is own:
                continue
            for a, b in zip(r["pontos"], r["pontos"][1:]):
                dx, dy = b[0]-a[0], b[1]-a[1]
                t = max(0, min(1, ((x-a[0])*dx+(y-a[1])*dy)/(dx*dx+dy*dy or 1)))
                if hypot(x-a[0]-t*dx, y-a[1]-t*dy) < r["largura"]/2+r["passeio"]+1:
                    return False
        return True
    exit = []
    for r in PLAN["ruas"]:
        if not r["passeio"] or r["nome"] == "Estrada da ilha":
            continue
        rest, side = 12., 1
        for a, b in zip(r["pontos"], r["pontos"][1:]):
            c = dist(a, b)
            while rest < c:
                t = rest/c
                nx, ny = -(b[1]-a[1])/c*side, (b[0]-a[0])/c*side
                m = r["largura"]/2+.55
                x, y = a[0]+(b[0]-a[0])*t+nx*m, a[1]+(b[1]-a[1])*t+ny*m
                if apart(x, y, r):
                    exit.append(["Post", x, y, SIDEWALK, 1, 1, 1, degrees(atan2(-ny, -nx))-90])
                rest += 30
                side = -side
            rest -= c
    return exit


def markers():
    kinds = {"entrada": "PGEntrada", "caixa": "PGCaixa", "assalto": "PGAssalto", "balcao": "PGBalcao"}
    for p in PLAN["pontos"]:
        spawn(ue.TargetPoint, p["nome"], p["x"], p["y"], SIDEWALK, extra=[kinds[p["t"]]] + (["PGNovo"] if p["novo"] else []))
        if p["t"] == "entrada":
            spawn(ue.PlayerStart, "Início " + p["nome"], p["x"], p["y"], SIDEWALK+1.05)


def build():
    if assets.does_asset_exist(MAP):
        if not levels.load_level(MAP):
            raise RuntimeError("Did not open " + MAP)
        old = [a for a in actors.get_all_level_actors() if a.actor_has_tag("ShadyportGenerated")]
        if not old or not actors.destroy_actors(old):
            raise RuntimeError("Did not clear the generated map")
    elif not levels.new_level(MAP):
        raise RuntimeError("Did not create " + MAP)
    world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
    if not world.get_path_name().startswith(MAP):
        raise RuntimeError("Mapa errado: " + world.get_path_name())
    world.get_world_settings().set_editor_property("default_game_mode", ue.ShadyportGameMode.static_class())
    soil()
    volumes()
    markers()
    illuminate(lambda cls, label, x=0, y=0, z=0, pitch=0, yaw=0: spawn(cls, label, x, y, z, pitch, yaw))
    actors.select_nothing()
    if not levels.save_current_level():
        raise RuntimeError("Did not save the map")
    ue.log(f"PG_PRONTO atores={len(actors.get_all_level_actors())}")


try:
    build()
except Exception:
    ue.log_error("PG_FALHOU\n" + traceback.format_exc())
    raise
