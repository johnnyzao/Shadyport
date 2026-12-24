"""Build exact PCM sums from the approved stems, or import/verify them in Unreal 5.9."""
from array import array
import hashlib
import io
from pathlib import Path
import re
import tempfile
import wave
import zipfile

try:
    import unreal as ue
except ImportError:
    ue = None

ROOT = (Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
        if ue else Path(__file__).resolve().parents[2])
BANK = ROOT / "Assets/Shared/Audio/Movement12"
DEST = "/Game/Shadyport/Audio/Movement12"
APPROVED = "13c83b0958ea3736f35037691071374953c7f4d5eb8bcf9e0bd97bfd987f287d"
EVENTS = (
    ("Walk", "andar", 230), ("Run", "correr", 200), ("Crouch", "baixo", 240),
    ("Jump", "salto", 340), ("Land", "queda", 440),
    ("Equip", "troca", 360), ("Pack", "mochila", 330), ("Stop", "travar", 270),
)
CUES = {
    f"M12_{event}_{surface}_{take}": (f"{gesture}-{floor}-{take}", ms * 24)
    for event, gesture, ms in EVENTS
    for surface, floor in (("Hard", "duro"), ("Sand", "areia"))
    for take in range(1, 5)
}
# Pack was replaced on 24 December 2026 and no longer comes from the archive of layers.
for name in [name for name in CUES if "_Pack_" in name]:
    with wave.open(str(BANK / f"{name}.wav"), "rb") as clip:
        CUES[name] = (None, clip.getnframes())


def read_pcm(stream, count):
    with wave.open(stream, "rb") as wav:
        if wav.getparams()[:4] != (1, 2, 24000, count):
            raise ValueError(f"Unexpected format: {wav.getparams()}")
        samples = array("h", wav.readframes(count))
        if len(samples) != count or not any(samples):
            raise ValueError("Empty or truncated cue")
        return samples


def build(approved):
    """No normalisation, playback gain, resampling, padding or truncation."""
    if hashlib.sha256(approved.read_bytes()).hexdigest() != APPROVED:
        raise ValueError("The selection differs from the approved archive")
    BANK.mkdir(parents=True, exist_ok=True)
    lines = []
    with zipfile.ZipFile(approved) as archive:
        for name, (key, count) in CUES.items():
            if key is None:
                lines.append(f"{hashlib.sha256((BANK / f'{name}.wav').read_bytes()).hexdigest()}  {name}.wav")
                continue
            tracks = []
            for layer in ("sola", "roupa", "equipamento"):
                path = f"{layer}/{key}.wav"
                if path in archive.namelist():
                    tracks.append(read_pcm(io.BytesIO(archive.read(path)), count))
            # array('h') rejects out-of-range values instead of silently clipping.
            mix = array("h", map(sum, zip(*tracks)))
            if len(mix) != count or mix[0] or mix[-1]:
                raise ValueError(f"Invalid edges or duration: {name}")
            file = BANK / f"{name}.wav"
            with wave.open(str(file), "wb") as out:
                out.setparams((1, 2, 24000, count, "NONE", "not compressed"))
                out.writeframes(mix.tobytes())
            lines.append(f"{hashlib.sha256(file.read_bytes()).hexdigest()}  {file.name}")
    (BANK / "SHA256SUMS").write_bytes(("\n".join(sorted(lines)) + "\n").encode("ascii"))


def originals():
    files = {path.stem: path for path in BANK.glob("*.wav")}
    if set(files) != set(CUES):
        raise ValueError(f"Unexpected or missing cues: {set(files) ^ set(CUES)}")
    hashes = (BANK / "SHA256SUMS").read_text(encoding="ascii").splitlines()
    actual = sorted(f"{hashlib.sha256(f.read_bytes()).hexdigest()}  {f.name}" for f in files.values())
    if sorted(hashes) != actual:
        raise ValueError("Source WAV digest mismatch")
    return {name: read_pcm(str(files[name]), count) for name, (_, count) in CUES.items()}


