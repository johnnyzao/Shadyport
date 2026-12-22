"""Brings the shared building surfaces of the TestZone town into Unreal and makes one material per use and colour.

Run in a separate editor with -ExecutePythonScript. Safe to repeat: it replaces what it made before.
The texture is laid on each flat face from world position, so stretched instances of one cube show it at real size.
"""
import sys
from pathlib import Path

import unreal as ue

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Tools"))
from clay import PALETTE  # noqa: E402

SOURCE = ROOT / "Assets/Environments/Shared/Town"
TARGET = "/Game/Shadyport/Art/Town"
# Use in ShadyportTestTown.cpp: surface, size in cm, colours of the city it is needed in. None keeps the texture's own.
WALLS = ("ivory", "pearl", "pink", "sky", "sand", "biscuit", "mint", "rose", "salmon", "oat", "blue", "azure", "garage", "shade")
KINDS = [("Wall", "Plaster", 300, WALLS), ("Wall", "Concrete", 300, ("cloud",)),
         # Stone, slabs and light plaster of the building models, see import_town_buildings.py
         ("Trim", "Plaster", 300, ("cloud",)), ("Stone", "Concrete", 300, ("granite", "garage", "sand")), ("Brick", "Brick", 200, ("shade",)),
         ("Roof", "RoofTile", 200, ("tile", "terracotta", "shade", "garage")),
         ("Asphalt", "Asphalt", 400, ("shale",)), ("Paving", "Paving", 200, ("biscuit",))]
COLOURS = {**PALETTE, "azure": PALETTE["azul"], "granite": "C6BDAE"}
OWN_COLOUR = {"Asphalt", "Paving"}
FRAME = """float3 N=normalize(Normal);
float2 Side=float2(-N.y,N.x);
float3 T=dot(Side,Side)<.0001 ? float3(1,0,0) : float3(normalize(Side),0);
float3 B=cross(N,T);
"""
edit, assets = ue.MaterialEditingLibrary, ue.EditorAssetLibrary


def textures(name):
    made = {}
    for kind in ("BaseColor", "Normal", "ORM"):
        task = ue.AssetImportTask()
        for key, value in dict(filename=str(SOURCE / f"T_Town_{name}_{kind}.png"), destination_path=TARGET, automated=True,
                               replace_existing=True, save=False).items():
            task.set_editor_property(key, value)
        ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        texture = ue.load_asset(f"{TARGET}/T_Town_{name}_{kind}")
        assert texture, (name, kind)
        texture.set_editor_property("srgb", kind == "BaseColor")
        texture.set_editor_property("compression_settings", {
            "BaseColor": ue.TextureCompressionSettings.TC_DEFAULT, "Normal": ue.TextureCompressionSettings.TC_NORMALMAP,
            "ORM": ue.TextureCompressionSettings.TC_MASKS}[kind])
        assets.save_loaded_asset(texture, only_if_is_dirty=False)
        made[kind] = texture
    return made


