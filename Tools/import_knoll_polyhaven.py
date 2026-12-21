"""Import the Poly Haven bollard study and render a side-by-side capture in Unreal.

Run as a commandlet with rendering (see Assets/Environments/Foz/Models/Studies/KnollPolyHaven/README.md):
  UnrealEditor-Cmd.exe Shadyport.uproject -run=pythonscript -script=Tools/import_knoll_polyhaven.py
      -AllowCommandletRendering -unattended -nosplash -nop4 -NoSound -NoLiveCoding
Set SHADYPORT_CABECO_CAPTURE to a PNG path to also render the comparison.
"""
import os
from pathlib import Path

import unreal as u

project = Path(__file__).resolve().parent.parent
study = project / "Assets/Environments/Foz/Models/Studies/KnollPolyHaven"
textures = study / "Textures"
destination = "/Game/Shadyport/Ambientes/Estudos/CabecoPolyHaven"
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
mel = u.MaterialEditingLibrary
u.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")


def run_import(path, folder, options=None):
    task = u.AssetImportTask()
    task.filename = str(path)
    task.destination_path = folder
    task.automated = True
    task.replace_existing = True
    task.save = True
    if options:
        task.options = options
    tools.import_asset_tasks([task])
    assert task.imported_object_paths, f"import failed: {path}"
    return assets.load_asset(task.imported_object_paths[0])


def texture(stem, kind):
    tex = run_import(textures / f"{stem}_{kind}_1k.jpg", destination + "/Texturas")
    if kind == "nor_gl":
        tex.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property("flip_green_channel", True)  # OpenGL -> DirectX
        tex.set_editor_property("srgb", False)
    elif kind == "arm":
        tex.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_MASKS)
        tex.set_editor_property("srgb", False)
    tex.set_editor_property("never_stream", True)
    assets.save_loaded_asset(tex)
    return tex


