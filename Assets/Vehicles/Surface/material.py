"""Import the finishes as one texture array and make M_CarSurface. Run with the Unreal Python commandlet and -AllowCommandletRendering."""
import sys
from pathlib import Path

import unreal as u

SRC = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "Assets/Vehicles/Surface/maps"
DIR = "/Game/Shadyport/Art/Vehicles"
lib, edit, prop = u.EditorAssetLibrary, u.MaterialEditingLibrary, u.MaterialProperty
tools = u.AssetToolsHelpers.get_asset_tools()
lib.make_directory(DIR)
slices = []
for png in sorted(SRC.glob("0*.png")):
    task = u.AssetImportTask()
    for k, v in dict(filename=str(png), destination_path=DIR + "/Source", destination_name="T_Car_" + png.stem[3:], automated=True, replace_existing=True, save=False).items():
        task.set_editor_property(k, v)
    tools.import_asset_tasks([task])
    t = lib.load_asset(f"{DIR}/Source/T_Car_{png.stem[3:]}")
    t.set_editor_property("srgb", False)
    t.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_BC7)
    slices.append(t)
assert len(slices) == 10
path = DIR + "/TA_CarSurface"
if lib.does_asset_exist(path):
    arr = lib.load_asset(path)
    arr.set_editor_property("source_textures", [])  # the same list again would keep the old pixels
else:
    arr = tools.create_asset("TA_CarSurface", DIR, u.Texture2DArray, u.Texture2DArrayFactory())
arr.set_editor_property("source_textures", slices)
arr.set_editor_property("srgb", False)
arr.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_BC7)
arr.set_editor_property("mip_gen_settings", u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
for axis in "xyz":
    try:
        arr.set_editor_property("address_" + axis, u.TextureAddress.TA_WRAP)
    except Exception as e:
        print("SURFACE address", axis, e)
assert lib.save_loaded_asset(arr, False)
print("SURFACE channels", [(c, arr.compute_texture_source_channel_min_max()) for c in ("all",)])

path = DIR + "/M_CarSurface"
if lib.does_asset_exist(path):
    mat = lib.load_asset(path)
    edit.delete_all_material_expressions(mat)
else:
    mat = tools.create_asset("M_CarSurface", DIR, u.Material, u.MaterialFactoryNew())


def node(kind, x, y, **values):
    e = edit.create_material_expression(mat, kind, x, y)
    for k, v in values.items():
        e.set_editor_property(k, v)
    return e


def custom(code, size, x, y, **inputs):
    pins = []
    for name in inputs:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    e = node(u.MaterialExpressionCustom, x, y, inputs=pins, code=code, output_type=getattr(u.CustomMaterialOutputType, "CMOT_FLOAT%d" % size))
    for name, (source, pin) in inputs.items():
        assert edit.connect_material_expressions(source, pin, e, name), name
    return e


vertex = node(u.MaterialExpressionVertexColor, -1300, 0)
uv = node(u.MaterialExpressionTextureCoordinate, -1300, 250)
place = custom("return float3(UV, floor(Finish*16.0+0.5));", 3, -1050, 250, UV=(uv, ""), Finish=(vertex, "A"))
tex = node(u.MaterialExpressionTextureSampleParameter2DArray, -800, 250, parameter_name="Surface", texture=arr, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
assert edit.connect_material_expressions(place, "", tex, "UVs") or edit.connect_material_expressions(place, "", tex, "Coordinates")
coat = node(u.MaterialExpressionVectorParameter, -800, 0, parameter_name="Coat", default_value=u.LinearColor(0, 0, 0, 0))
colour = custom("float3 c=lerp(pow((Colour+0.055)/1.055,2.4),Coat,Own); return c*Shade*2.0;", 3, -400, 0, Colour=(vertex, ""), Shade=(tex, "A"), Coat=(coat, ""), Own=(coat, "A"))
metal = custom("return abs(Finish*16.0-5.0)<0.5 ? 0.85 : 0.0;", 1, -400, 500, Finish=(vertex, "A"))
normal = custom("float2 n=T.rg*2.0-1.0; return float3(n,sqrt(saturate(1.0-dot(n,n))));", 3, -400, 700, T=(tex, "RGB"))
for e, pin, p in ((colour, "", "BASE_COLOR"), (tex, "B", "ROUGHNESS"), (metal, "", "METALLIC"), (normal, "", "NORMAL")):
    assert edit.connect_material_property(e, pin, getattr(prop, "MP_" + p)), p
edit.recompile_material(mat)
assert lib.save_loaded_asset(mat, False)
# Same colours as AShadyportCar::Coats. White is the paint of the vertex colours.
for name, rgb in dict(Black=(18, 18, 20), Grey=(104, 108, 114), Midnight=(15, 25, 56), Red=(176, 18, 24)).items():
    path = f"{DIR}/MI_Coat_{name}"
    own = lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(f"MI_Coat_{name}", DIR, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    edit.set_material_instance_parent(own, mat)
    linear = [c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4 for c in (v / 255 for v in rgb)]
    edit.set_material_instance_vector_parameter_value(own, "Coat", u.LinearColor(*linear, 1))
    edit.update_material_instance(own)
    assert lib.save_loaded_asset(own, False)
    print("COAT", name, edit.get_material_instance_vector_parameter_value(own, "Coat"))
s = edit.get_statistics(mat)
print("SURFACE PASS pixel", s.num_pixel_shader_instructions, "samples", s.num_pixel_texture_samples, "slices", len(slices), "KB", arr.blueprint_get_memory_size() / 1024 if hasattr(arr, "blueprint_get_memory_size") else "?")
