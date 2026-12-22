"""Check the development layout and the source paths recorded by Unreal 5.9."""
from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "Assets"
MODULE = ROOT / "Source/Shadyport"
# AssetImportData stores the source filename in a JSON tag in the package.
SOURCE = re.compile(rb'"RelativeFilename"\s*:\s*"([^"]+)"')


class ProjectLayout(unittest.TestCase):
    def test_editor_launches(self):
        # A manifest check alone does not protect the interval before DLL load.
        for folder in ("Tests", "Tools"):
            for path in (ROOT / folder).rglob("*"):
                if path.suffix not in (".ps1", ".py") or path == Path(__file__).resolve():
                    continue
                relative = path.relative_to(ROOT).as_posix()
                if relative in ("Tools/Invoke-ShadyportEditor.ps1", "Tests/shadyport_editor.py",
                                "Tools/Caldera/Caldera.ps1", "Tests/ShadyportLaunch.ps1"):
                    continue
                source = path.read_text(encoding="utf-8-sig")
                if not re.search(r"UnrealEditor|Shadyport\.uproject|ShadyportEditor\b", source, re.I):
                    continue
                if relative == "Tests/BuildQueue.ps1":
                    # The queue fixture spawns PowerShell workers, never the editor.
                    source = source.replace("Start-Process powershell.exe ", "")
                if relative == "Tools/Shadyport.ps1":
                    # The portable launcher only has the packaged game.
                    source = source.replace("Start-Process -FilePath $app -ArgumentList $opts", "")
                self.assertNotRegex(source, r"(?i)\bStart-Process\b|subprocess\.(Popen|run)\(\s*\[?(?:str\()?(?:(?:args\.)?editor|launch|command|cmd|args|opts)\b",
                                    relative)

    def test_editable_assets(self):
        for family in ("Weapons/Shipyard", "Grenades/Caldera",
                       "Characters", "Vehicles", "Wardrobe", "Equipment",
                       "Environments/Foz", "Interface", "Shared"):
            self.assertTrue((ASSETS / family).is_dir(), family)
        for name in ("PortoGaia", "Marina", "Menu", "MenuBasement", "TestZone"):
            self.assertTrue((ROOT / "Content/Shadyport/Maps" / f"{name}.umap").is_file(), name)

    def test_continuous_session(self):
        # Walkthrough and observation flags must never select gameplay rules.
        game = (MODULE / "Core/ShadyportGame.cpp").read_text(encoding="utf-8-sig")
        init = game.split("void AShadyportGameMode::InitGameState()", 1)[1].split(
            "void AShadyportGameMode::BeginPlay()", 1)[0]
        self.assertNotIn("FCommandLine", init)
        self.assertEqual(re.findall(r"GS->bCity\s*=\s*([^;]+);", game), ["true"])
        # The TestZone's explicit VaultPractice option is solo-only. Keep the
        # network-mode restriction everywhere else, including city selection.
        testzone = re.search(r'if\s*\(GetWorld\(\)->GetMapName\(\).EndsWith\(TEXT\("TestZone"\)\)\)\s*\{([^{}]*)\}', init)
        self.assertIsNotNone(testzone)
        practice = ('GS->Block->Shop.bLab=GS->bAlpha||GetNetMode()!=NM_Standalone||'
                    '!UGameplayStatics::HasOption(OptionsString,TEXT("VaultPractice"));')
        self.assertIn(practice, "".join(testzone[1].split()))
        self.assertEqual(init.count("NM_Standalone"), 1)
        self.assertIn('TEXT("TestZone")', init)
        suite = (ROOT / "Tools/Test-Shadyport.ps1").read_text(encoding="utf-8-sig")
        scenarios = set(re.findall(r"-Scenario (\w+)", suite))
        self.assertEqual(scenarios, {"Pass", "Settings", "Drift", "Coast",
                                     "ViewTest", "Balcony", "Duel"})
        self.assertIn("--solo", suite)
        self.assertEqual(suite.count("python -B $teams "), 2)

    def test_import_sources(self):
        for content in ("Content/Shadyport", "Tools/Caldera/Content"):
            checked = 0
            for package in (ROOT / content).rglob("*.uasset"):
                for entry in set(SOURCE.findall(package.read_bytes())):
                    path = entry.decode("utf-8").replace("\\", "/")
                    parts = Path(path).parts
                    # The retired root folders. Assets has its own Models folders.
                    outside = parts[:parts.index("Assets")] if "Assets" in parts else parts
                    self.assertFalse({"SourceArt", "SourceAudio", "Models"} & set(outside),
                                     (package, path))
                    if "Assets" not in parts:
                        continue  # Engine templates and banks generated outside Assets.
                    self.assertFalse(Path(path).is_absolute() or re.match(r"[A-Za-z]:", path),
                                     (package, path))
                    source = (package.parent / path).resolve()
                    self.assertTrue(source.is_relative_to(ASSETS) and source.is_file(),
                                    (package, path))
                    checked += 1
            self.assertGreater(checked, 0, content)

    def test_module_includes(self):
        rules = (MODULE / "Shadyport.Build.cs").read_text(encoding="utf-8-sig")
        paths = [MODULE / name for name in re.findall(r'Path\.Combine\(ModuleDirectory, "([^"]+)"\)', rules)]
        for source in MODULE.rglob("*"):
            if source.suffix not in (".h", ".cpp", ".inl"):
                continue
            text = source.read_text(encoding="utf-8-sig")
            includes = re.finditer(r'#include "(Shadyport\w+\.(?:h|inl))"', text)
            for match in includes:
                header = match[1]
                candidates = {folder / header for folder in [source.parent, *paths]}
                count = sum(p.is_file() for p in candidates)
                guard = f'#if __has_include("{header}")\n'
                if not count and text.endswith(guard, 0, match.start()):
                    continue
                self.assertEqual(count, 1, (source, header))


if __name__ == "__main__":
    unittest.main()
