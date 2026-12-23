"""Makes the dressing of the TestZone rooms, Assets/Environments/TownInteriors/rooms.py, in Unreal.

Run after Tools/import_town_surfaces.py and import_town_buildings.py, in a separate editor with -ExecutePythonScript. Safe to
repeat. Each room ends with TOWN_BUILDING PASS and the run with TOWN_INTERIORS ready. Names after the script path make only those rooms.
"""
import sys
from pathlib import Path

import unreal as ue

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "Tools"), str(ROOT / "Assets/Environments/TownInteriors")]
import import_town_buildings as town  # noqa: E402
import rooms  # noqa: E402

town.PAINT.update(rooms.COLOURS)


def glow():
    """Lamps, screens and light rings: unlit, with the colour in the texture coordinates like M_Town_Paint."""
    path = f"{town.TARGET}/M_Town_Glow"
    if town.assets.does_asset_exist(path):
        return town.assets.load_asset(path)
    edit = town.edit
    mat = town.tools.create_asset("M_Town_Glow", town.TARGET, ue.Material, ue.MaterialFactoryNew())
    mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    node = edit.create_material_expression(mat, ue.MaterialExpressionCustom, -350, 0)
    inputs = []
    for label in ("A", "B"):
        pin = ue.CustomInput()
        pin.set_editor_property("input_name", label)
        inputs.append(pin)
    node.set_editor_property("inputs", inputs)
    node.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT3)
    node.set_editor_property("code", "return float3(A.x,A.y,B.x)*1.6;")
    for i, label in enumerate(("A", "B")):
        uv = edit.create_material_expression(mat, ue.MaterialExpressionTextureCoordinate, -700, i * 200)
        uv.set_editor_property("coordinate_index", i)
        assert edit.connect_material_expressions(uv, "", node, label), label
    assert edit.connect_material_property(node, "", ue.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.set_material_usage(mat, ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    edit.recompile_material(mat)
    assert town.assets.save_loaded_asset(mat, only_if_is_dirty=False)
    return mat


def main(names=(*rooms.TYPES, *rooms.PARTS)):
    painted = {"Paint": town.paint(), "Glow": glow()}
    for name in names:
        if name in rooms.ROWS:
            town.building(name, painted, rooms, "SM_Room_", [1., .12, .04], 5, .96)
            continue
        # The rooms are seen from inside: the first level lasts across the whole room and the street in front.
        # The rings and watches of the jewelry have facets under a millimetre, which weld away.
        town.building(name, painted, rooms, "SM_Room_", [1., .5, .2], .5, .96)
    ue.log(f"TOWN_INTERIORS ready: {len(names)}")


if __name__ == "__main__":
    main(sys.argv[1:] or (*rooms.TYPES, *rooms.PARTS))