def master(first):
    path = f"{TARGET}/M_Town_Surface"
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset("M_Town_Surface", TARGET, ue.Material, ue.MaterialFactoryNew())
    node = lambda kind, x, y: edit.create_material_expression(mat, kind, x, y)

    def custom(code, inputs, output, x, y):
        expr = node(ue.MaterialExpressionCustom, x, y)
        pins = []
        for label, _, _ in inputs:
            pin = ue.CustomInput()
            pin.set_editor_property("input_name", label)
            pins.append(pin)
        expr.set_editor_property("inputs", pins)
        expr.set_editor_property("output_type", output)
        expr.set_editor_property("code", code)
        for label, source, pin in inputs:
            assert edit.connect_material_expressions(source, pin, expr, label), label
        return expr

    def scalar(name, value, y):
        expr = node(ue.MaterialExpressionScalarParameter, -1500, y)
        expr.set_editor_property("parameter_name", name)
        expr.set_editor_property("default_value", value)
        return expr

    place, normal = node(ue.MaterialExpressionWorldPosition, -1500, 0), node(ue.MaterialExpressionVertexNormalWS, -1500, 120)
    size, own = scalar("Size", 300, 240), scalar("OwnColour", 0, 360)
    tint = node(ue.MaterialExpressionVectorParameter, -1500, 480)
    tint.set_editor_property("parameter_name", "Tint")
    two, three = ue.CustomMaterialOutputType.CMOT_FLOAT2, ue.CustomMaterialOutputType.CMOT_FLOAT3
    uv = custom(FRAME + "return float2(dot(Position,T),-dot(Position,B))/Size;",
                [("Position", place, ""), ("Normal", normal, ""), ("Size", size, "")], two, -1150, 60)
    samples = {}
    for i, (kind, sampler) in enumerate((("BaseColor", ue.MaterialSamplerType.SAMPLERTYPE_COLOR),
                                         ("Normal", ue.MaterialSamplerType.SAMPLERTYPE_NORMAL),
                                         ("ORM", ue.MaterialSamplerType.SAMPLERTYPE_MASKS))):
        expr = node(ue.MaterialExpressionTextureSampleParameter2D, -800, i * 260)
        expr.set_editor_property("parameter_name", kind)
        expr.set_editor_property("texture", first[kind])
        expr.set_editor_property("sampler_type", sampler)
        assert edit.connect_material_expressions(uv, "", expr, "UVs")
        samples[kind] = expr
    prop = ue.MaterialProperty
    colour = custom("return OwnColour>.5 ? Detail : saturate(Tint*Detail*2);",
                    [("Detail", samples["BaseColor"], "RGB"), ("Tint", tint, ""), ("OwnColour", own, "")], three, -400, 0)
    bent = custom(FRAME + "return normalize(T*Detail.x-B*Detail.y+N*Detail.z);",
                  [("Detail", samples["Normal"], "RGB"), ("Normal", normal, "")], three, -400, 260)
    assert edit.connect_material_property(colour, "", prop.MP_BASE_COLOR)
    assert edit.connect_material_property(bent, "", prop.MP_NORMAL)
    assert edit.connect_material_property(samples["ORM"], "R", prop.MP_AMBIENT_OCCLUSION)
    assert edit.connect_material_property(samples["ORM"], "G", prop.MP_ROUGHNESS)
    mat.set_editor_property("tangent_space_normal", False)
    edit.set_material_usage(mat, ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    edit.recompile_material(mat)
    assert assets.save_loaded_asset(mat, only_if_is_dirty=False)
    return mat


def linear(name):
    code = COLOURS[name]
    part = [int(code[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return ue.LinearColor(*[c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4 for c in part], 1)


def main():
    maps = {surface: textures(surface) for surface in dict.fromkeys(k[1] for k in KINDS)}
    base, made = master(maps["Plaster"]), 0
    for use, surface, size, colours in KINDS:
        for colour in colours:
            name = f"MI_Town_{use}_{colour}"
            if assets.does_asset_exist(f"{TARGET}/{name}"):
                assets.delete_asset(f"{TARGET}/{name}")
            item = ue.AssetToolsHelpers.get_asset_tools().create_asset(
                name, TARGET, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
            edit.set_material_instance_parent(item, base)
            for kind, texture in maps[surface].items():
                edit.set_material_instance_texture_parameter_value(item, kind, texture)
            edit.set_material_instance_scalar_parameter_value(item, "Size", size)
            edit.set_material_instance_scalar_parameter_value(item, "OwnColour", float(surface in OWN_COLOUR))
            edit.set_material_instance_vector_parameter_value(item, "Tint", linear(colour))
            edit.update_material_instance(item)
            assert assets.save_loaded_asset(item, only_if_is_dirty=False), name
            made += 1
    ue.log(f"TOWN_SURFACES ready: {len(maps)} surfaces, {made} materials")


main()
