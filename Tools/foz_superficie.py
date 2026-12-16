import unreal as ue
assets=ue.EditorAssetLibrary

def superficie(color, positions, uvs=None, shader=None, prefix="SM_Arriba_"):
    # Static, untextured surfaces with the same instanced materials as the town.
    geometry = ue.DynamicMesh()
    buf = ue.GeometryScriptSimpleMeshBuffers()
    buf.vertices = [ue.Vector(x*100,y*100,z*100) for x,y,z in positions]
    buf.triangles = [ue.IntVector(i,i+1,i+2) for i in range(0,len(positions),3)]
    if uvs is None:
        uvs = [(0,0),(0,1),(1,0)]*(len(positions)//3)
    buf.uv0 = [ue.Vector2D(u,v) for u,v in uvs]
    geometry.append_buffers_to_mesh(buf)
    geometry.set_per_face_normals()
    path = "/Game/Shadyport/Art/Foz/"+prefix+color
    if assets.does_asset_exist(path):
        surface = assets.load_asset(path)
        _,result = ue.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(
            geometry,surface,ue.GeometryScriptCopyMeshToAssetOptions(),ue.GeometryScriptMeshWriteLOD())
    else:
        opts = ue.GeometryScriptCreateNewStaticMeshAssetOptions()
        opts.enable_collision = False
        surface,result = ue.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(
            geometry,path,opts)
    if not surface or result != ue.GeometryScriptOutcomePins.SUCCESS:
        raise RuntimeError("Failed to build " + path)
    surface.set_material(0,shader or assets.load_asset("/Game/Shadyport/Art/Barro/M_"+color))
    if not assets.save_loaded_asset(surface,only_if_is_dirty=False):
        raise RuntimeError("Failed to save " + path)
    return surface
