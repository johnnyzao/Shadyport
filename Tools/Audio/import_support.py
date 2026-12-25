"""Import only the support bank (-ShadyportCocaine imports the two sniff takes). Run in UE with -ShadyportVerifySupport to check disk assets."""
from pathlib import Path
import tempfile
import wave
import unreal as ue

ROOT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
BANK = ROOT / "Assets/Shared/Audio/SupportV2"
DEST = "/Game/Shadyport/Audio"
NAMES = """Equip Hurt Hurt2 Hurt3 Hurt4 Step1 Step2 Step3 Step4 Jump Land GT_Crash GT_Landing
GT_Wreck GT_Glass GT_Metal GT_Skid EngineLoop Horn Siren SFX_Harbour CatchBag
SFX_CaseThrow SFX_CaseCatch SFX_CaseBounce Tap SFX_MenuMove SFX_MenuConfirm Ping Chime""".split()
LOOPS = {"GT_Skid", "EngineLoop", "SFX_Harbour"}


REPLACEMENTS = set("""GT_Crash GT_Landing GT_Skid EngineLoop Horn Siren SFX_Harbour
CatchBag SFX_CaseThrow SFX_CaseCatch SFX_CaseBounce SFX_MenuMove SFX_MenuConfirm Ping Chime""".split())


MATERIALS11 = "-shadyportmaterials11" in ue.SystemLibrary.get_command_line().lower()
V3 = "-shadyportsupportv3" in ue.SystemLibrary.get_command_line().lower()
LAMPS = "-shadyportcarlamps" in ue.SystemLibrary.get_command_line().lower()
TYRES = "-shadyportcartyres" in ue.SystemLibrary.get_command_line().lower()
PANELS = TYRES or "-shadyportcarpanels" in ue.SystemLibrary.get_command_line().lower()
BIKES = "-bikemotors" in ue.SystemLibrary.get_command_line().lower()
MOTORS = BIKES or "-fleetmotors" in ue.SystemLibrary.get_command_line().lower()
RIVET = "-shadyportrivet" in ue.SystemLibrary.get_command_line().lower()
GESTURE = "-shadyportweapongesture" in ue.SystemLibrary.get_command_line().lower()
CONSUMABLES = "-shadyportconsumables" in ue.SystemLibrary.get_command_line().lower()
COCAINE = "-shadyportcocaine" in ue.SystemLibrary.get_command_line().lower()
SCREWDRIVER = "-shadyportscrewdriver" in ue.SystemLibrary.get_command_line().lower()
FURNITURE = "-shadyportfurniture" in ue.SystemLibrary.get_command_line().lower()
KNOCK_KILL = "-shadyportknockkill" in ue.SystemLibrary.get_command_line().lower()
HIT_TAKEN = "-shadyporthittaken" in ue.SystemLibrary.get_command_line().lower()
FOOTSTEPS = "-shadyportfootsteps" in ue.SystemLibrary.get_command_line().lower()
SWAP = "-shadyportweaponswap" in ue.SystemLibrary.get_command_line().lower()
UNLOCK = "-shadyportunlock" in ue.SystemLibrary.get_command_line().lower()
LOOT_DRAG = "-shadyportlootdrag" in ue.SystemLibrary.get_command_line().lower()
GLASS = "-shadyportglass" in ue.SystemLibrary.get_command_line().lower()
GRENADES = "-shadyportgrenades" in ue.SystemLibrary.get_command_line().lower()
if FOOTSTEPS:
    # Same names and take count as ShadyportFootAudio.cpp.
    BANK = BANK.with_name("Movement13")
    NAMES = [f"M13_{cue}_{floor}_{i}" for cue in ("Run", "Sprint", "Crouch", "Jump", "Land", "Stop")
             for floor in ("Hard", "Sand") for i in range(1, 11)]
elif SWAP:
    # Same names and take count as ShadyportFootAudio.cpp.
    BANK = BANK.with_name("WeaponSwap")
    NAMES = [f"Swap_Key_{i}" for i in range(1, 5)]
elif UNLOCK:
    # Same names and take counts as Play in ShadyportUnlock.cpp.
    BANK = BANK.with_name("Unlock")
    NAMES = [f"Unlock_{cue}_{i}" for cue, count in (("Pin", 4), ("Snap", 3), ("Open", 3)) for i in range(1, count+1)]
elif LOOT_DRAG:
    # Same names as Cue in ShadyportShelfSweep.cpp.
    BANK = BANK.with_name("LootDrag")
    NAMES = ["LootDrag_Notes", "LootDrag_Notes_Close", "LootDrag_Gold", "LootDrag_Gold_Close"]
