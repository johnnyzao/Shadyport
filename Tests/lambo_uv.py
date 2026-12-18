"""Check that the Lambo fleet conversion preserves mapped details and separates paint, trim and glass."""
from collections import Counter
import json
from pathlib import Path
import struct
import numpy as np

root=Path(__file__).resolve().parents[1]
with (root/'Assets/Veiculos/Lambo/LamboLOD0.glb').open('rb') as f:
    f.seek(12)
    doc=json.loads(f.read(struct.unpack('<II',f.read(8))[0]))
    f.read(8)
    base=f.tell()
    def array(i,d):
        a=doc['accessors'][i]
        view=doc['bufferViews'][a['bufferView']]
        f.seek(base+view.get('byteOffset',0))
        dtype={5126:'<f4',5123:'<u2',5125:'<u4'}[a['componentType']]
        return np.frombuffer(f.read(view['byteLength']),dtype).reshape(-1,d)
    mesh=doc['meshes'][0]['primitives'][0]
    triangles=array(mesh['indices'],3)
    uv=array(mesh['attributes']['TEXCOORD_0'],2)[triangles]
    # UV seams have distinct indices but must meet at the same position.
    # An independently decimated island leaves a black slit through the bonnet.
    xyz=array(mesh['attributes']['POSITION'],3)
    _,weld=np.unique(xyz,axis=0,return_inverse=True)
    faces=weld.ravel()[triangles]
    edges=faces[:,[0,1,1,2,2,0]].reshape(-1,2)
    _,counts=np.unique(np.sort(edges,axis=1),axis=0,return_counts=True)
    assert (counts==2).all(), f'{np.count_nonzero(counts!=2)} open or non-manifold edges'
    assert np.max(np.ptp(uv,axis=1))<.09, 'Triangle crosses texture islands'

def rows(data):
    return sorted(map(bytes,np.ascontiguousarray(data).reshape(-1,6)))

converted=[]

