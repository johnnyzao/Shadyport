"""Imports the inventory transfer click (Assets/Interface/Inventario/Audio/InventoryTransfer.wav)."""
from pathlib import Path
import unreal as u
src=Path(__file__).resolve().parents[1]/"Assets"/"Interface"/"Inventario"/"Audio"/"InventoryTransfer.wav"
task=u.AssetImportTask()
task.automated=True; task.replace_existing=True; task.save=True
task.filename=str(src); task.destination_path="/Game/Shadyport/Audio"
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
print("IMPORTED", task.imported_object_paths)
