import pathlib, wave, struct, unreal as u
root=pathlib.Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
src=root/'Assets/Interface/HUD/SafeBase'
marks='../HitMarks/' # The knock, kill and shield break in use.
def load(name, target, cls):
    t=u.AssetImportTask()
    for k,v in dict(filename=str(src/name),destination_path='/Game/Shadyport/'+target,automated=True,save=False,replace_existing=True,replace_existing_settings=True).items():
        t.set_editor_property(k,v)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    a=u.EditorAssetLibrary.load_asset('/Game/Shadyport/'+target+'/'+pathlib.Path(name).stem)
    assert isinstance(a,cls), name
    return a
with wave.open(str(src/'Series13_Safe.wav')) as w:
    assert (w.getframerate(),w.getnchannels(),w.getsampwidth(),w.getnframes())==(48000,1,2,17280)
for name,height in ((marks+'KnockPunch.png',1024),(marks+'KillHole.png',1536),(marks+'ShieldShatter.png',1024)):
    assert struct.unpack('>IIBB',(src/name).read_bytes()[16:26])==(2048,height,8,6)
    tex=load(name,'Art/Clay/HUD',u.Texture2D)
    for k,v in dict(compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,lod_group=u.TextureGroup.TEXTUREGROUP_UI,mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,never_stream=True,srgb=True).items():
        tex.set_editor_property(k,v)
    assert u.EditorAssetLibrary.save_loaded_asset(tex,only_if_is_dirty=False)
    u.log('HUD_IMPORT_OK '+name)
if not u.SystemLibrary.parse_param(u.SystemLibrary.get_command_line(),'EstouroOnly'):
    snd=load('Series13_Safe.wav','Audio',u.SoundWave)
    snd.set_editor_property('loading_behavior',u.SoundWaveLoadingBehavior.FORCE_INLINE)
    snd.set_sound_asset_compression_type(u.SoundAssetCompressionType.PCM)
    assert snd.get_sound_asset_compression_type()==u.SoundAssetCompressionType.PCM and abs(snd.get_editor_property('duration')-.36)<.001
    assert u.EditorAssetLibrary.save_loaded_asset(snd,only_if_is_dirty=False)
    u.log('COFRE_IMPORT_OK')