elif GLASS:
    # Same names and take count as SoundGlass in ShadyportFieldCache.cpp.
    BANK = BANK.with_name("Glass")
    NAMES = [f"Glass_{cue}_{i}" for cue in ("Crack", "Break") for i in range(1, 4)]
elif GRENADES:
    # Same names and take counts as Cues in ShadyportCaldera.cpp.
    BANK = ROOT / "Assets/Grenades/Caldera/Audio/Throw"
    counts = {"Pin": 3, "Throw": 3, "Mist_Bounce": 3, "Tremor_Bounce": 3, "Glare_Bounce": 3, "Kelp_Bounce": 3,
              "Mist": 2, "Tremor": 3, "Glare": 3, "Kelp": 2}
    NAMES = [f"S_{cue}_{i}" for cue, count in counts.items() for i in range(1, count+1)]
elif KNOCK_KILL:
    # Same names as ShadyportHitFeedback.cpp. The only stereo bank.
    BANK = BANK.with_name("KnockKill")
    NAMES = [f"Series13_{cue}_{v}" for cue in ("Knock", "Kill") for v in "AB"]
elif HIT_TAKEN:
    # Same names as LoadRig in ShadyportRig.cpp.
    BANK = BANK.with_name("HitTaken")
    NAMES = ["Hurt_Bone", "Hurt_Vest", "Hurt_Punch"]
elif FURNITURE:
    BANK = BANK.with_name("Furniture")
    NAMES = ["Drawer_A", "Drawer_B"]
elif GESTURE:
    BANK = BANK.with_name("WeaponGesture")
    NAMES = [f"{item}_{v}" for item in ("RepairKit_60", "RepairKit_65", "Vest_20") for v in "ABC"] + ["Cocaine_32_A", "Cocaine_32_B"]
elif CONSUMABLES:
    BANK = BANK.with_name("Consumables")
    NAMES = [f"{item}_{v}" for item in ("Plate_20", "Kit_50", "Kit_55", "Pills_20", "Pills_25", "Drink_25", "Syringe_40") for v in "ABC"]
elif SCREWDRIVER:
    BANK = BANK.with_name("Screwdriver")
    NAMES = [f"RepairKit_{d}_{v}" for d in (60, 65) for v in "ABC"]
elif COCAINE:
    BANK = BANK.with_name("Cocaine")
    NAMES = ["Cocaine_32_A", "Cocaine_32_B"]
elif MOTORS:
    BANK = ROOT / "Assets/Vehicles/Audio" / ("Motorbikes" if BIKES else "Engines")
    models = ("Wind_RS", "Spark_600") if BIKES else ("Auroch_Sturm",)
    NAMES = [f"{model}_{cue}" for model in models for cue in ("Start", "Idle", "Torque", "Bass", "Exhaust", "Intake", "Shift")]
    LOOPS = {name for name in NAMES if not name.endswith("_Start")}
elif RIVET:
    BANK = ROOT / "Assets/Vehicles/Audio/Rivet"
    NAMES = ["Engine", "Road", "Slip"]
    LOOPS = set(NAMES)
elif MATERIALS11:
    BANK = BANK.with_name("Materials11")
    counts = {"Metal": 3, "Panel": 4, "Wood": 3, "Brick": 3, "Stone": 3, "Lamp": 4}
    NAMES = [f"{stem}{i}" for stem, count in counts.items() for i in range(1, count+1)]
elif PANELS:
    BANK = ROOT / "Assets/Vehicles/Audio/PanelsV4"
    NAMES = [f"{material}{i}" for material in (("Tyre",) if TYRES else ("Glass", "Panel")) for i in range(1, 5)]
elif LAMPS:
    BANK = ROOT / "Assets/Vehicles/Audio/HeadlightsV1"
    NAMES = [f"Lamp{i}" for i in range(1, 5)]
elif V3:
    BANK = BANK.with_name("SupportV3")
    NAMES = "Step1 Step2 Step3 Step4 Hard1 Hard2 Hard3 Hard4 Purchase".split()


def destination(name):
    if FOOTSTEPS:
        return DEST + "/Movement13"
    if SWAP:
        return DEST + "/WeaponSwap"
    if UNLOCK:
        return DEST + "/Unlock"
    if LOOT_DRAG:
        return DEST + "/LootDrag"
    if GLASS:
        return DEST + "/Glass"
    if GRENADES:
        return "/Game/Shadyport/Caldera"
    if KNOCK_KILL:
        return DEST + '/KnockKill'
    if HIT_TAKEN:
        return DEST + '/HitTaken'
    if FURNITURE:
        return DEST + '/Furniture'
    if GESTURE:
        return DEST + '/WeaponGesture'
    if CONSUMABLES:
        return DEST + '/Consumables'
    if SCREWDRIVER:
        return DEST + '/Screwdriver'
    if COCAINE:
        return DEST + "/Cocaine"
    if MOTORS:
        return DEST + "/Engines"
    if RIVET:
        return DEST + "/Rivet"
    if MATERIALS11:
        return DEST + "/Materials11"
    if LAMPS:
        return DEST + "/HeadlightsV1"
    if PANELS:
        return DEST + "/PanelsV4"
    if V3:
        return DEST + "/SupportV3"
    # Keep old packages available to running sessions. Tap is referenced directly by MS_Pulse.
    return DEST + "/SupportV2" if name in REPLACEMENTS else DEST


