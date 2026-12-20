import bpy as b,os,hashlib
from pathlib import Path
b.context.preferences.filepaths.save_version=0
for i in list(b.data.images):
 if not i.packed_file:continue
 new=b.data.images.load(os.path.abspath(i.name),check_existing=False)
 new.colorspace_settings.name=i.colorspace_settings.name
 new.pack()
 name=i.name;i.user_remap(new);b.data.images.remove(i);new.name=name;new.filepath='//'+name
b.ops.wm.save_as_mainfile(filepath=os.path.abspath('repairkit.blend'))
b.ops.wm.open_mainfile(filepath=os.path.abspath('repairkit.blend'))
ims=[i for i in b.data.images if i.packed_file]
assert len(ims)==3
for i in ims:
 assert i.packed_file.data==Path(i.name).read_bytes()
 print(i.name,i.colorspace_settings.name,'packed OK')