def verify(sound, expected, folder):
    if not isinstance(sound, ue.SoundWave):
        raise TypeError("Expected SoundWave")
    name = sound.get_name()
    properties = {"looping": False, "volume": 1.0, "pitch": 1.0,
                  "loading_behavior": ue.SoundWaveLoadingBehavior.FORCE_INLINE}
    for key, value in properties.items():
        if sound.get_editor_property(key) != value:
            raise ValueError(f"{name}: {key}")
    if sound.get_sound_asset_compression_type() != ue.SoundAssetCompressionType.PCM:
        raise ValueError(f"{name}: expected PCM")
    path = folder / f"{name}.wav"
    # UE compares the export against this path before writing it.
    path.touch()
    task = ue.AssetExportTask()
    task.replace_identical = True
    task.object = sound
    task.exporter = ue.SoundExporterWAV()
    task.filename = str(path)
    task.automated = True
    task.prompt = False
    if not ue.Exporter.run_asset_export_task(task):
        raise RuntimeError(f"Cannot export {name}")
    actual = read_pcm(str(path), len(expected))
    # SoundExporterWAV converts via float. Match the one-LSB bound in import_support.py.
    delta = max(abs(a - b) for a, b in zip(expected, actual))
    if delta > 1:
        raise ValueError(f"{name}: PCM delta {delta}")
    return delta, sum(a != b for a, b in zip(expected, actual))


def run_unreal():
    expected = originals()
    verify_only = "-shadyportverifymovimento12" in ue.SystemLibrary.get_command_line().lower()
    # -only=M12_Pack touches the names that start like that. Every asset is still verified.
    only = re.search(r"-only=(\w+)", ue.SystemLibrary.get_command_line())
    chosen = [name for name in CUES if not only or name.startswith(only[1])]
    if not verify_only:
        tasks = []
        for name in chosen:
            task = ue.AssetImportTask()
            task.filename = str(BANK / f"{name}.wav")
            task.destination_path = DEST
            task.automated = task.replace_existing = True
            task.save = False
            tasks.append(task)
        ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
        for task, name in zip(tasks, chosen):
            if f"{DEST}/{name}.{name}" not in task.imported_object_paths:
                raise RuntimeError(f"Import failed: {name}")
    assets = []
    max_delta = changed = 0
    (ROOT / "output").mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=ROOT / "output", prefix="movimento12-pcm-") as temp:
        for name, samples in expected.items():
            sound = ue.EditorAssetLibrary.load_asset(f"{DEST}/{name}")
            if not verify_only and name in chosen:
                sound.set_editor_property("looping", False)
                sound.set_editor_property("volume", 1.0)
                sound.set_editor_property("pitch", 1.0)
                sound.set_sound_asset_compression_type(ue.SoundAssetCompressionType.PCM)
                sound.set_editor_property("loading_behavior", ue.SoundWaveLoadingBehavior.FORCE_INLINE)
            delta, differences = verify(sound, samples, Path(temp))
            max_delta = max(delta, max_delta)
            changed += differences
            assets.append(sound)
    if not verify_only:
        for sound in assets:
            if sound.get_name() in chosen and not ue.EditorAssetLibrary.save_loaded_asset(sound, only_if_is_dirty=False):
                raise RuntimeError(f"Cannot save {sound.get_name()}")
    ue.log(f"MOVIMENTO12 PASS count={len(assets)} verify_only={verify_only} "
           f"samples={sum(map(len, expected.values()))} max_delta={max_delta} changed={changed}")


if ue:
    run_unreal()
elif __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, help="Path to the approved selecao.zip")
    options = parser.parse_args()
    if options.build:
        build(options.build)
    pcm = originals()
    print(f"MOVIMENTO12 WAV PASS count={len(pcm)} samples={sum(map(len, pcm.values()))}")