plain=Counter()
rubber_by_hub={}
expected_parts=['Body','Roda_DE','Roda_DD','Roda_TE','Roda_TD','Hood','Door-1','Door1']
bay_parts=['Body','base-1','rod-1','base1','rod1','Boot']
hinges={'Hood':(133,0,79),'Door-1':(72,-91,69),'Door1':(72,91,69),'Boot':(-83,0,97)}
mirror_sides=set()
panes=set()
bonnet=[]
total=0
for name in ['lambo','lamboBay']:
    with (root/'Content/Shadyport/Frota'/f'{name}.fvc').open('rb') as f:
        def number():return struct.unpack('<I',f.read(4))[0]
        def string():return f.read(number()).decode()
        assert f.read(4)==b'FVC2'
        parts=number()
        assert parts==(8 if name=='lambo' else 6)
        for i in range(parts):
            label=string()
            assert label==(expected_parts if name=='lambo' else bay_parts)[i], (label,i)
            pivot=np.frombuffer(f.read(12),'<f4')
            if label in hinges:
                np.testing.assert_allclose(pivot,hinges[label],atol=.01,err_msg=label)
            slots={}
            section_count=number()
            assert 0<section_count<=40
            for k in range(section_count):
                key=string()
                n=number()
                assert n%3==0 and 0<n<1000000
                t=np.frombuffer(f.read(32*n),'<f4').reshape(-1,8)
                assert np.isfinite(t).all()
                assert key not in slots
                slots[key]=t[:,:3]
                total+=n//3
                # The scissor doors rotate away from the fixed mirror mounts.
                # Sample the outboard stem above the belt line in vehicle space.
                if label.startswith('Door') or label=='Body':
                    x,y,z=(t[:,:3].reshape(-1,3,3).mean(1)+pivot).T
                    stem=(x>50)&(x<61)&(abs(y)>88)&(z>76)&(z<80)
                    if stem.any():
                        assert label=='Body', f'{label} carries part of the mirror stem ({key})'
                        mirror_sides.update(np.sign(y[stem]))
                if key=='window':
                    assert np.all(t[:,6:]==-1)
                    if label=='Body':
                        assert t[:,2].min()>83 and t[:,2].max()<115
                        assert np.any(t[:,0]<0) and np.any(t[:,0]>0)
                    panes.add(label)
                elif label.startswith('Roda_') and key=='rim':
                    assert np.all((t[:,6:]>=0)&(t[:,6:]<=1)), (label,key)
                    converted.append(t[:,6:])

                else:
                    # FVC2 picks one material per section. Mixing mapped and
                    # unmapped vertices would put atlas pixels back onto paint.
                    assert np.all(t[:,6:]==-1), (label,key)
                    plain[key]+=n//3
                    assert key!='Shell', 'Paint must not sample the wheel atlas'
                    if label in ('Hood','Body') and key=='BayE6E9ED':
                        bonnet.append((t[:,:3].astype(float)+pivot).reshape(-1,3,3))
            if label.startswith('Roda_'):
                assert set(slots)<={'rubber','onyx','rim'}
                rubber_by_hub[tuple(pivot)]=slots['rubber']
                def radius(a):return np.hypot(a[:,0],a[:,2]).max()
                rim=max(radius(v) for key,v in slots.items() if key not in ('rubber','gasket'))
                assert rim+1<radius(slots['rubber'])
                assert abs(radius(slots['rubber'])-pivot[2])<.001
            if label in hinges:
                assert 'onyx' in slots, f'{label} has no moving trim'
            if label in ('Boot','Body'):
                # Check the final FVC, including the additional solid end caps.
                # All three regions must rise together with the lid at -40°.
                local=np.vstack(list(slots.values())).reshape(-1,3,3).mean(1)
                x,y,z=(local+pivot).T
                wing=(x < -187.01)&(z > 92.11)
                if label=='Body':
                    assert not wing.any(), f'{name} leaves spoiler faces on the stationary body'
                else:
                    assert np.any(wing&(y<-80)) and np.any(wing&(y>80))
                    assert np.any(wing&(abs(y)<8))
                    angle=np.deg2rad(-40)
                    rise=local[:,0]*np.sin(angle)+local[:,2]*(np.cos(angle)-1)
                    assert rise[wing].min()>55, 'Spoiler does not clear the rear deck'
            if name=='lambo' and label=='Body':
                arches=slots['Bay15181C'].reshape(-1,3,3)
                bead=slots['Bay151B21'].reshape(-1,3,3)
                for side in (-1,1):
                    strip=bead[(bead[:,:,1]*side>0).all(1)]
                    lo,hi=strip[:,:,0].min(1),strip[:,:,0].max(1)
                    order=lo.argsort()
                    assert lo.min()<=-91.6 and hi.max()>=-55
                    assert (lo[order][1:]<=np.maximum.accumulate(hi[order])[:-1]+.01).all()
                for hub,r in [(114,35),(-139,37)]:
                    for side in (-1,1):
                        centre=arches.mean(1)
                        arc=arches[(centre[:,0]*hub>0)&(centre[:,1]*side>0)]
                        assert len(arc)>=120
                        x,y,z=arc.reshape(-1,3).T
                        assert np.hypot(x-hub,z-r).min()>r+1
                        assert (y*side).min()<61 and (y*side).max()>92
                        angles=np.degrees(np.arctan2(z-r,(x-hub)*np.sign(hub)))
                        angles[angles<-45]+=360
                        assert angles.min()<-18 and angles.max()>200
                        assert np.diff(np.sort(angles)).max()<9, 'Gap in wheel arch'
                assert {'Bay161C24','Bay141A23','ruby'}<=slots.keys()
                assert {'Bay182037','Bay192138','Bay121820','Bay242932','BayE6E9ED'}<=slots.keys()
                for sign in (-1,1):
                    x,y,z=slots['Bay151A22'].T
                    assert ((sign*y>78)&(x<-36)&(z<76)).any()
                    assert ((sign*y>55)&(x<-89)&(z>90)).any()
                assert {'Bay414D59','BayB7252C','Bay95E6F5'}<=slots.keys()
                for side in (-1,1):
                    x,y,z=slots['Bay414D59'].T
                    assert np.any((x<-15)&(side*y>24)&(z>55)), 'Missing seat insert'
            if label.startswith('Door'):
                # The inner card and outer skin must both leave the doorway.
                # Inspect a strip below the belt line, away from the seats.
                x,y,z=(np.vstack(list(slots.values()))+pivot).T
                middle=(abs(x)<25)&(z>44)&(z<70)
                assert np.any(middle&(abs(y)>80)), f'{label} has no outer skin'
                assert np.any(middle&(abs(y)<73)), f'{label} leaves the inner card behind'
                # A transparent pane is two-sided. Deduplicate its triangles
                # before finding perimeter edges and checking the moving seal.
                from scipy.spatial import cKDTree
                points,ids=np.unique(slots['window'],axis=0,return_inverse=True)
                glass=np.unique(np.sort(ids.reshape(-1,3),axis=1),axis=0)
                edges=glass[:,[0,1,1,2,0,2]].reshape(-1,2)
                edges,count=np.unique(edges,axis=0,return_counts=True)
                rim=points[np.unique(edges[count==1])]
                assert len(rim)>3 and np.max(count)==2
                gap=cKDTree(slots['onyx']).query(rim)[0].max()
                assert gap<1.6, f'{label} glass corner {gap:.2f} cm from its seal'
            if label=='Boot':
                wing=slots['Bay141920']+pivot
                assert wing[:,0].max() <= -186.99 and wing[:,2].min()>=88.99
                assert wing[:,1].min()<-80 and wing[:,1].max()>80
        assert not f.read(1)
