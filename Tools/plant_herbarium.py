"""Run after generating PortoGaia and Marina. Use -VerifyHerbarium for a read-only audit."""
from collections import defaultdict
from hashlib import sha256
import unreal as u

levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
sm = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
verify = '-verifyherbarium' in u.SystemLibrary.get_command_line().lower()
trees = [u.EditorAssetLibrary.load_asset(f'/Game/Shadyport/Environments/Herbarium/SM_Herbarium_{n}_L1') for n in range(1,6)]
for mesh in trees:
    assert mesh and sm.get_lod_count(mesh)==3
    assert len(mesh.get_editor_property('static_materials'))==2
    assert {mesh.get_material(i).get_name() for i in range(2)}=={'M_Herbarium_Leaf','M_Herbarium_Bark'}
    assert 400 < mesh.get_bounding_box().max.z < 900
    sizes = sm.get_lod_screen_sizes(mesh)
    assert all(abs(a-b)<.001 for a,b in zip(sizes,[1.,.32,.105],strict=True))
    u.log(f'HERB LOD {mesh.get_name()} {sizes}')


def key(t):
    return round(t.translation.x), round(t.translation.y)


def collect(city, check):
    trunks, crowns, planted = {}, {}, {}
    sources, old = [], []
    posts = 0
    for actor in actors.get_all_level_actors():
        if not isinstance(actor,u.ShadyportScenery) or not actor.actor_has_tag('FozWorld'):
            continue
        label = actor.get_actor_label()
        c = actor.get_editor_property('pieces')
        if actor.actor_has_tag('Herbarium'):
            old.append(actor)
            if not check:
                continue
            assert c.is_visible() and c.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION
            variant = trees.index(c.get_editor_property('static_mesh'))
            target = planted
        elif label.startswith('Cilindro bark solido '):
            assert c.get_collision_enabled()==u.CollisionEnabled.QUERY_AND_PHYSICS
            target = trunks
        elif label.startswith(('Copa leaf ', 'Copa lime ', 'Copa pine ')):
            assert c.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION
            target = crowns
        elif label.startswith('Cilindro bark miudo '):
            assert c.is_visible()
            posts += c.get_instance_count()
            continue
        else:
            continue
        if target is not planted:
            sources.append(c)
            if check:
                assert not c.is_visible(),label
        for n in range(c.get_instance_count()):
            t = c.get_instance_transform(n,world_space=True)
            xy = key(t)
            assert xy not in target,(city,label,xy)
            target[xy] = (variant,t) if target is planted else t
    assert trunks and trunks.keys()==crowns.keys(),(city,len(trunks),len(crowns))
    if check:
        assert planted.keys()==trunks.keys()
    return trunks,crowns,planted,sources,old,posts


def placements(city, trunks, crowns):
    for xy,t in sorted(trunks.items()):
        h = sha256(f'{city}:{xy[0]}:{xy[1]}'.encode()).digest()
        idx = int.from_bytes(h[:4],'little') % len(trees)
        yaw = int.from_bytes(h[4:6],'little')*360/65536
        crown = crowns[xy]
        z = t.translation.z - 50*t.scale3d.z
        top = crown.translation.z + 50*crown.scale3d.z
        box = trees[idx].get_bounding_box()
        sz = (top-z)/box.max.z
        # Keep a narrow tree narrow while limiting pavement and facade overlap.
        width = max(box.max.x-box.min.x,box.max.y-box.min.y)
        s = min(sz,105*crown.scale3d.x/width)
        yield xy,idx,u.Transform(location=u.Vector(t.translation.x,t.translation.y,z),
                               rotation=u.Rotator(yaw=yaw),scale=u.Vector(s,s,sz))


def apply(city):
    path = '/Game/Shadyport/Maps/'+city
    assert levels.load_level(path)
    trunks,crowns,planted,sources,old,posts = collect(city,verify)
    groups = defaultdict(list)
    for xy,idx,t in placements(city,trunks,crowns):
        if verify:
            actual,seen = planted[xy]
            assert actual==idx and (seen.translation-t.translation).length()<.2
            assert (seen.scale3d-t.scale3d).length()<.001
            assert abs(seen.rotation.rotator().yaw-t.rotation.rotator().yaw)<.01
        groups[idx].append(t)
    assert len(groups)==len(trees)
    if not verify:
        if old:
            assert actors.destroy_actors(old)
        for c in sources:
            c.modify()
            c.set_visibility(False)
            c.set_hidden_in_game(True)
        for idx,transforms in groups.items():
            a = actors.spawn_actor_from_class(u.ShadyportScenery,u.Vector(0,0,0))
            a.set_actor_label(f'Herbarium {idx+1}')
            a.set_editor_property('tags',['ShadyportGenerated','FozWorld','Herbarium'])
            c = a.get_editor_property('pieces')
            c.set_static_mesh(trees[idx])
            c.add_instances(transforms,False,True,False)
            assert c.get_instance_count()==len(transforms)
        actors.select_nothing()
        assert levels.save_current_level()
    u.log(f'HERB {city} trees={len(trunks)} variants={[len(groups[i]) for i in range(5)]} posts={posts}')


for name in ['PortoGaia','Marina']:
    apply(name)
u.log('HERB VERIFY OK' if verify else 'HERB PLANTED OK')
