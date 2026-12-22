"""Read back the standalone curve scenes and render against the unmodified fitted model."""
import bpy, sys, json, math
from pathlib import Path
from mathutils import Vector
import numpy as np

here = Path(__file__).resolve().parent
out = here.parents[3]/'output/raven-hair-styles'
folder = out/'review'
folder.mkdir(exist_ok=True)
s = bpy.context.scene
cam = s.camera
cam.data.type='ORTHO'
cam.data.ortho_scale=.325
target=Vector((0,.012,1.655))
s.render.resolution_x=s.render.resolution_y=480
s.render.resolution_percentage=100
s.cycles.samples=10
s.cycles.use_denoising=True
s.render.use_persistent_data=True
s.render.image_settings.file_format='PNG'
for ob in s.objects:
    if ob.type=='CURVES':
        ob.hide_render=True
for style in sys.argv[sys.argv.index('--')+1:]:
    path=here/(style+'.blend')
    report=json.loads((out/'final'/(style+'.json')).read_text())
    with bpy.data.libraries.load(str(path)) as (src,dst):
        assert len(src.objects)==2 and len(src.scenes)==1
        dst.objects=src.objects
    hair,=[ob for ob in dst.objects if ob.type=='CURVES']
    ctrl,=[ob for ob in dst.objects if ob.type=='EMPTY']
    assert hair['style']==ctrl['style']==style and hair['raven_generator']=='raven_styles_v1'
    assert len(hair.data.curves)==ctrl['strands']==report['curves']
    assert len(hair.data.points)==ctrl['samples']*ctrl['strands']
    assert len(hair.data.materials)==1
    pos=np.empty(len(hair.data.points)*3,'f')
    hair.data.position_data.foreach_get('vector',pos)
    rad=np.empty(len(pos)//3,'f')
    hair.data.attributes['radius'].data.foreach_get('value',rad)
    assert np.isfinite(pos).all() and np.isfinite(rad).all() and (rad>0).all()
    print('REOPEN',style,len(hair.data.curves),len(rad),path.stat().st_size,flush=True)
    s.collection.objects.link(hair)
    for label,ang in [('front',0),('right',90),('back',180),('left',-90),('angle',45)]:
        a=math.radians(ang)
        cam.location=target+Vector((2*math.sin(a),-2*math.cos(a),0))
        cam.rotation_euler=(target-cam.location).to_track_quat('-Z','Y').to_euler()
        s.render.filepath=str(folder/(style+'-'+label+'.png'))
        bpy.ops.render.render(write_still=True)
    data=hair.data
    bpy.data.objects.remove(hair,do_unlink=True)
    bpy.data.hair_curves.remove(data)
