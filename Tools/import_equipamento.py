"""Import the approved equipment of the Tide House.

SHADYPORT_EQUIPAMENTO=Carvao imports only the approved plate and its icon.
SHADYPORT_EQUIPAMENTO=Seringa imports only the legendary syringe and its icon.
SHADYPORT_EQUIPAMENTO=Cocaine imports only the approved bag (Do bolso) and its icon.
SHADYPORT_EQUIPAMENTO=Estiva imports only the screwdriver of the car repair kit (its icon stays as it is).
SHADYPORT_EQUIPAMENTO=Faltam imports only the pieces without a model and leaves the others untouched.
"""

import json
import os
from pathlib import Path
import zipfile

import unreal as u

project = Path(__file__).resolve().parent.parent
official_kit = project / "Assets/Equipamento" / "Revisao-03" / "kit.zip"
kit = Path(os.environ.get("SHADYPORT_EQUIPAMENTO_KIT", str(official_kit)))
# Existing Unreal assets refer to these project-local FBX paths for reimport.
staging = project / ".artifacts" / "equipamento-import"
staging.mkdir(parents=True, exist_ok=True)
destination = "/Game/Shadyport/Equipamento"
packs = {
    "bica": "Bica",
    "vazante": "Vazante",
    "giro": "Giro",
    "mareta": "Mareta",
    "oficina": "Calafate",
    "lota": "Lota",
    "barra": "Barra",
    "turno": "Turno",
    "cabrestante": "Cabrestante",
    "azulejo": "Azulejo",
    "fonia": "Fonia",
    "navegante": "Navegante",
    "macaco": "Macaco",
    "cantaro": "Cantaro",
    "penso": "Penso",
    "lata": "Lata",
    "socorro": "Socorro",
    "bule": "Bule",
}
assets = u.EditorAssetLibrary
asset_tools = u.AssetToolsHelpers.get_asset_tools()
materials = u.MaterialEditingLibrary
meshes = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
assert meshes, "Start Unreal with -ExecutePythonScript so the static mesh editor subsystem is available"
u.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
clay = assets.load_asset("/Game/Shadyport/Art/Palette/M_Clay")
assert clay, "M_Clay"

choice = os.environ.get("SHADYPORT_EQUIPAMENTO")
plate = choice == "Carvao"
syringe = choice == "Seringa"
# Single pieces with their own folder in Assets/Equipamento and their field inventory icon.
icons = {"Carvao": "T_Field_19", "Seringa": "T_Field_20", "Cocaine": "T_Field_18", "Estiva": None}
single = choice in icons
missing = choice == "Faltam"
if missing:
    packs = {k: v for k, v in packs.items() if not assets.does_asset_exist(f"{destination}/SM_{v}")}
if single:
    staging = project / "Assets/Equipamento" / choice
    colors = json.loads((staging / "paleta.json").read_text())
    destination += "/" + choice
else:
    with zipfile.ZipFile(kit) as source:
        colors = json.loads(source.read("malhas/paleta.json"))
        for source_name, name in packs.items():
            (staging / f"SM_{name}.fbx").write_bytes(source.read(f"malhas/SM_{source_name}.fbx"))


def properties(obj, **values):
    for key, value in values.items():
        obj.set_editor_property(key, value)
    return obj


def material_for(key):
    assert key in colors, f"Unexpected material slot: {key}"
    name = f"MI_Equip_{key}"
    path = f"{destination}/{name}"
    if missing and assets.does_asset_exist(path):
        return assets.load_asset(path)
    instance = (
        assets.load_asset(path)
        if assets.does_asset_exist(path)
        else asset_tools.create_asset(
            name, destination, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew()
        )
    )
    materials.set_material_instance_parent(instance, clay)
    materials.set_material_instance_vector_parameter_value(instance, "Tint", u.LinearColor(*colors[key], 1))
    materials.update_material_instance(instance)
    assert assets.save_loaded_asset(instance, False), name
    return instance


palette = {}


def import_pack(name):
    asset_name = f"SM_{name}"
    options = properties(
        u.FbxImportUI(),
        automated_import_should_detect_type=False,
        mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,
        import_materials=False,
        import_textures=False,
        import_as_skeletal=False,
        import_animations=False,
    )
    properties(
        options.get_editor_property("static_mesh_import_data"),
        combine_meshes=True,
        auto_generate_collision=False,
        normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
        generate_lightmap_u_vs=False,
    )
    task = properties(
        u.AssetImportTask(),
        filename=str(staging / f"{asset_name}.fbx"),
        destination_path=destination,
        automated=True,
        save=False,
        replace_existing=True,
        replace_existing_settings=True,
        options=options,
    )
    asset_tools.import_asset_tasks([task])
    mesh = assets.load_asset(f"{destination}/{asset_name}")
    assert isinstance(mesh, u.StaticMesh), asset_name

    slots = mesh.get_editor_property("static_materials")
    assert slots, asset_name
    for index, slot in enumerate(slots):
        key = str(slot.get_editor_property("material_slot_name")).split(".")[0].split("_")[0]
        if key not in palette:
            palette[key] = material_for(key)
        mesh.set_material(index, palette[key])

    lods = properties(
        u.StaticMeshReductionOptions(),
        auto_compute_lod_screen_size=False,
        reduction_settings=[
            properties(u.StaticMeshReductionSettings(), percent_triangles=1.0, screen_size=1.0),
            properties(u.StaticMeshReductionSettings(), percent_triangles=0.45, screen_size=0.10),
            properties(u.StaticMeshReductionSettings(), percent_triangles=0.19, screen_size=0.035),
        ],
    )
    assert meshes.set_lods(mesh, lods) == 3, asset_name
    assert assets.save_loaded_asset(mesh, False), asset_name
    bounds = mesh.get_bounding_box()
    counts = [mesh.get_num_triangles(i) for i in range(3)]
    assert 0 < counts[2] < counts[1] < counts[0], (asset_name, counts)
    u.log(f"SHADYPORT_EQUIPAMENTO {asset_name} bounds={bounds.min}..{bounds.max} materials={len(slots)} triangles={counts}")


if single:
    import_pack(choice)
    import runpy
    if icons[choice]: runpy.run_path(str(project / "Tools/import_field_icons.py"), init_globals={"only_icon": icons[choice]})
else:
    for pack in packs.values():
        import_pack(pack)
u.log("SHADYPORT_EQUIPAMENTO_IMPORT_DONE")
