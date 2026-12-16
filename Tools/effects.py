"""Editor-time FX assets for the garage."""
import unreal as ue

def build_effects():
    lib = ue.EditorAssetLibrary
    burst = "/Game/Shadyport/Effects/NS_Ricochet"
    if not lib.does_asset_exist(burst):
        source = ue.load_asset("/Niagara/DefaultAssets/Templates/Systems/DirectionalBurst")
        fx = ue.AssetToolsHelpers.get_asset_tools().duplicate_asset("NS_Ricochet", "/Game/Shadyport/Effects", source)
        if not fx or not lib.save_loaded_asset(fx):
            raise RuntimeError(burst)
    folder = "/Game/Shadyport/Audio"
    name = "MS_Pulse"
    if lib.does_asset_exist(folder+"/"+name):
        return
    factory = ue.get_engine_subsystem(ue.MetaSoundBuilderSubsystem)
    editor = ue.get_editor_subsystem(ue.MetaSoundEditorSubsystem)
    builder, start, done, channels, status = factory.create_source_builder("PulseBuilder")
    def check(result):
        if result != ue.MetaSoundBuilderResult.SUCCEEDED:
            raise RuntimeError(str(result))
    def node(pair):
        handle, result = pair
        check(result)
        return handle
    check(status)
    cls = ue.MetasoundFrontendClassName(namespace="UE", name="Wave Player", variant="Mono")
    player = node(builder.add_node_by_class_name(cls))
    wave = factory.create_object_meta_sound_literal(lib.load_asset(folder+"/Tap"))
    pitch = factory.create_float_meta_sound_literal(0.0)[0]
    def wire(src, dest):
        check(builder.connect_nodes(src, dest))
    def pin(key):
        return node(builder.find_node_input_by_name(player,key))
    def out(key):
        return node(builder.find_node_output_by_name(player,key))
    wire(start, pin("Play"))
    wire(node(builder.add_graph_input_node("Pulse", "WaveAsset", wave)), pin("Wave Asset"))
    wire(node(builder.add_graph_input_node("Tone", "Float", pitch)), pin("Pitch Shift"))
    wire(out("Out Mono"), channels[0])
    wire(out("On Finished"), done)
    asset, status = editor.build_to_asset(builder,"Shadyport",name,folder)
    check(status)
    if not asset or not lib.save_asset(folder+"/"+name,False):
        raise RuntimeError(name)


if __name__ == "__main__":
    build_effects()
