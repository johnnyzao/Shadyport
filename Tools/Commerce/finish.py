"""Shared Maré finish for the existing weapon UVs. Never edit the original materials."""
import unreal as u

folder = "/Game/Shadyport/Equipamento/Armas"
name = "M_MareFinish"
assets = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
prop = u.MaterialProperty
if assets.does_asset_exist(folder + "/" + name):
    raise RuntimeError("The finish already exists")
mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())


def sample(key, sampler, y):
    tex = assets.load_asset(f"{folder}/Breaker/T_Breaker_{key}")
    node = edit.create_material_expression(mat, u.MaterialExpressionTextureSampleParameter2D, -800, y)
    node.set_editor_property("parameter_name", key)
    node.set_editor_property("texture", tex)
    node.set_editor_property("sampler_type", getattr(u.MaterialSamplerType, "SAMPLERTYPE_" + sampler))
    return node


color = sample("BaseColor", "COLOR", -400)
normal = sample("Normal", "NORMAL", 220)
rm = sample("RM", "MASKS", 500)
tint = edit.create_material_expression(mat, u.MaterialExpressionVectorParameter, -800, -70)
tint.set_editor_property("parameter_name", "Finish")
tint.set_editor_property("default_value", u.LinearColor(1, 1, 1, 1))
multiply = edit.create_material_expression(mat, u.MaterialExpressionMultiply, -350, -300)
assert edit.connect_material_expressions(color, "RGB", multiply, "A")
assert edit.connect_material_expressions(tint, "", multiply, "B")
assert edit.connect_material_property(multiply, "", prop.MP_BASE_COLOR)
assert edit.connect_material_property(normal, "RGB", prop.MP_NORMAL)
assert edit.connect_material_property(rm, "G", prop.MP_ROUGHNESS)
assert edit.connect_material_property(rm, "B", prop.MP_METALLIC)
assert assets.save_loaded_asset(mat, False)
u.log("MARE_FINISH_SAVED")
