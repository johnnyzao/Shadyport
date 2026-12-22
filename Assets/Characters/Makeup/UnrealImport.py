"""Build and check private /FitLab paint assets from UnrealPrepare.py's output.

Set SHADYPORT_PAINT_SOURCE to the prepared PNG directory. Run in a private FitLab
staging mount. Use -RavenPaintVerify in a separate commandlet to reload and check
the saved packages. Add -RavenPaintCompile with commandlet rendering to compile
the saved material. This script never replaces an existing package.
"""

import os
from pathlib import Path
import sys

import unreal as u

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from UnrealPrepare import STYLES, TEXTURE_SIZE


MOUNT = "/FitLab"
SOURCE = f"{MOUNT}/M_RavenFaceLayers"
TARGET = f"{MOUNT}/M_RavenFacePaint"
LIB = u.EditorAssetLibrary
EDIT = u.MaterialEditingLibrary
MP = u.MaterialProperty


def properties(obj, **values):
    for name, value in values.items():
        obj.set_editor_property(name, value)
    return obj


def load(path):
    asset = LIB.load_asset(path)
    assert asset, path
    return asset


def save(asset):
    assert LIB.save_loaded_asset(asset, False), asset.get_path_name()


def import_masks(folder, paths):
    tasks = []
    for path in paths:
        file = folder / f"{path.rsplit('/', 1)[1]}.png"
        assert file.is_file(), file
        tasks.append(properties(u.AssetImportTask(), filename=str(file),
                                destination_path=MOUNT, automated=True,
                                replace_existing=False, save=False))
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    textures = {}
    for path, task in zip(paths, tasks):
        assert len(task.imported_object_paths) == 1, path
        texture = properties(load(path), srgb=False,
                             compression_settings=u.TextureCompressionSettings.TC_BC7,
                             lod_group=u.TextureGroup.TEXTUREGROUP_CHARACTER,
                             address_x=u.TextureAddress.TA_CLAMP,
                             address_y=u.TextureAddress.TA_CLAMP)
        textures[path] = texture
    return textures


def build_material(source, empty_mask):
    mat = LIB.duplicate_loaded_asset(source, TARGET)
    assert mat, TARGET

    def node(kind, x, y, **values):
        return properties(EDIT.create_material_expression(mat, kind, x, y), **values)

    def wire(source_pin, expression, target_pin):
        assert EDIT.connect_material_expressions(*source_pin, expression, target_pin), target_pin

    def custom(code, inputs, y, output_type):
        pins = [properties(u.CustomInput(), input_name=key) for key in inputs]
        expression = node(u.MaterialExpressionCustom, 700, y, code=code,
                          inputs=pins, output_type=output_type)
        for key, source_pin in inputs.items():
            wire(source_pin, expression, key)
        return expression

    def current(prop):
        expression = EDIT.get_material_property_input_node(mat, prop)
        assert expression, str(prop)
        return expression, EDIT.get_material_property_input_node_output_name(mat, prop)

    def replace(prop, code, inputs, y, scalar=False):
        result = custom(code, dict(Original=current(prop), **inputs), y,
                        u.CustomMaterialOutputType.CMOT_FLOAT1 if scalar
                        else u.CustomMaterialOutputType.CMOT_FLOAT3)
        assert EDIT.connect_material_property(result, "", prop), str(prop)

    uv = node(u.MaterialExpressionTextureCoordinate, -140, -980)
    face_uv = custom(
        "return (UV * float2(8192., 4096.) - float2(1024., 1152.)) / float2(4096., 2048.);",
        {"UV": (uv, "")}, -980, u.CustomMaterialOutputType.CMOT_FLOAT2)
    mask = node(u.MaterialExpressionTextureSampleParameter2D, 990, -980,
                parameter_name="PaintMask", texture=empty_mask,
                sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR,
                group="Makeup")
    wire((face_uv, ""), mask, "UVs")
    coverage = custom(
        "return Mask * step(0., min(UV.x, UV.y)) * step(UV.x, .625) * step(UV.y, 1.);",
        {"Mask": (mask, "RGB"), "UV": (face_uv, "")}, -650,
        u.CustomMaterialOutputType.CMOT_FLOAT3)
    shadow = node(u.MaterialExpressionVectorParameter, 80, -400,
                  parameter_name="ShadowTint", default_value=u.LinearColor(1, 1, 1, 1),
                  group="Makeup")
    lips = node(u.MaterialExpressionVectorParameter, 80, -220,
                parameter_name="LipTint", default_value=u.LinearColor(1, 1, 1, 1),
                group="Makeup")
    shadow_value = node(u.MaterialExpressionScalarParameter, 80, -40,
                        parameter_name="ShadowValue", default_value=33 / 255,
                        group="Makeup")
    replace(MP.MP_BASE_COLOR, """
// Use the study's skin-dependent pigment density after the independent skin layer.
float reflectance = max(0., Original.r);
float displayRed = reflectance <= .0031308 ? 12.92 * reflectance
                                           : 1.055 * pow(reflectance, 1. / 2.4) - .055;
float density = .48 + saturate(displayRed) * (255. / 272.);
float3 pigment = float3(ShadowValue, 3. / 255., 12. / 255.) * density;
float3 linearPigment = lerp(pigment / 12.92, pow((pigment + .055) / 1.055, 2.4),
                           step(.04045, pigment));
float3 color = lerp(Original, linearPigment.x * ShadowTint, Coverage.g);
color = lerp(color, linearPigment.y, Coverage.r);
return lerp(color, linearPigment.z * LipTint, Coverage.b);
""", {"Coverage": (coverage, ""), "ShadowTint": (shadow, "RGB"),
      "LipTint": (lips, "RGB"), "ShadowValue": (shadow_value, "")}, -360)
    replace(MP.MP_ROUGHNESS, """
float eye = max(Coverage.r, .88 * Coverage.g);
float roughness = lerp(Original, (166. / 255.) * .84 + .115, .85 * eye);
return lerp(roughness, (125. / 255.) * .84 + .115, .85 * Coverage.b);
""", {"Coverage": (coverage, "")}, 100, scalar=True)
    replace(MP.MP_SPECULAR, """
float eye = max(Coverage.r, .88 * Coverage.g);
return Original * saturate(1. - .79 * eye - .66 * Coverage.b);
""", {"Coverage": (coverage, "")}, 400, scalar=True)
    replace(MP.MP_SUBSURFACE_COLOR, """
return Original * (1. - .96 * max(max(Coverage.r, Coverage.g), Coverage.b));
""", {"Coverage": (coverage, "")}, 680)
    return mat


