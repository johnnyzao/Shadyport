"""Generate and import only the original Doca 08 vehicle sounds in Unreal."""
import math
import random
import struct
import wave
from pathlib import Path

import unreal as ue


def build(name, duration, loop=False):
    rng = random.Random(808)
    samples = bytearray()
    bass = mid = phase = 0.0
    for i in range(round(44100 * duration)):
        t = i / 44100
        noise = rng.uniform(-1, 1)
        bass += .021 * (noise - bass)
        mid += .21 * (noise - mid)
        if name == "GT_Skid":
            phase += math.tau / 44100 * (858 + 49 * math.sin(t * math.tau * 6) + 360 * bass)
            v = .36 * math.sin(phase) + .17 * math.sin(phase * 1.98) + 1.3 * (mid - bass)
        elif name == "GT_Landing":
            v = 2.4 * bass * math.exp(-10*t)
            for delay in (0, .079):
                a = t - delay
                if a >= 0:
                    v += (.74 * math.sin(math.tau * a * (85 - 34*a)) + .6*mid) * math.exp(-20*a)
        else:
            v = (4*bass + .9*mid + .54*math.sin(math.tau*61*t)) * math.exp(-8*t)
            for delay, freq in ((0, 382), (.022, 207), (.068, 739), (.137, 240)):
                a = t - delay
                if a >= 0:
                    v += (.26 * math.sin(math.tau*freq*a) + .75 * noise) * math.exp(-29*a)
        env = min(1, t*450, (duration-t)*170)
        samples.extend(struct.pack("<h", round(29200 * math.tanh(v) * env)))
    path = Path(__file__).resolve().parents[1] / "Assets/Veiculos/Audio" / (name + ".wav")
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "wb") as stream:
        stream.setparams((1, 2, 44100, 0, "NONE", "not compressed"))
        stream.writeframes(samples)
    job = ue.AssetImportTask()
    job.automated = job.replace_existing = True
    job.filename = str(path)
    job.destination_path = "/Game/Shadyport/Audio"
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([job])
    sound = ue.load_asset(job.destination_path + "/" + name)
    sound.set_editor_property("looping", loop)
    if not ue.EditorAssetLibrary.save_loaded_asset(sound, False):
        raise RuntimeError(name)
    ue.log("SHADYPORT_TRACK_AUDIO " + name)


build("GT_Skid", 1.5, True)
build("GT_Landing", .48)
build("GT_Crash", .77)