def pbr_material(name, stem, tiling):
    path = f"{destination}/{name}"
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    mat = tools.create_asset(name, destination, u.Material, u.MaterialFactoryNew())
    uv = mel.create_material_expression(mat, u.MaterialExpressionTextureCoordinate, -900, 0)
    uv.set_editor_property("utiling", tiling)
    uv.set_editor_property("vtiling", tiling)
    samplers = {}
    for i, (kind, sampler) in enumerate((("diff", u.MaterialSamplerType.SAMPLERTYPE_COLOR),
                                        ("arm", u.MaterialSamplerType.SAMPLERTYPE_MASKS),
                                        ("nor_gl", u.MaterialSamplerType.SAMPLERTYPE_NORMAL))):
        node = mel.create_material_expression(mat, u.MaterialExpressionTextureSample, -600, i * 260)
        node.set_editor_property("texture", texture(stem, kind))
        node.set_editor_property("sampler_type", sampler)
        mel.connect_material_expressions(uv, "", node, "UVs")
        samplers[kind] = node
    mel.connect_material_property(samplers["diff"], "RGB", u.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(samplers["arm"], "R", u.MaterialProperty.MP_AMBIENT_OCCLUSION)
    mel.connect_material_property(samplers["arm"], "G", u.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(samplers["arm"], "B", u.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(samplers["nor_gl"], "RGB", u.MaterialProperty.MP_NORMAL)
    mel.recompile_material(mat)
    assets.save_loaded_asset(mat)
    return mat


def clay_instance(name, rgb):
    path = f"{destination}/{name}"
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    inst = tools.create_asset(name, destination, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(inst, assets.load_asset("/Game/Shadyport/Art/Palette/M_Clay"))
    mel.set_material_instance_vector_parameter_value(inst, "Tint", u.LinearColor(*rgb, 1))
    assets.save_loaded_asset(inst)
    return inst


def srgb(hex_colour):
    return [(int(hex_colour[i:i + 2], 16) / 255) ** 2.2 for i in (1, 3, 5)]


materials = {
    "PolyHaven": (pbr_material("M_Cabeco_Ferro_PH", "rusty_metal_04", 1.0),
                  pbr_material("M_Cabeco_Betao_PH", "brushed_concrete", 1.0)),
    "BarroMate": (clay_instance("MI_Cabeco_Ferro_Barro", srgb("#1E2B3C")),
                  clay_instance("MI_Cabeco_Betao_Barro", srgb("#A8BDD0"))),
}

fbx = u.FbxImportUI()
fbx.set_editor_property("import_materials", False)
fbx.set_editor_property("import_textures", False)
fbx.set_editor_property("import_as_skeletal", False)
fbx.static_mesh_import_data.set_editor_property("combine_meshes", False)
fbx.static_mesh_import_data.set_editor_property("generate_lightmap_u_vs", True)

meshes = {}
for key, (iron, stone) in materials.items():
    task = u.AssetImportTask()
    task.filename = str(study / f"SM_Cabeco_{key}.fbx")
    task.destination_path = destination
    task.automated = True
    task.replace_existing = True
    task.save = True
    task.options = fbx
    tools.import_asset_tasks([task])
    found = [assets.load_asset(p) for p in task.imported_object_paths]
    found = [m for m in found if isinstance(m, u.StaticMesh)]
    assert len(found) == 2, f"{key}: {task.imported_object_paths}"
    for mesh in found:
        mesh.set_material(0, stone if mesh.get_name().endswith("_Base") else iron)
        assets.save_loaded_asset(mesh)
    meshes[key] = found
    for mesh in found:
        box = mesh.get_bounding_box()
        size = box.max - box.min
        u.log(f"SHADYPORT_CABECO {mesh.get_name()} size_cm=({size.x:.1f},{size.y:.1f},{size.z:.1f})")

capture = os.environ.get("SHADYPORT_CABECO_CAPTURE")
if capture:
    les = u.get_editor_subsystem(u.LevelEditorSubsystem)
    level = destination + "/L_Cabeco_Captura"
    if assets.does_asset_exist(level):
        assets.delete_asset(level)
    assert les.new_level(level), level
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)

    def place(mesh, location):
        # spawn_actor_from_object returns None in a commandlet; spawn the class instead.
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, location)
        actor.static_mesh_component.set_static_mesh(mesh)
        return actor

    for key, x in (("PolyHaven", 60.0), ("BarroMate", -60.0)):  # +X shows on the left from -Y
        for mesh in meshes[key]:
            place(mesh, u.Vector(x, 0, 16))
    floor = place(assets.load_asset("/Engine/BasicShapes/Plane.Plane"), u.Vector(0, 0, 0))
    floor.set_actor_scale3d(u.Vector(6, 6, 1))
    floor.static_mesh_component.set_material(0, clay_instance("MI_Cabeco_Cais", srgb("#6E7F90")))
    sun = actors.spawn_actor_from_class(u.DirectionalLight, u.Vector(0, 0, 400), u.Rotator(pitch=-35, yaw=40, roll=0))
    sun.light_component.set_intensity(6.0)
    sky = actors.spawn_actor_from_class(u.SkyLight, u.Vector(0, 0, 300))
    cube = run_import(textures / "small_harbour_morning_1k.hdr", destination + "/Texturas")
    sky.light_component.set_editor_property("source_type", u.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
    sky.light_component.set_editor_property("cubemap", cube)
    sky.light_component.set_intensity(1.0)
    sky.light_component.recapture_sky()
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    rt = u.RenderingLibrary.create_render_target2d(world, 1600, 900, u.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
    cam = actors.spawn_actor_from_class(u.SceneCapture2D, u.Vector(0, -310, 125), u.Rotator(pitch=-17, yaw=90, roll=0))
    comp = cam.capture_component2d
    comp.set_editor_property("fov_angle", 39.6)
    comp.set_editor_property("texture_target", rt)
    comp.set_editor_property("capture_source", u.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
    u.SystemLibrary.execute_console_command(None, "r.ShaderCompiler.FlushAll")
    for _ in range(3):
        comp.capture_scene()
    out = Path(capture)
    u.RenderingLibrary.export_render_target(world, rt, str(out.parent), out.name)
    les.save_current_level()
    u.log(f"SHADYPORT_CABECO capture={out}")
u.log("SHADYPORT_CABECO OK")
