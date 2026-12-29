"""Brings SoundSource/*.wav into the game as /Game/Sounds."""
import glob, os
import unreal
folder = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SoundSource")
tasks = []
for path in glob.glob(os.path.join(folder, "*.wav")):
    task = unreal.AssetImportTask()
    task.filename = path
    task.destination_path = "/Game/Sounds"
    task.automated = True
    task.replace_existing = True
    task.save = True
    tasks.append(task)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for name in ("Drone", "Lobby", "Sneak"):
    loop = unreal.load_asset("/Game/Sounds/" + name)
    loop.set_editor_property("looping", True)
    unreal.EditorAssetLibrary.save_asset("/Game/Sounds/" + name)
unreal.log("ROOM saved=sounds %d" % len(unreal.EditorAssetLibrary.list_assets("/Game/Sounds")))
