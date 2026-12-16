"""Generate and import the original Barro mate sound cues."""

import math
import random
import struct
import wave
from pathlib import Path

RATE = 44100
ROOT = Path(__file__).resolve().parents[1]
CUES = {
    "SFX_MenuMove": (.10, .45),
    "SFX_MenuConfirm": (.21, .66),
    "SFX_CaseThrow": (.24, .60),
    "SFX_CaseCatch": (.29, .72),
    "SFX_CaseBounce": (.30, .67),
    "SFX_Harbour": (6.0, .39),
}


def tap(t, frequency, decay, partials):
    if t < 0:
        return 0
    body = sum(weight * math.sin(math.tau * frequency * ratio * t)
               * math.exp(-decay * (1 + index * .35) * t)
               for index, (ratio, weight) in enumerate(partials))
    return min(1, t * 490) * body


CLAY = ((1, .74), (1.66, .22), (2.91, .12))
WOOD = ((1, .76), (2.08, .27), (3.4, .11))
METAL = ((1, .51), (2.76, .27), (4.11, .13))


def render_cue(name, count):
    rng = random.Random(name)
    if name == "SFX_Harbour":
        # Warm the filter with the same noise period to avoid a loop seam.
        noise = [rng.uniform(-1, 1) for _ in range(count)]
        low = wash = 0.0
        for sample in noise[-2048:]:
            low += .24 * (sample - low)
            wash += .012 * (low - wash)
        for i, sample in enumerate(noise):
            low += .24 * (sample - low)
            wash += .012 * (low - wash)
            angle = math.tau * i / count
            swell = .25 + .24 * (1 + math.cos(angle)) / 2 + .33 * (1 + math.sin(3 * angle)) / 2
            yield swell * (.55 * low + 1.8 * wash)
        return

    low = 0.0
    for i in range(count):
        t = i / RATE
        noise = rng.uniform(-1, 1)
        low += .14 * (noise - low)
        if name == "SFX_MenuMove":
            value = tap(t, 542, 49, CLAY) + .16 * low * math.exp(-125 * t)
        elif name == "SFX_MenuConfirm":
            value = .79 * tap(t, 395, 36, WOOD) + .57 * tap(t - .062, 601, 30, CLAY)
        elif name == "SFX_CaseThrow":
            cloth = .84 * low * math.sin(math.pi * i / count) ** 2
            value = cloth + .42 * tap(t, 183, 41, WOOD) + .13 * tap(t - .046, 359, 24, CLAY)
        elif name == "SFX_CaseCatch":
            value = (.72 * tap(t, 136, 27, WOOD) + .6 * tap(t - .049, 324, 58, METAL)
                     + .21 * tap(t - .068, 491, 34, CLAY) + .39 * low * math.exp(-42 * t))
        else:
            value = (.8 * tap(t, 204, 19, METAL) + .30 * tap(t, 105, 30, WOOD)
                     + .58 * low * math.exp(-35 * t) + .24 * tap(t - .105, 127, 26, WOOD))
        yield value * min(1, i / 90, (count - 1 - i) / 490)


def source_file(name):
    if name.startswith("SFX_Menu"):
        family = "Interface"
    elif name == "SFX_Harbour":
        family = "Ambientes/Foz"
    else:
        family = "Partilhados"
    return ROOT / "Assets" / family / "Audio" / f"{name}.wav"


def generate(folder=None):
    result = []
    for name, (duration, peak) in CUES.items():
        samples = list(render_cue(name, round(RATE * duration)))
        gain = 32767 * peak / max(map(abs, samples))
        path = source_file(name) if folder is None else Path(folder) / f"{name}.wav"
        path.parent.mkdir(parents=True, exist_ok=True)
        with wave.open(str(path), "wb") as file:
            file.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
            file.writeframes(struct.pack(f"<{len(samples)}h", *(round(gain * value) for value in samples)))
        result.append(path)
    return result


def import_cues(paths, ue):
    directory = "/Game/Shadyport/Audio"
    tasks = []
    for path in paths:
        task = ue.AssetImportTask()
        for key, value in dict(filename=str(path), destination_path=directory,
                               automated=True, replace_existing=True, save=False).items():
            task.set_editor_property(key, value)
        tasks.append(task)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for path in paths:
        asset = ue.EditorAssetLibrary.load_asset(f"{directory}/{path.stem}")
        if not isinstance(asset, ue.SoundWave):
            raise RuntimeError(f"Unable to import {path}")
        asset.set_editor_property("looping", path.stem == "SFX_Harbour")
        if not ue.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
            raise RuntimeError(f"Unable to save {path.stem}")
        ue.log(f"SHADYPORT_SFX_IMPORT OK {asset.get_path_name()}")


if __name__ == "__main__":
    paths = generate()
    try:
        import unreal
    except ModuleNotFoundError:
        print(f"Generated {len(paths)} original sound cues")
    else:
        import_cues(paths, unreal)
