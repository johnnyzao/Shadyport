"""Import the approved Polpa impacts and the recorded reloads into Unreal."""

import base64
import json
import os
from pathlib import Path
import tempfile

import unreal


def import_polpa():
    root = Path(__file__).resolve().parents[5]
    reloads = Path(os.environ["FUGA_POLPA_WAV"]).resolve(strict=True)
    bank = root / "Docs/Identidade/Impactos02/banco.js"
    prefix = "const PARES="
    with bank.open(encoding="utf-8-sig") as source:
        pairs = next(line for line in source if line.startswith(prefix))
    polpa = json.loads(pairs[len(prefix):].strip().removesuffix(";"))["pop"]
    destination = "/Game/Fuga/Audio"
    reload_names = [f"Polpa_reload{index}" for index in range(7)]
    reload_names.extend(("Polpa_reload2_empty", "Polpa_reload6_empty"))
    files = [(reloads / f"{name}.wav").resolve(strict=True) for name in reload_names]

    with tempfile.TemporaryDirectory(prefix="impacts-", dir=reloads.parent) as tmp:
        for zone in ("head", "body"):
            for take in (0, 1):
                key = f"{zone}_{take}"
                path = Path(tmp) / f"Polpa_{key}.wav"
                path.write_bytes(base64.b64decode(polpa[key][0], validate=True))
                files.append(path)

        tasks = []
        for path in files:
            task = unreal.AssetImportTask()
            task.filename = str(path)
            task.destination_path = destination
            task.automated = True
            task.replace_existing = True
            task.save = True
            tasks.append(task)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

        for path, task in zip(files, tasks):
            asset_path = f"{destination}/{path.stem}.{path.stem}"
            if asset_path not in task.imported_object_paths:
                raise RuntimeError(f"Import failed for {path.name}")
            wave = unreal.EditorAssetLibrary.load_asset(asset_path)
            if not isinstance(wave, unreal.SoundWave) or wave.duration <= 0:
                raise RuntimeError(f"Invalid SoundWave {asset_path}")
            unreal.log(f"FUGA_POLPA {path.stem} {wave.duration:.3f}s")
    unreal.log(f"FUGA_POLPA_IMPORT PASS {len(files)}")


import_polpa()
