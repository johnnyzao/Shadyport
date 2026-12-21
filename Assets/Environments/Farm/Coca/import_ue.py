from pathlib import Path
import json,unreal as u
src=Path(__file__).resolve().parent
content=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).resolve()
if content != (src.parents[3]/'Content').resolve() or content.parent.name!='F7':
    raise RuntimeError('F7 requires isolated F7/Content. Shared Content is forbidden.')
dest='/Game/Shadyport/Environments/Farm/Coca'
data=json.loads((src/'manifest.json').read_text())
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
ed=u.MaterialEditingLibrary
mp=u.MaterialProperty
sm=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
def put(o,**kw):
    for k,v in kw.items(): o.set_editor_property(k,v)
    return o
def load(file,opts=None):
    task=put(u.AssetImportTask(),filename=str(src/file),destination_path=dest,automated=True,replace_existing=True,save=False)
    if opts: put(task,options=opts)
    tools.import_asset_tasks([task])
    obj=lib.load_asset(dest+'/'+Path(file).stem)
    assert obj and task.get_objects()
    return obj
def save(obj):
    assert lib.save_loaded_asset(obj,False)
tex=load('T_CocaLeaf.png')
save(tex)
slots={}
for k,color in data['colors'].items():
    name='M_'+k
    path=dest+'/'+name
    m=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    slots[name]=m
    ed.delete_all_material_expressions(m)
    ed.set_material_usage(m,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    def node(t,x,y,**kw):
        return put(ed.create_material_expression(m,getattr(u,'MaterialExpression'+t),x,y),**kw)
    def prop(n,p,s=''):
        assert ed.connect_material_property(n,s,p)
    def link(a,b,p='',s=''):
        assert ed.connect_material_expressions(a,s,b,p)
    prop(node('Constant',-250,120,r=data['rough'][k]),mp.MP_ROUGHNESS)
    if k in ('Leaf','Dry'):
        put(m,two_sided=True,shading_model=u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
        prop(node('Constant3Vector',-250,260,constant=u.LinearColor(*[v*.55 for v in color])),mp.MP_SUBSURFACE_COLOR)
    if k=='Leaf':
        prop(node('TextureSample',-450,-180,texture=tex),mp.MP_BASE_COLOR,'RGB')
        wave=node('Sine',-950,400,period=2.7)
        link(node('Time',-1180,400),wave)
        mask=node('ComponentMask',-950,600,g=True,r=False,b=False,a=False)
        link(node('TextureCoordinate',-1180,600),mask)
        for i,v in enumerate([mask,node('ScalarParameter',-770,700,parameter_name='Ventilation',default_value=0.),node('Constant3Vector',-540,850,constant=u.LinearColor(.32,.08,.09))]):
            mul=node('Multiply',-730+i*210,400)
            link(wave,mul,'A')
            link(v,mul,'B')
            wave=mul
        prop(wave,mp.MP_WORLD_POSITION_OFFSET)
    else:
        prop(node('Constant3Vector',-250,-40,constant=u.LinearColor(*color)),mp.MP_BASE_COLOR)
    if "-nullrhi" not in u.SystemLibrary.get_command_line().lower(): ed.recompile_material(m)
    save(m)
for name,info in data['states'].items():
    opts=put(u.FbxImportUI(),automated_import_should_detect_type=False,import_as_skeletal=False,import_mesh=True,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_materials=False,import_textures=False,import_animations=False)
    put(opts.get_editor_property('static_mesh_import_data'),convert_scene_unit=True,combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    mesh=load(name+'.fbx',opts)
    keys=[str(s.get_editor_property('material_slot_name')) for s in mesh.get_editor_property('static_materials')]
    assert sorted(keys)==info['slots'],keys
    for i,key in enumerate(keys): mesh.set_material(i,slots[key])
    lods=[put(u.StaticMeshReductionSettings(),percent_triangles=p,screen_size=z) for p,z in [(1.,1.),(.65,.22),(.4,.1),(.22,.045)]]
    assert sm.set_lods(mesh,put(u.StaticMeshReductionOptions(),auto_compute_lod_screen_size=False,reduction_settings=lods))==4
    sm.remove_collisions(mesh)
    assert sm.add_simple_collisions(mesh,u.ScriptCollisionShapeType.BOX)>=0
    bounds=mesh.get_bounds()
    u.log(f"F7 bounds {name} {bounds.origin} {bounds.box_extent} expected {info}")
    assert abs(bounds.origin.z-bounds.box_extent.z)<.1 and abs(2*bounds.box_extent.z-info['height'])<2
    counts=[mesh.get_num_triangles(i) for i in range(4)]
    assert 10000>=counts[0]>counts[1]>counts[2]>counts[3]>0
    u.log(f'F7 {name} {counts}')
    save(mesh)
