"""Import or verify the approved FUGA weapon SoundWaves in Unreal."""

import base64
import hashlib
import io
import json
from pathlib import Path
import struct
import tempfile
import wave
import zipfile

import unreal


DESTINATION = "/Game/Shadyport/Audio"
RELOADS = {
    "01-vaga.wav": "Polpa_reload0",
    "02-brasa.wav": "Polpa_reload1",
    "03-salina.wav": "Polpa_reload2",
    "04-salina-vazio.wav": "Polpa_reload2_empty",
    "05-falesia.wav": "Polpa_reload3",
    "06-duna.wav": "Polpa_reload4",
    "07-norte.wav": "Polpa_reload5",
    "08-basalto.wav": "Polpa_reload6",
    "09-basalto-vazio.wav": "Polpa_reload6_empty",
}


def approved_reloads(root):
    reference = root / "Docs/Identidade/SomArmas"
    hashes = {}
    for line in (reference / "Direto-06.sha256").read_text(encoding="utf-8-sig").splitlines():
        digest, filename = line.split(maxsplit=1)
        hashes[filename.strip().removeprefix("*")] = digest.lower()
    if set(hashes) != RELOADS.keys():
        raise ValueError("The Direto 06 digest list must cover the nine approved WAV files")

    with zipfile.ZipFile(reference / "FUGA-Recargas-Direto.zip") as bank:
        sources = {}
        for filename, asset in RELOADS.items():
            data = bank.read(filename)
            if hashlib.sha256(data).hexdigest() != hashes[filename]:
                raise ValueError(f"Approved Direto WAV digest mismatch: {filename}")
            sources[asset] = data
    return sources


def approved_impacts(root):
    bank = root / "Docs/Identidade/Impactos02/banco.js"
    prefix = "const PARES="
    with bank.open(encoding="utf-8-sig") as source:
        pairs = next(line for line in source if line.startswith(prefix))
    polpa = json.loads(pairs[len(prefix):].strip().removesuffix(";"))["pop"]
    return {f"Polpa_{key}": base64.b64decode(entry[0], validate=True) for key, entry in polpa.items()}


def pcm(data):
    with wave.open(io.BytesIO(data), "rb") as sound:
        if sound.getparams()[:3] != (1, 2, 48_000) or sound.getnframes() == 0:
            raise ValueError("Expected non-empty mono 48 kHz, 16-bit PCM")
        return sound.readframes(sound.getnframes())


def verify_asset(asset, expected, scratch):
    name = asset.get_name()
    path = scratch / f"export-{name}.wav"
    task = unreal.AssetExportTask()
    task.object = asset
    task.exporter = unreal.SoundExporterWAV()
    task.filename = str(path)
    task.automated = True
    task.prompt = False
    task.replace_identical = True
    if not unreal.Exporter.run_asset_export_task(task):
        raise RuntimeError(f"WAV export failed for {name}")
    actual = pcm(path.read_bytes())
    if actual != expected:
        # UE 5.9's WAV exporter converts through float to write cue chunks.
        # That export step can move a 16-bit sample by one quantization step.
        max_delta = max(
            (abs(a - b) for (a,), (b,) in zip(
                struct.iter_unpack("<h", actual), struct.iter_unpack("<h", expected)
            )),
            default=0,
        )
        if len(actual) != len(expected) or max_delta > 1:
            raise RuntimeError(
                f"PCM differs for {name}: frames {len(actual)//2}/{len(expected)//2}, "
                f"max absolute difference {max_delta}"
            )
    if asset.get_sound_asset_compression_type() != unreal.SoundAssetCompressionType.PCM:
        raise RuntimeError(f"Expected lossless runtime PCM for {name}")
    if asset.get_editor_property("loading_behavior") != unreal.SoundWaveLoadingBehavior.FORCE_INLINE:
        raise RuntimeError(f"Expected inline audio for {name}")
    if asset.get_editor_property("pitch") != 1.0 or asset.get_editor_property("volume") != 1.0:
        raise RuntimeError(f"Expected neutral asset pitch and volume for {name}")
    unreal.log(f"FUGA_DIRETO_PCM {name} sha256={hashlib.sha256(expected).hexdigest()}")


def import_polpa():
    root = Path(__file__).resolve().parents[5]
    flags = unreal.SystemLibrary.get_command_line().lower().split()
    verify_only = "-fugaverifyweaponaudio" in flags
    sources = approved_reloads(root)
    if "-fugaincludepolpaimpacts" in flags:
        sources.update(approved_impacts(root))
    samples = {name: pcm(data) for name, data in sources.items()}

    output = root / "output"
    output.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="weapon-audio-", dir=output) as temp:
        scratch = Path(temp)
        if not verify_only:
            tasks = []
            for name, data in sources.items():
                path = scratch / f"{name}.wav"
                path.write_bytes(data)
                task = unreal.AssetImportTask()
                task.filename = str(path)
                task.destination_path = DESTINATION
                task.automated = True
                task.replace_existing = True
                task.save = False
                tasks.append(task)
            unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
            for name, task in zip(sources, tasks):
                if f"{DESTINATION}/{name}.{name}" not in task.imported_object_paths:
                    raise RuntimeError(f"Import failed for {name}")

        assets = []
        for name, expected in samples.items():
            asset = unreal.EditorAssetLibrary.load_asset(f"{DESTINATION}/{name}")
            if not isinstance(asset, unreal.SoundWave):
                raise RuntimeError(f"Missing SoundWave {name}")
            if not verify_only:
                asset.set_sound_asset_compression_type(unreal.SoundAssetCompressionType.PCM)
                asset.set_editor_property("loading_behavior", unreal.SoundWaveLoadingBehavior.FORCE_INLINE)
                asset.set_editor_property("pitch", 1.0)
                asset.set_editor_property("volume", 1.0)
            verify_asset(asset, expected, scratch)
            assets.append(asset)
        if not verify_only:
            for asset in assets:
                if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
                    raise RuntimeError(f"Unable to save SoundWave {asset.get_name()}")
    unreal.log(f"FUGA_DIRETO_PCM PASS {len(sources)} verify_only={verify_only}")


import_polpa()
