"""UE 5.9 Python commandlet. Import the Direct take for the optional Doca 07 dummy."""
import base64
import json
import os
from pathlib import Path
import tempfile
import unreal as ue

root = Path(__file__).resolve().parents[1]
bank = Path(os.environ["SHADYPORT_ECOS_BANK"]).read_text(encoding="utf-8-sig")
clips = json.loads(bank.split("=", 1)[1].strip().rstrip(";"))["direto"]
folder = "/Game/Shadyport/Audio"
with tempfile.TemporaryDirectory(prefix="ecos-audio-", dir=root / "output") as tmp:
    tasks = []
    for key in ["head_0", "head_1", "body_0", "body_1"] + [f"reload{i}_0" for i in range(7)]:
        path = Path(tmp) / f"Echoes_{key}.wav"
        path.write_bytes(base64.b64decode(clips[key][0]))
        task = ue.AssetImportTask()
        for field, value in dict(filename=str(path), destination_path=folder, automated=True,
                                 replace_existing=True, replace_existing_settings=True, save=True).items():
            task.set_editor_property(field, value)
        tasks.append(task)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for task in tasks:
        name = Path(task.get_editor_property("filename")).stem
        wave = ue.EditorAssetLibrary.load_asset(f"{folder}/{name}")
        assert wave and wave.get_editor_property("duration") > .04, name
        ue.log(f"SHADYPORT_ECOS_AUDIO {name} {wave.get_editor_property('duration')}")
