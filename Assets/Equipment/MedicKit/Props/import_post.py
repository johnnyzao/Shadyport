"""Import and verify the four MedicKit animation props using the UE Python commandlet."""
from pathlib import Path
import json
import unreal as ue

HERE = Path(__file__).resolve().parent
DEST = '/Game/Shadyport/Equipment/MedicKit'
DATA = json.loads((HERE/'manifest.json').read_text())
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
LIB = ue.EditorAssetLibrary
EDIT = ue.MaterialEditingLibrary
VERIFY = '-medickitverify' in ue.SystemLibrary.get_command_line().lower()


def save(asset):
    if not LIB.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError(asset.get_path_name())


def material(key, values):
    name = 'M_MedicKit_' + key
    path = DEST+'/'+name
    m = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(
        name, DEST, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(m)
    rgb = EDIT.create_material_expression(m, ue.MaterialExpressionConstant3Vector, -320, -150)
    rgb.set_editor_property('constant', ue.LinearColor(*values[:3],1))
    rough = EDIT.create_material_expression(m, ue.MaterialExpressionConstant, -320, 100)
    rough.set_editor_property('r',values[3])
    assert EDIT.connect_material_property(rgb, '', ue.MaterialProperty.MP_BASE_COLOR)
    assert EDIT.connect_material_property(rough, '', ue.MaterialProperty.MP_ROUGHNESS)
    save(m)
    return m


def ingest(name, materials, yaw=0):
    options = ue.FbxImportUI()
    options.set_editor_property('automated_import_should_detect_type',False)
    options.set_editor_property('mesh_type_to_import',ue.FBXImportType.FBXIT_STATIC_MESH)
    for k in ('import_materials','import_textures','import_as_skeletal','import_animations'):
        options.set_editor_property(k,False)
    d = options.get_editor_property('static_mesh_import_data')
    d.set_editor_property('combine_meshes',True)
    if yaw:
        d.set_editor_property('import_rotation',ue.Rotator(roll=0,pitch=0,yaw=yaw))
    d.set_editor_property('auto_generate_collision',False)
    d.set_editor_property('normal_import_method',ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    d.set_editor_property('build_nanite',True)
    task = ue.AssetImportTask()
    for k,val in dict(filename=str(HERE/(name+'.fbx')),destination_path=DEST,destination_name=name,
                      automated=True,save=False,replace_existing=True,replace_existing_settings=True,
                      options=options).items():
        task.set_editor_property(k,val)
    TOOLS.import_asset_tasks([task])
    sm = LIB.load_asset(DEST+'/'+name)
    if not sm:
        raise RuntimeError('No mesh '+name)
    ns = sm.get_editor_property('nanite_settings')
    ns.set_editor_property('enabled',True)
    sm.set_editor_property('nanite_settings',ns)
    for i,slot in enumerate(sm.get_editor_property('static_materials')):
        key = str(slot.get_editor_property('material_slot_name')).split('.')[0].split('_')[0]
        ue.log(f'POSTO_SLOT {name}: {key}')
        sm.set_material(i,materials[key])
    save(sm)
    return sm


if not VERIFY:
    materials = {k:material(k,v) for k,v in DATA['palette'].items()}
    for name in DATA['parts']:
        imported = ingest(name,materials)
        # Some FBX pipelines convert the front axis. The asymmetric hinge and handle
        # make a half-turn detectable without relying on material or object order.
        box = imported.get_bounding_box()
        if (name=='SM_MedicKit_Kit' and box.min.x < -14) or (name=='SM_MedicKit_Lid' and box.min.y < -19):
            ue.log('POSTO_AXIS correcting FBX front on '+name)
            ingest(name,materials,180)
errors = []
for name, spec in DATA['parts'].items():
    sm = LIB.load_asset(DEST+'/'+name)
    box = sm.get_bounding_box()
    coords = [[round(p.x,4),round(p.y,4),round(p.z,4)] for p in (box.min,box.max)]
    slots = [str(x.get_editor_property('material_slot_name')).split('.')[0].split('_')[0] for x in sm.get_editor_property('static_materials')]
    count = sm.get_num_triangles(0)
    ue.log(f'POSTO_PART {name} {coords} {slots} {count}')
    if not count or not sm.get_editor_property('nanite_settings').enabled:
        errors.append(name+' invalid geometry')
    if set(slots)!=set(spec['materials']) or any(sm.get_material(i).get_name()!='M_MedicKit_'+k for i,k in enumerate(slots)):
        errors.append(name+' materials')
    if max(abs(x-y) for a,b in zip(coords,spec['bounds']) for x,y in zip(a,b))>.04:
        errors.append(name+' bounds')
if errors:
    raise RuntimeError(str(errors))
ue.log('POSTO_IMPORT PASS')