OUTPUTS = (MP.MP_BASE_COLOR, MP.MP_ROUGHNESS, MP.MP_SPECULAR, MP.MP_SUBSURFACE_COLOR,
           MP.MP_NORMAL, MP.MP_METALLIC, MP.MP_OPACITY)


def verify(source, mat, textures):
    def rgba(color):
        return color.r, color.g, color.b, color.a

    for path, texture in textures.items():
        assert isinstance(texture, u.Texture2D), path
        # The registry size comes from the source even before async GPU texture builds finish.
        dimensions = str(LIB.get_tag_values(path).get(u.Name("Dimensions"), ""))
        size = (texture.blueprint_get_size_x(), texture.blueprint_get_size_y())
        assert dimensions == f"{TEXTURE_SIZE[0]}x{TEXTURE_SIZE[1]}" or size == TEXTURE_SIZE, (
            path, dimensions, size)
        assert not texture.get_editor_property("srgb"), path
        assert texture.get_editor_property("compression_settings") == u.TextureCompressionSettings.TC_BC7, path
        u.log(f"RAVEN_PAINT_TEXTURE_OK {path}")
    assert EDIT.get_material_default_texture_parameter_value(mat, "PaintMask") == textures[
        f"{MOUNT}/T_Paint_None"]
    for parameter in ("ShadowTint", "LipTint"):
        assert rgba(EDIT.get_material_default_vector_parameter_value(mat, parameter)) == (1, 1, 1, 1)
    assert abs(EDIT.get_material_default_scalar_parameter_value(mat, "ShadowValue") - 33 / 255) < 1e-6
    for parameter in ("HideScar", "HideHeart", "HideArm", "HideMakeup", "RavenFaceActive"):
        assert EDIT.get_material_default_scalar_parameter_value(
            mat, parameter) == EDIT.get_material_default_scalar_parameter_value(source, parameter)
    assert rgba(EDIT.get_material_default_vector_parameter_value(mat, "RavenSkinGain")) == rgba(
        EDIT.get_material_default_vector_parameter_value(source, "RavenSkinGain"))
    for attribute in ("shading_model", "used_with_skeletal_mesh", "used_with_morph_targets"):
        assert mat.get_editor_property(attribute) == source.get_editor_property(attribute), attribute
    for prop in OUTPUTS:
        assert EDIT.get_material_property_input_node(mat, prop), str(prop)
    u.log(f"RAVEN_PAINT_MATERIAL_OK {TARGET}")


def main():
    u.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([MOUNT], True)
    paths = [f"{MOUNT}/T_Paint_{style}" for style in STYLES]
    source = load(SOURCE)
    command_line = u.SystemLibrary.get_command_line()
    if "-RavenPaintVerify" in command_line:
        mat = load(TARGET)
        verify(source, mat, {path: load(path) for path in paths})
        if "-RavenPaintCompile" in command_line:
            EDIT.recompile_material(mat)
    else:
        existing = [path for path in [*paths, TARGET] if LIB.does_asset_exist(path)]
        assert not existing, f"Refusing to overwrite packages: {existing}"
        textures = import_masks(Path(os.environ["SHADYPORT_PAINT_SOURCE"]), paths)
        mat = build_material(source, textures[paths[0]])
        verify(source, mat, textures)
        for asset in [*textures.values(), mat]:
            save(asset)
    u.log("RAVEN_PAINT_PASS")


if __name__ == "__main__":
    main()