def pcm(path):
    with wave.open(str(path), "rb") as stream:
        channels = 2 if KNOCK_KILL else 1
        if stream.getparams()[:3] != (channels, 2, 48000) or not stream.getnframes():
            raise ValueError(f"Expected {channels} channel PCM16/48 kHz: {path}")
        data = stream.readframes(stream.getnframes())
        if len(data) != 2 * channels * stream.getnframes() or not any(data):
            raise ValueError(f"Truncated or empty: {path}")
        return memoryview(data).cast("h")


def verify(sound, expected, folder):
    name = sound.get_name()
    task = ue.AssetExportTask()
    task.object = sound
    task.exporter = ue.SoundExporterWAV()
    path = folder / (name + ".wav")
    task.filename = str(path)
    task.automated = True
    task.prompt = False
    if not ue.Exporter.run_asset_export_task(task):
        raise RuntimeError(f"Export failed: {name}")
    actual = pcm(path)
    # UE 5.9 converts through float on WAV export.
    if len(actual) != len(expected) or any(abs(a-b) > 1 for a,b in zip(actual, expected)):
        raise ValueError(f"PCM mismatch: {name}")
    if sound.get_editor_property("looping") != (name in LOOPS):
        raise ValueError(f"Loop mismatch: {name}")
    if any(sound.get_editor_property(key) != 1.0 for key in ("pitch", "volume")):
        raise ValueError(f"Unexpected gain or pitch: {name}")


def run():
    verify_only = "-shadyportverifysupport" in ue.SystemLibrary.get_command_line().lower()
    files = {path.stem: path for path in BANK.glob("*.wav") if not (MOTORS and path.stem.endswith("_Power"))}
    if PANELS and not MATERIALS11:
        files = {k: v for k, v in files.items() if k.startswith("Tyre") == TYRES}
    if set(files) != set(NAMES):
        raise ValueError(f"Unexpected or missing cues: {set(files) ^ set(NAMES)}")
    expected = {name: pcm(path) for name, path in files.items()}
    (ROOT / "output").mkdir(exist_ok=True)
    pending = []
    if not verify_only:
        with tempfile.TemporaryDirectory(dir=ROOT / "output", prefix="apoio-existing-") as temp:
            for name in NAMES:
                path = f"{destination(name)}/{name}"
                if ue.EditorAssetLibrary.does_asset_exist(path):
                    try:
                        verify(ue.EditorAssetLibrary.load_asset(path), expected[name], Path(temp))
                        continue
                    except ValueError:
                        pass
                pending.append(name)
        tasks = []
        for name in pending:
            task = ue.AssetImportTask()
            task.filename = str(files[name])
            task.destination_path = destination(name)
            task.automated = task.replace_existing = True
            task.save = False
            tasks.append(task)
        ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
        for task, name in zip(tasks, pending):
            if f"{destination(name)}/{name}.{name}" not in task.imported_object_paths:
                raise RuntimeError(f"Import failed: {name}")
    assets = []
    with tempfile.TemporaryDirectory(dir=ROOT / "output", prefix="apoio-pcm-") as temp:
        for name in NAMES:
            sound = ue.EditorAssetLibrary.load_asset(f"{destination(name)}/{name}")
            if not isinstance(sound, ue.SoundWave):
                raise TypeError(name)
            if name in pending:
                sound.set_editor_property("looping", name in LOOPS)
                sound.set_editor_property("volume", 1.0)
                sound.set_editor_property("pitch", 1.0)
                if MOTORS or RIVET or name not in LOOPS:
                    sound.set_sound_asset_compression_type(ue.SoundAssetCompressionType.PCM)
                    sound.set_editor_property("loading_behavior", ue.SoundWaveLoadingBehavior.FORCE_INLINE)
            verify(sound, expected[name], Path(temp))
            assets.append(sound)
    if not verify_only:
        for sound in assets:
            if sound.get_name() in pending and not ue.EditorAssetLibrary.save_loaded_asset(sound, only_if_is_dirty=False):
                raise RuntimeError(sound.get_name())
    ue.log(f"APOIO_PCM PASS count={len(assets)} verify_only={verify_only}")


run()
