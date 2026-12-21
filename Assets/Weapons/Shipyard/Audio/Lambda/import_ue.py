"""UE 5.9 Python commandlet for the five Lambda sets in Doca 07."""
import base64
import json
import os
from pathlib import Path
import tempfile
import unreal as ue

root=Path(__file__).resolve().parents[5]
src=Path(os.environ["FUGA_LAMBDA_BANK"]).read_text(encoding="utf-8-sig")
bank=json.loads(src.split("=",1)[1].strip().rstrip(";"))
folder="/Game/Shadyport/Audio"
with tempfile.TemporaryDirectory(prefix="lambda-import-",dir=root/"output") as tmp:
    for number,style in enumerate(("direto","cinema","arcade","pop","neon")):
        tasks=[]
        for key,(data,_) in bank[style].items():
            if key.startswith("person_"):
                continue
            path=Path(tmp)/f"Lambda{number}_{key}.wav"
            path.write_bytes(base64.b64decode(data))
            task=ue.AssetImportTask()
            for field,value in dict(filename=str(path), destination_path=folder, automated=True,
                                     replace_existing=True, replace_existing_settings=True, save=True).items():
                task.set_editor_property(field,value)
            tasks.append(task)
        ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
        assert len(tasks)==40
        for task in tasks:
            name=Path(task.get_editor_property("filename")).stem
            wave=ue.EditorAssetLibrary.load_asset(f"{folder}/{name}")
            assert wave and wave.get_editor_property("duration")>.04,name
        ue.log(f"FUGA_LAMBDA_IMPORT {style} {len(tasks)}")
    ue.log("FUGA_LAMBDA_IMPORT PASS")
