"""Runs inside Unreal through import_body.ps1 -Levels. Makes the two far levels again with the face shapes carried into them.
Without this the character loses the chosen face a few metres away. BODY_WRITE=0 tries it on a copy and saves nothing."""
import os
import unreal as u

LIB, SUB = u.EditorAssetLibrary, u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
name, write = os.environ['BODY_NAME'], os.environ.get('BODY_WRITE') == '1'
keep = [1.] + [float(x) for x in os.environ.get('BODY_KEEP', '.25,.125').split(',')]
m = LIB.load_asset('/Game/Shadyport/People/Street/' + name)
if not write:
    m = u.AssetToolsHelpers.get_asset_tools().duplicate_asset(name + 'Try', '/Game/Temp', m)
levels = SUB.get_lod_count(m)
assert levels == 3, levels
count = lambda: [SUB.get_num_verts(m, i) for i in range(SUB.get_lod_count(m))]
was = count()


def group(i):
    g, size = u.SkeletalMeshLODGroupSettings(), u.PerPlatformFloat()
    r = g.get_editor_property('reduction_settings')
    r.set_editor_property('num_of_triangles_percentage', keep[i])
    r.set_editor_property('remap_morph_targets', True)
    size.set_editor_property('default', (1., .5, .25)[i])
    for k, v in dict(reduction_settings=r, screen_size=size, lod_hysteresis=.02).items():
        g.set_editor_property(k, v)
    return g


settings, before = u.new_object(u.SkeletalMeshLODSettings), m.get_editor_property('lod_settings')
settings.set_editor_property('lod_groups', [group(i) for i in range(levels)])
m.set_editor_property('lod_settings', settings)
assert SUB.remove_lods(m, [1, 2]) and SUB.get_lod_count(m) == 1
assert SUB.regenerate_lod(m, 3, False, False)
m.set_editor_property('lod_settings', before)
now = count()
u.log(f'BODY levels were {was} now {now}, face shapes {len(m.get_editor_property("morph_targets"))}')
assert len(now) == 3 and now[0] == was[0] and now[0] > now[1] > now[2], 'the far levels are wrong'
if write:
    assert LIB.save_loaded_asset(m, False)
u.log('BODY saved' if write else 'BODY tried, nothing saved')