assert panes=={'Body','Door-1','Door1'}
assert mirror_sides=={-1,1}
assert total<=75000
mapped=Counter(rows(np.vstack(converted)))
# Exclude only the original faces now assigned to solid rubber. Verify
# the exported tread positions at each wheel before excluding their UVs.
original_xyz=xyz[triangles][:,:,[2,0,1]]*[470,-470,470]
centres=original_xyz.mean(1)
tyres=np.zeros(len(uv),bool)
for hub,r in [(114,35),(-139,37)]:
    outer=np.hypot(original_xyz[:,:,0]-hub,original_xyz[:,:,2]-r).max(1)
    for side in (-1,1):
        select=(centres[:,1]*side>61)&(np.hypot(centres[:,0]-hub,centres[:,2]-r)<r+1.3)&(outer>=r*.82)
        pivot=(hub,side*82,r)
        local=original_xyz[select].reshape(-1,3)-pivot
        scale=np.minimum(1,r/np.maximum(.001,np.hypot(local[:,0],local[:,2])))
        local[:,[0,2]]*=scale[:,None]
        np.testing.assert_allclose(rubber_by_hub[pivot],local,atol=.0001)
        tyres|=select
print(f'PASS {tyres.sum()} solid tyre triangles on four wheels, positions match source after radius clamp')
# Only wheel detail remains mapped. Each rim face must still be a
# complete source island; material cuts have no atlas dependence.
assert not (mapped-Counter(rows(uv[~tyres])))
assert plain['BayE6E9ED']>10000 and plain['Bay151A22']>500
assert plain['onyx'] and plain['ruby']
assert total>=len(uv)
print(f"PASS {sum(mapped.values())} textured triangles, {sum(plain.values())} solid trim triangles, 0 open LOD0 edges, 4 panes, {total} triangles in total")


# Check the actual loaded panel layout, after pivots and material separation.
# Sample the centre of the white bonnet at 1 mm spacing from above. Ignore
# faces rejected as degenerate by the FVC loader and the lower engine cavity.
area=np.zeros((501,601),dtype=bool)
tri=np.vstack(bonnet)
tri=tri[(tri[:,:,2].min(1)>52)&(tri[:,:,0].max(1)>137)&(tri[:,:,0].min(1)<188)&(abs(tri[:,:,1]).min(1)<42)]
for a,b,c in tri:
    if np.linalg.norm(np.cross(b-a,c-a))<.001:
        continue
    pts=(np.array([a,b,c])[:,:2]-[137.037,-30.021])*10
    lo=np.maximum(0,np.floor(pts.min(0)).astype(int))
    hi=np.minimum(area.shape,np.ceil(pts.max(0)).astype(int)+1)
    if np.any(hi<=lo):
        continue
    x,y=np.ogrid[lo[0]:hi[0],lo[1]:hi[1]]
    sides=[(q[0]-p[0])*(y-p[1])-(q[1]-p[1])*(x-p[0]) for p,q in zip(pts,np.roll(pts,-1,axis=0))]
    area[lo[0]:hi[0],lo[1]:hi[1]]|=(np.min(sides,axis=0)>=-1.e-6)|(np.max(sides,axis=0)<=1.e-6)
assert area.all(),f'{np.count_nonzero(~area)} exposed samples on the bonnet'
print(f'PASS continuous bonnet at {area.size} sample points')

# Blender exports child meshes in their parent's local frame. Fail on
# an accidental join, reparent or reuse of the Tripo atlas on the shell.
with (root/'Assets/Veiculos/Lambo/Lambo.glb').open('rb') as f:
    f.seek(12)
    model=json.loads(f.read(struct.unpack('<II',f.read(8))[0]))
nodes=model['nodes']
parents={nodes[i]['name']:n['name'] for n in nodes for i in n.get('children',[])}
def attached(parent,parts):
    for part in parts:
        assert parents.get(parent+'_'+part)==parent,(parent,part)
attached('lamboBay_Boot',['Wing','EngineCover'])
attached('lambo_Body',['FrontBumper','RearBumper','Windscreen','RearGlass','Roof','NoseBadge'])
for side in ['.L','.R']:
    attached('lambo_Body',[key+side for key in ('RearPillar','Mirror','SideIntake','RearIntake',
                                                 'FrontArch','RearArch','Headlight','TailLight')])
for door in ['Door-1','Door1']:
    attached('lambo_'+door,['SideGlass','BeltSeal','DoorLiner'])
wheels={'lambo_'+part for part in expected_parts if part.startswith('Roda_')}
for wheel in wheels:attached(wheel,['Tyre'])
mapped_nodes={node['name'] for node in nodes for part in model['meshes'][node['mesh']]['primitives']
              if 'baseColorTexture' in model['materials'][part['material']]['pbrMetallicRoughness']}
assert mapped_nodes==wheels,mapped_nodes
print(f'PASS {len(nodes)} GLB objects, panel hierarchy and rim-only atlas')
