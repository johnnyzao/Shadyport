"""Import the drawn textures of one car and make its MI_Car_<car>. "materials" instead of a car makes M_CarBody and M_CarLens again.

Run it with Tools/Atelier/CarBody/import_atlas.ps1 <car>, one at a time. Sources: Assets/Vehicles/<Car>/Atlas, made by Tools/Atelier/CarBody/game_car.py.
"""
import os
from pathlib import Path

import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
DIR = "/Game/Shadyport/Art/Vehicles"
lib, edit, prop, S = u.EditorAssetLibrary, u.MaterialEditingLibrary, u.MaterialProperty, u.MaterialSamplerType
tools = u.AssetToolsHelpers.get_asset_tools()
C = u.TextureCompressionSettings
KINDS = dict(Base=(True, C.TC_BC7, S.SAMPLERTYPE_COLOR), Normal=(False, C.TC_NORMALMAP, S.SAMPLERTYPE_NORMAL), Mask=(False, C.TC_BC7, S.SAMPLERTYPE_LINEAR_COLOR))
lib.make_directory(DIR + "/Atlas")
cars = {}
wanted = os.environ["SHADYPORT_CAR"]
materials = wanted == "materials"
for folder in sorted((ROOT / "Assets/Vehicles").glob("*/Atlas")):
    car = folder.parent.name.lower()
    if not materials and car != wanted:
        continue
    cars[car] = {}
    for kind, (srgb, packed, _) in KINDS.items():
        name = f"T_{folder.parent.name}_{kind}"
        task = u.AssetImportTask()
        for k, v in dict(filename=str(folder / f"{name}.png"), destination_path=DIR + "/Atlas", destination_name=name, automated=True, replace_existing=True, save=False).items():
            task.set_editor_property(k, v)
        tools.import_asset_tasks([task])
        t = lib.load_asset(f"{DIR}/Atlas/{name}")
        t.set_editor_property("compression_settings", packed)
        t.set_editor_property("srgb", srgb)
        t.set_editor_property("lod_group", u.TextureGroup.TEXTUREGROUP_VEHICLE_NORMAL_MAP if kind == "Normal" else u.TextureGroup.TEXTUREGROUP_VEHICLE)
        if kind == "Normal":
            t.set_editor_property("flip_green_channel", False)  # drawn with green down already
        assert lib.save_loaded_asset(t, False)
        cars[car][kind] = t
assert cars, wanted


def material(name):
    path = f"{DIR}/{name}"
    if lib.does_asset_exist(path):
        m = lib.load_asset(path)
        edit.delete_all_material_expressions(m)
        return m
    return tools.create_asset(name, DIR, u.Material, u.MaterialFactoryNew())


def node(mat, kind, x, y, **values):
    e = edit.create_material_expression(mat, kind, x, y)
    for k, v in values.items():
        e.set_editor_property(k, v)
    return e


def custom(mat, code, size, x, y, **inputs):
    pins = []
    for name in inputs:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    e = node(mat, u.MaterialExpressionCustom, x, y, inputs=pins, code=code, output_type=getattr(u.CustomMaterialOutputType, "CMOT_FLOAT%d" % size))
    for name, (source, pin) in inputs.items():
        assert edit.connect_material_expressions(source, pin, e, name), name
    return e


def finish(mat, links):
    for e, pin, p in links:
        assert edit.connect_material_property(e, pin, getattr(prop, "MP_" + p)), p
    edit.recompile_material(mat)
    assert lib.save_loaded_asset(mat, False)
    s = edit.get_statistics(mat)
    print("BODY", mat.get_name(), "pixel", s.num_pixel_shader_instructions, "samples", s.num_pixel_texture_samples)


if materials:
    # Base: colour, with the paint in alpha. Mask: shade, roughness, metal, lacquer.
    # Per part, without a material of its own: numbers 0-3 the coat (alpha 0 keeps the drawn white), 4-7 the lamps front, tail, brake and reverse.
    body = material("M_CarBody")
    body.set_editor_property("shading_model", u.MaterialShadingModel.MSM_CLEAR_COAT)
    first = next(iter(cars.values()))
    tex = {k: node(body, u.MaterialExpressionTextureSampleParameter2D, -900, 300 * i, parameter_name=k, texture=first[k], sampler_type=KINDS[k][2]) for i, k in enumerate(KINDS)}
    coat = node(body, u.MaterialExpressionVectorParameter, -900, 950, parameter_name="Coat", default_value=u.LinearColor(0, 0, 0, 0), use_custom_primitive_data=True, primitive_data_index=0)
    lamps = node(body, u.MaterialExpressionVectorParameter, -900, 1200, parameter_name="Lamps", default_value=u.LinearColor(0, 0, 0, 0), use_custom_primitive_data=True, primitive_data_index=4)
    vertex = node(body, u.MaterialExpressionVertexColor, -900, 1450)
    power = node(body, u.MaterialExpressionScalarParameter, -900, 1650, parameter_name="LampPower", default_value=9.)
    colour = custom(body, "return lerp(Base,Coat*(0.7+0.3*Shade),Own*Paint);", 3, -400, 0, Base=(tex["Base"], "RGB"), Paint=(tex["Base"], "A"), Coat=(coat, ""), Own=(coat, "A"), Shade=(tex["Mask"], "R"))
    light = custom(body, "return Power*(Group.r*On.r*float3(1,0.93,0.82)+(Group.g*On.g*0.8+Group.b*On.b*1.3)*float3(1,0.015,0.01)+GroupA*OnA*float3(0.8,0.85,0.9)*0.6);", 3, -400, 1200,
                   Group=(vertex, ""), GroupA=(vertex, "A"), On=(lamps, ""), OnA=(lamps, "A"), Power=(power, ""))
    lacquer = node(body, u.MaterialExpressionConstant, -400, 700, r=.06)
    finish(body, ((colour, "", "BASE_COLOR"), (tex["Mask"], "G", "ROUGHNESS"), (tex["Mask"], "B", "METALLIC"), (tex["Normal"], "RGB", "NORMAL"), (light, "", "EMISSIVE_COLOR"),
                  (tex["Mask"], "A", "CUSTOM_DATA0"), (lacquer, "", "CUSTOM_DATA1")))

    # The cover of the lamps: almost clear, brighter at a grazing angle. Unlit, so it costs next to nothing.
    lens = material("M_CarLens")
    lens.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
    lens.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    edge = node(lens, u.MaterialExpressionFresnel, -700, 200, exponent=4., base_reflect_fraction=.04)
    sky = custom(lens, "return float3(0.42,0.50,0.60)*(0.25+Edge);", 3, -400, 0, Edge=(edge, ""))
    seen = custom(lens, "return 0.05+0.5*Edge;", 1, -400, 200, Edge=(edge, ""))
    finish(lens, ((sky, "", "EMISSIVE_COLOR"), (seen, "", "OPACITY")))
else:
    body = lib.load_asset(DIR + "/M_CarBody")
    assert body

for car, maps in cars.items():
    path = f"{DIR}/MI_Car_{car}"
    own = lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(f"MI_Car_{car}", DIR, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    edit.set_material_instance_parent(own, body)
    for kind, t in maps.items():
        edit.set_material_instance_texture_parameter_value(own, kind, t)
        assert edit.get_material_instance_texture_parameter_value(own, kind) == t, kind
    edit.update_material_instance(own)
    assert lib.save_loaded_asset(own, False)
    print("BODY car", car, [(k, t.blueprint_get_size_x(), t.get_editor_property("srgb")) for k, t in maps.items()])
print("BODY PASS", len(cars))
