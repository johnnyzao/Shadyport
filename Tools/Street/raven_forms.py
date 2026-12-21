"""Run in the private FitLab staging copy with GeometryScripting enabled."""
import math
import unreal as u


def ramp(x, low, high):
    t = min(1., max(0., (x-low)/(high-low)))
    return t*t*(3-2*t)


def fit(p, factors):
    # Fit12 bind space, centimetres. The same continuous field fits overlapping layers.
    shoulder, back, waist, upper, fore, thigh, calf = factors
    x, y, z = abs(p.x), p.y, p.z
    if z <= 15 or z >= 148:
        return p
    def peak(a, b, c):
        return ramp(z, a, b)*(1-ramp(z, b, c))
    leg = calf*peak(15, 34, 50) + thigh*peak(50, 72, 89)
    dx = (x-(14-.052*z))*leg*ramp(x, 0, 5)
    dy = (y-(-1.5+5*ramp(z, 38, 63)))*leg
    hip = thigh*.45*peak(71, 86, 103)
    core = waist*peak(88, 106, 122)+back*peak(105, 127, 147)
    dx += x*(hip+core)
    dy += (y-3)*(hip+core*(1-.65*ramp(y, 0, 9)))
    # Blend from the rib cage to the oblique arm axis outside the armpit.
    arm = ramp(x, 13, 20)*ramp(z, 91, 103)
    if x > 32 and z <= 101:
        return p
    gain = upper*peak(113, 126, 142)+fore*peak(101, 109, 116)
    ax = 34-.78*(z-115)
    ay = -3+max(0., 119-z)*.72
    cap = shoulder*peak(120, 137, 148)
    dx = dx*(1-arm)+arm*((x-ax)*gain*.63+cap*x*.85)
    dy = dy*(1-arm)+arm*((y-ay)*gain+cap*(y+3))
    return u.Vector(p.x+math.copysign(1,p.x)*dx, y+dy, z)


profiles = {
    'Lean': (.02,.02,-.02,.04,.02,.03,.03),
    'Athletic': (.06,.07,0,.12,.06,.09,.07),
    'Bulky': (.10,.12,.06,.21,.11,.16,.12),
}
assets = u.GeometryScript_AssetUtils
lib = u.EditorAssetLibrary
lists = u.GeometryScript_List
for name in ('SK_Fit12', 'SK_Jacket_Raven', 'SK_Fit12Strap'):
    path = '/FitLab/'+name
    target = path+'_Forms'
    assert not lib.does_asset_exist(target), target
    source = u.load_object(None, path+'.'+name)
    mesh = lib.duplicate_loaded_asset(source, target)
    assert mesh, target
    shape = u.DynamicMesh()
    assets.copy_mesh_from_skeletal_mesh(mesh, shape, u.GeometryScriptCopyMeshFromAssetOptions(), u.GeometryScriptMeshReadLOD())
    values = u.GeometryScript_MeshQueries.get_all_vertex_positions(shape, False)
    vectors = next(v for v in values if isinstance(v,u.GeometryScriptVectorList)) if isinstance(values,tuple) else values
    points = lists.convert_vector_list_to_array(vectors)
    assert points
    before = {m.get_name() for m in mesh.get_editor_property('morph_targets')}
    for label, factors in profiles.items():
        out = [fit(p, factors) for p in points]
        u.GeometryScript_MeshEdits.set_all_mesh_vertex_positions(shape, lists.convert_array_to_vector_list(out))
        opts = u.GeometryScriptCopyMorphTargetToAssetOptions()
        opts.set_editor_property('emit_transaction',False)
        result = assets.copy_morph_target_to_skeletal_mesh(shape, mesh, 'Raven'+label, opts, u.GeometryScriptMeshWriteLOD())
        assert u.GeometryScriptOutcomePins.SUCCESS in (result if isinstance(result,tuple) else (result,)), result
    assert {m.get_name() for m in mesh.get_editor_property('morph_targets')} == before | {'Raven'+k for k in profiles}
    assert lib.save_loaded_asset(mesh,False)
    u.log_warning('FORMS_OK '+target+' '+str(len(points)))


# Keep the original skin assets unchanged, including on machines with the older Fit12 installation.
for name in ('M_RR12_Skin', 'M_RavenLayers', 'M_RavenArmLayers'):
    path = '/FitLab/'+name
    source = u.load_object(None,path+'.'+name)
    assert source and not lib.does_asset_exist(path+'_Forms')
    material = lib.duplicate_loaded_asset(source,path+'_Forms')
    material.set_editor_property('used_with_morph_targets', True)
    assert lib.save_loaded_asset(material,False)
    u.log_warning('SKIN_OK '+name+' '+str(material.get_editor_property('used_with_morph_targets')))
