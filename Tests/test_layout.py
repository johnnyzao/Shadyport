"""Check the development layout and the source paths recorded by Unreal 5.9."""
from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "Assets"
MODULE = ROOT / "Source/Fuga"
# AssetImportData stores the source filename in a JSON tag in the package.
SOURCE = re.compile(rb'"RelativeFilename"\s*:\s*"([^"]+)"')


class ProjectLayout(unittest.TestCase):
    def test_editable_assets(self):
        for family in ("Armas/Estaleiro", "Granadas/Caldeira", "Facas/Facetas",
                       "Personagens", "Veiculos", "Vestuario", "Equipamento",
                       "Ambientes/Foz", "Interface", "Partilhados"):
            self.assertTrue((ASSETS / family).is_dir(), family)
        for name in ("Baia", "Mostruario", "Treino", "Foz"):
            self.assertTrue((ROOT / "Content/Fuga/Maps" / f"{name}.umap").is_file(), name)

    def test_import_sources(self):
        for content in ("Content/Fuga", "Tools/Caldeira/Content"):
            checked = 0
            for package in (ROOT / content).rglob("*.uasset"):
                for entry in set(SOURCE.findall(package.read_bytes())):
                    path = entry.decode("utf-8").replace("\\", "/")
                    parts = Path(path).parts
                    self.assertFalse({"SourceArt", "SourceAudio", "Models"} & set(parts),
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
        rules = (MODULE / "Fuga.Build.cs").read_text(encoding="utf-8-sig")
        paths = [MODULE / name for name in re.findall(r'Path\.Combine\(ModuleDirectory, "([^"]+)"\)', rules)]
        for source in MODULE.rglob("*"):
            if source.suffix not in (".h", ".cpp", ".inl"):
                continue
            includes = re.findall(r'#include "(Fuga\w+\.(?:h|inl))"', source.read_text(encoding="utf-8-sig"))
            for header in includes:
                candidates = {folder / header for folder in [source.parent, *paths]}
                self.assertEqual(sum(p.is_file() for p in candidates), 1, (source, header))


if __name__ == "__main__":
    unittest.main()