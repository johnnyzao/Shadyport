"""Original seamless motor, handoff and ferry tones."""
import math, struct, wave
from pathlib import Path
import unreal as u
def build():
    for name,length in (("EngineLoop",1),("Siren",1.3),("Horn",1.5),("CatchBag",.38)):
        data=bytearray()
        for i in range(round(44100*length)):
            t=i/44100
            def osc(h):return math.sin(math.tau*t*h)
            if name=="EngineLoop":
                phase=math.tau*t*48+.15*osc(8)
                value=.55*math.sin(phase)+.27*math.sin(phase*2)+.16*math.sin(phase*4)+.09*osc(239)+.05*osc(406)
            elif name=="Siren":
                value=.56*math.sin(math.tau*t*580+43*osc(2))*(.6+.4*osc(3))
            elif name=="Horn":
                value=.32*osc(110)+.34*osc(147)+.15*osc(221)+.12*osc(293)
            else:
                value=(osc(490)+osc(251))*math.exp(-44*t)+.64*osc(968)*math.exp(-28*abs(t-.12))
            env=1 if name=="EngineLoop" else min(1,t*120,(length-t)*8)
            data+=struct.pack("<h",int(24000*math.tanh(value)*env))
        folder = "Partilhados" if name == "CatchBag" else "Veiculos"
        dest = Path(__file__).resolve().parents[1] / "Assets" / folder / "Audio" / (name + ".wav")
        dest.parent.mkdir(parents=True, exist_ok=True)
        with wave.open(str(dest),"wb") as file:
            file.setparams((1,2,44100,0,"NONE","not compressed"))
            file.writeframes(data)
        task=u.AssetImportTask()
        task.automated=True
        task.replace_existing=True
        task.filename=str(dest)
        task.destination_path="/Game/Shadyport/Audio"
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        sound=u.load_asset(task.destination_path+"/"+name)
        sound.set_editor_property("looping",name=="EngineLoop")
        u.EditorAssetLibrary.save_loaded_asset(sound,False)
if __name__=="__main__":build()
