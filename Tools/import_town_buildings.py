"""Makes the TestZone town buildings of Assets/Environments/TownBuildings/houses.py in Unreal, straight from the generator.

Run after Tools/import_town_surfaces.py, in a separate editor with -ExecutePythonScript. Safe to repeat. Each building ends
with TOWN_BUILDING PASS and the run with TOWN_BUILDINGS ready. -run=pythonscript does not work: the static mesh subsystem
would not exist.
"""
import sys
from pathlib import Path

import unreal as ue

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "Tools"), str(ROOT / "Assets/Environments/TownBuildings")]
from clay import PALETTE  # noqa: E402
import houses  # noqa: E402

TARGET = "/Game/Shadyport/Art/Town"
PAINT = {**PALETTE, "steel": "7F8A94", "glass": "35566E"}
# LOD0 up to about 40 m for a house, the last level from about 110 m.
SCREENS = [1., .4, .15]
edit, assets, tools = ue.MaterialEditingLibrary, ue.EditorAssetLibrary, ue.AssetToolsHelpers.get_asset_tools()
meshes = ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
assert meshes, "Use -ExecutePythonScript, so the static mesh subsystem exists"


def linear(name):
    part = [int(PAINT[name][i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return [c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4 for c in part]


def paint():
    """One material for frames, iron, glass and pipes. The colour and roughness of each face travel in its texture coordinates."""
    path = f"{TARGET}/M_Town_Paint"
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    mat = tools.create_asset("M_Town_Paint", TARGET, ue.Material, ue.MaterialFactoryNew())
    pins = []
    for i in range(2):
        node = edit.create_material_expression(mat, ue.MaterialExpressionTextureCoordinate, -700, i * 200)
        node.set_editor_property("coordinate_index", i)
        pins.append(node)

    def custom(code, output, y):
        node = edit.create_material_expression(mat, ue.MaterialExpressionCustom, -350, y)
        inputs = []
        for label in ("A", "B"):
            pin = ue.CustomInput()
            pin.set_editor_property("input_name", label)
            inputs.append(pin)
        node.set_editor_property("inputs", inputs)
        node.set_editor_property("output_type", output)
        node.set_editor_property("code", code)
        for label, source in zip(("A", "B"), pins):
            assert edit.connect_material_expressions(source, "", node, label), label
        return node

    kind, prop = ue.CustomMaterialOutputType, ue.MaterialProperty
    assert edit.connect_material_property(custom("return float3(A.x,A.y,B.x);", kind.CMOT_FLOAT3, 0), "", prop.MP_BASE_COLOR)
    assert edit.connect_material_property(custom("return B.y;", kind.CMOT_FLOAT1, 200), "", prop.MP_ROUGHNESS)
    # Only glass is this smooth
    assert edit.connect_material_property(custom("return B.y<.3 ? .35 : 0;", kind.CMOT_FLOAT1, 400), "", prop.MP_METALLIC)
    edit.set_material_usage(mat, ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    edit.recompile_material(mat)
    assert assets.save_loaded_asset(mat, only_if_is_dirty=False)
    return mat


# Glass is the smoothest: the material turns it slightly metallic
ROUGH = {"Glass": .18, "Gloss": .34}


def slot(material):
    """Painted parts share one slot. Trim is the light plaster; every other finish is a shared town surface."""
    kind, colour = material.split(":")
    if kind in ("Flat", "Glass", "Gloss"):
        return "Paint"
    if kind == "Glow":
        return "Glow"
    return "Trim_cloud" if material == "Wall:cloud" else f"{kind}_{colour}"


def geometry(level, slots, speck=100):
    mesh = ue.DynamicMesh()
    count = 0
    for index, name in enumerate(slots):
        points, normals, first, second = [], [], [], []
        for material, data in level.items():
            if slot(material) != name:
                continue
            kind, colour = material.split(":")
            r, g, b = linear(colour) if name in ("Paint", "Glow") else (0, 0, 0)
            rough = ROUGH.get(kind, .6)
            for i in range(0, len(data), 6):
                points.append(ue.Vector(*data[i:i + 3]))
                normals.append(ue.Vector(*data[i + 3:i + 6]))
                first.append(ue.Vector2D(r, g))
                second.append(ue.Vector2D(b, rough))
        if not points:
            # Every level keeps every slot, so the slots stay in the same order: a speck inside the walls.
            points = [ue.Vector(0, 0, speck), ue.Vector(.5, 0, speck), ue.Vector(0, .5, speck)]
            normals, first, second = [ue.Vector(0, 0, 1)] * 3, [ue.Vector2D(0, 0)] * 3, [ue.Vector2D(0, .6)] * 3
        buffers = ue.GeometryScriptSimpleMeshBuffers()
        buffers.vertices, buffers.normals, buffers.uv0, buffers.uv1 = points, normals, first, second
        # Unreal shows the face seen clockwise
        buffers.triangles = [ue.IntVector(i, i + 2, i + 1) for i in range(0, len(points), 3)]
        mesh.append_buffers_to_mesh(buffers, index)
        count += len(points) // 3
    assert mesh.get_triangle_count() == count, (mesh.get_triangle_count(), count)
    return mesh, count


def building(name, painted, source=houses, prefix="SM_Town_", screens=SCREENS, speck=100, keep=.98):
    """Shared with import_town_interiors.py. painted gives the material of the slots that are not a town surface."""
    levels, boxes, path = source.build(name), source.solids(name), f"{TARGET}/{prefix}{name}"
    slots = sorted({slot(material) for level in levels for material in level})
    finish = [painted[s] if s in painted else assets.load_asset(f"{TARGET}/MI_Town_{s}") for s in slots]
    assert all(finish), ("Run Tools/import_town_surfaces.py first", name, slots)
    made = [geometry(level, slots, speck) for level in levels]
    asset = assets.load_asset(path) if assets.does_asset_exist(path) else None
    done = ue.GeometryScriptOutcomePins.SUCCESS
    if not asset:
        options = ue.GeometryScriptCreateNewStaticMeshAssetOptions()
        options.enable_collision = False
        asset, result = ue.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(made[0][0], path, options)
        assert asset and result == done, path
    for i, (mesh, _) in enumerate(made):
        options, target = ue.GeometryScriptCopyMeshToAssetOptions(), ue.GeometryScriptMeshWriteLOD()
        options.replace_materials, options.new_materials, options.new_material_slot_names = True, finish, slots
        target.lod_index = i
        _, result = ue.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(mesh, asset, options, target)
        assert result == done, (path, i)
    assert meshes.set_lod_screen_sizes(asset, screens) and meshes.get_lod_count(asset) == 3
    shapes = []
    for x0, y0, z0, x1, y1, z1 in boxes:
        shape = ue.KBoxElem()
        for key, value in dict(center=ue.Vector((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2), x=x1 - x0, y=y1 - y0, z=z1 - z0).items():
            shape.set_editor_property(key, value)
        shapes.append(shape)
    body = asset.get_editor_property("body_setup")
    solid = body.get_editor_property("agg_geom")
    solid.set_editor_property("box_elems", shapes)
    solid.set_editor_property("convex_elems", [])
    body.set_editor_property("agg_geom", solid)
    assert assets.save_loaded_asset(asset, only_if_is_dirty=False), path
    got, want = [asset.get_num_triangles(i) for i in range(3)], [count for _, count in made]
    # Tiny bevels may weld away in the build, whole parts may not
    assert all(b * keep <= a <= b for a, b in zip(got, want)), (name, got, want)
    bounds = asset.get_bounding_box()
    corners = [[v for data in levels[0].values() for v in data[i::6]] for i in range(3)]
    for low, high, axis in zip(bounds.min.to_tuple(), bounds.max.to_tuple(), corners):
        assert abs(low - min(axis)) < .2 and abs(high - max(axis)) < .2, (name, bounds)
    ue.log(f"TOWN_BUILDING PASS {name} triangles={got} slots={len(slots)} boxes={len(shapes)}")


def main():
    painted = {"Paint": paint()}
    for name in houses.TYPES:
        building(name, painted)
    ue.log(f"TOWN_BUILDINGS ready: {len(houses.TYPES)}")


if __name__ == "__main__":
    main()
