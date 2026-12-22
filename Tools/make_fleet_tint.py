"""Make M_FleetTint: the flat car colours read from vertex colours. Run via the Unreal Python commandlet with -AllowCommandletRendering."""
import unreal as ue

FOLDER, NAME = "/Game/Shadyport/Art/Palette", "M_FleetTint"
lib, edit, prop = ue.EditorAssetLibrary, ue.MaterialEditingLibrary, ue.MaterialProperty
path = f"{FOLDER}/{NAME}"
if lib.does_asset_exist(path):
    mat = lib.load_asset(path)
    edit.delete_all_material_expressions(mat)
else:
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(NAME, FOLDER, ue.Material, ue.MaterialFactoryNew())
base = ue.load_asset("/Engine/BasicShapes/BasicShapeMaterial")
rough = edit.get_material_default_scalar_parameter_value(base, "Roughness")
# Mesh colours are stored as sRGB bytes, so undo the curve: ((c + 0.055) / 1.055) ^ 2.4
colour = edit.create_material_expression(mat, ue.MaterialExpressionVertexColor, -900, 0)
shift = edit.create_material_expression(mat, ue.MaterialExpressionAdd, -700, 0)
shift.set_editor_property("const_b", .055)
scale = edit.create_material_expression(mat, ue.MaterialExpressionDivide, -520, 0)
scale.set_editor_property("const_b", 1.055)
curve = edit.create_material_expression(mat, ue.MaterialExpressionPower, -340, 0)
curve.set_editor_property("const_exponent", 2.4)
gloss = edit.create_material_expression(mat, ue.MaterialExpressionConstant, -340, 200)
gloss.set_editor_property("r", rough)
assert edit.connect_material_expressions(colour, "", shift, "A")
assert edit.connect_material_expressions(shift, "", scale, "A")
assert edit.connect_material_expressions(scale, "", curve, "Base")
assert edit.connect_material_property(curve, "", prop.MP_BASE_COLOR)
assert edit.connect_material_property(gloss, "", prop.MP_ROUGHNESS)
edit.recompile_material(mat)
assert lib.save_loaded_asset(mat)
print("FLEET_TINT PASS roughness", rough)
