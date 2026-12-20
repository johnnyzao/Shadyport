"""Build the value-only rules with MSVC, without starting an Unreal process."""
import argparse
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import journey_profile

TESTS = Path(__file__).resolve().parent
ROOT = TESTS.parent


def prepare(dest, source, overlay):
    def read(rel):
        path = overlay / rel if overlay and (overlay / rel).is_file() else source / rel
        return path.read_text(encoding="utf-8-sig")

    def write(name, data):
        (dest / name).parent.mkdir(parents=True, exist_ok=True)
        (dest / name).write_text(data, encoding="utf-8")

    # Only the visual labels depend on actors. Take design order from the game.
    equipment = "Gameplay/Equipment/Shadyport"
    designs = read(equipment + "Estaleiro.h").split("Designs[]={", 1)[1].split("};", 1)[0]
    names = re.findall(r'\{\s*TEXT\("[^"]+"\),\s*TEXT\("([^"]+)"\)', designs)
    assert names, "Missing weapon definitions"
    write("ShadyportEstaleiro.h", '#pragma once\nnamespace Estaleiro { struct Design {const char* Name;};'
          ' inline constexpr Design Designs[]={' + ",".join('{"'+n+'"}' for n in names)
          + '}; constexpr int Count=std::size(Designs); }')
    header = read(equipment + "Caldeira.h")
    kinds = header[header.index("enum EKind"):header.index("const TCHAR* Label")]
    write("ShadyportCaldeira.h", "#pragma once\nnamespace Caldeira {" + kinds +
          ' inline const char* Label(int){return "";} }')
    write("ShadyportTrade.h", '#pragma once\n#include "ShadyportTradeRules.h"\n'
          'namespace ShadyportTrade { inline const char* ItemName(int){return "";} }')
    write("ShadyportFieldGrid.generated.h", "")
    # AdvanceDuty is the only city rule that does not require the actor types.
    city = read("Gameplay/ShadyportCity.h")
    duty = re.search(r"constexpr int32 AdvanceDuty\(.*?\n    \}", city, re.S)
    if duty:
        write("Duty.h", "namespace ShadyportCity {\n" + duty[0] + "\n}")
    if not overlay:
        # Keep the actual local travel decisions. Only Go depends on a live UWorld.
        travel = read("Core/ShadyportTravel.cpp")
        allowed = travel[travel.index("bool ShadyportTravel::Allowed"):travel.index("bool ShadyportTravel::Go")]
        house = travel[travel.index("ShadyportTravel::EPlace ShadyportTravel::Start"):]
        write("LocalTravel.cpp", '#include "ShadyportTravel.h"\n#include "ShadyportProfile.h"\n' + allowed + house)
        storage = "Modes/Home/ShadyportStorage.h"
        write(storage, read("Gameplay/" + storage))
    if not overlay or '#include "ShadyportFpsRules.h"' in read("Core/ShadyportProfile.cpp"):
        fps = read(equipment + "FpsRules.h")
        write("ShadyportFpsRules.h", '#pragma once\n#include "CoreMinimal.h"\n' +
              fps[fps.index("namespace ShadyportFps"):fps.index("enum class ETrigger")] + "}\n")
    for name in ("Gameplay/ShadyportTradeRules.h", "Gameplay/ShadyportRoles.h", "Core/ShadyportTravel.h"):
        write(Path(name).name, read(name))
    for module in ("Gameplay/ShadyportFieldGrid", "Core/ShadyportProfile", "Gameplay/ShadyportShops"):
        for suffix in (".h", ".cpp"):
            write(Path(module).name + suffix, read(module + suffix))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=ROOT / "Source/Shadyport")
    parser.add_argument("--overlay", type=Path, help="Explicit alternative source tree for pending contracts")
    police = parser.add_mutually_exclusive_group()
    police.add_argument("--original", dest="original", action="store_true", help="Fixed arrest payment and no police quota (default)")
    police.add_argument("--quota", dest="original", action="store_false", help="Check the separate 20 percent and limited seats specification")
    parser.set_defaults(original=True)
    parser.add_argument("--disk", action="store_true", help="Run the standalone Windows persistence regression only")
    args = parser.parse_args()
    output = ROOT / "output"
    output.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output, prefix="journey-") as tmp:
        dest = Path(tmp)
        prepare(dest, args.source, args.overlay)
        for file in ("CoreMinimal.h", "ProfileDisk.cpp" if args.disk else "Journey.cpp"):
            shutil.copy(TESTS / "Journey" / file, dest)
        cmd = "cl.exe /nologo /I. /std:c++20 /utf-8 /EHsc /W4 /DSHADYPORT_PROFILE_RULES_ONLY /Fe:journey.exe *.cpp"
        table_cash = "int32 TableCash" in (dest / "ShadyportProfile.h").read_text(encoding="utf-8")
        if args.disk:
            for name in ("HAL/FileManager.h", "HAL/PlatformFileManager.h", "Misc/FileHelper.h",
                         "Misc/Paths.h", "Windows/WindowsHWrapper.h"):
                (dest / name).parent.mkdir(exist_ok=True)
                (dest / name).touch()
            cmd = "cl.exe /nologo /I. /std:c++20 /utf-8 /EHsc /W4 /Fe:journey.exe ProfileDisk.cpp ShadyportFieldGrid.cpp"
        if table_cash:
            cmd += " /DJOURNEY_TABLE_CASH"
        if args.original:
            cmd += " /DORIGINAL_POLICE"
        if args.overlay:
            cmd += " /DCONTRACT_ONLY"
        if not shutil.which("cl.exe"):
            finder = Path(r"C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe")
            vs = subprocess.check_output([finder, "-latest", "-products", "*", "-requires",
                                          "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
                                          "-property", "installationPath"], text=True).strip()
            cmd = f'call "{vs}\\VC\\Auxiliary\\Build\\vcvars64.bat" && {cmd}'
        subprocess.run(cmd, shell=True, cwd=dest, check=True)
        profiles = []
        if not args.overlay and not args.disk:
            samples = [dict(credits=200000, house=True, bica=True),
                       dict(rifle=True, pills=2, plates=1), dict(rifle=True, utility=True),
                       dict(bag=1, vest=7, rifle=True, plates=4, pills=2, credits=7301,
                            house=True, stash=(journey_profile.Item(7, 14, 33),), in_bay=True)]
            samples += [dict(bag=i, vest=max(7,i+5), plates=5) for i in range(1, 6)]
            samples += [dict(duty=1798, rifle=True), dict(bag=1, plates=3, pills=2)]
            if table_cash:
                samples += [dict(house=True, table_cash=2659, bica=owned) for owned in (True, False)]
            for i, sample in enumerate(samples):
                name = str(i)
                journey_profile.seed(dest, name, **sample)
                profile = journey_profile.read(dest, name)
                assert profile.credits == sample.get("credits", 10000)
                assert profile.table_cash == sample.get("table_cash", 0)
                profiles.append(journey_profile.path(dest, name))
        return subprocess.run([dest / "journey.exe", *profiles], cwd=dest).returncode


if __name__ == "__main__":
    raise SystemExit(main())
