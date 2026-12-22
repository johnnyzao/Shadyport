"""Imports the loot sounds of Assets/Interface/Inventory/Audio/Loot into /Game/Shadyport/Audio/Loot."""
from pathlib import Path
import unreal as u

folder = Path(__file__).resolve().parents[1]/"Assets"/"Interface"/"Inventory"/"Audio"/"Loot"
tasks = []
for wave in sorted(folder.glob("Loot_*.wav")):
    task = u.AssetImportTask()
    task.automated = True; task.replace_existing = True; task.save = True
    task.filename = str(wave); task.destination_path = "/Game/Shadyport/Audio/Loot"
    tasks.append(task)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
done = [path for task in tasks for path in task.imported_object_paths]
if len(done) != 11:
    raise RuntimeError(f"Expected 11 sounds, imported {len(done)}")
print("IMPORTED", done)
