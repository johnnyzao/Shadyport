"""Unlock gesture: the clip the game reads, the clock for every wait, and the sounds and tools it asks for.

python Tests/unlock.py
Takes ClipTime out of ShadyportUnlock.cpp and runs it on Content/Shadyport/Motion/Unlock.bin. It does not open the game.
"""
import re
import subprocess
import tempfile
from pathlib import Path

from loot_reveal import compiler

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Source/Shadyport/Visuals/Characters"
HEAD = r"""#define _CRT_SECURE_NO_WARNINGS
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>
using int32=int;
struct FMath
{
    template<class A,class B> static double Max(A a,B b) { return std::max<double>(a,b); }
    static double Min(double a,double b) { return std::min(a,b); }
    static int Min(int a,int b) { return std::min(a,b); }
    static int RoundToInt(double a) { return int(std::floor(a+.5)); }
};
struct FTake { unsigned Body=0,Low=0,Frames=0; float Hold=0,Work=0,Last=0,Swap=-1; };
"""
MAIN = r"""
int main(int,char** Args)
{
    FILE* In=fopen(Args[1],"rb");
    if (!In) return 1;
    char Magic[4]; unsigned Version,Bones,Total; float Hz;
    fread(Magic,1,4,In); fread(&Version,4,1,In); fread(&Bones,4,1,In); fread(&Total,4,1,In); fread(&Hz,4,1,In);
    for (unsigned I=0;I<Bones;++I) { uint16_t Length; fread(&Length,2,1,In); fseek(In,Length,SEEK_CUR); }
    std::vector<FTake> Takes(Total);
    for (auto& Take:Takes) { fread(&Take,4,7,In); fseek(In,long(Take.Frames*(Bones+3)*14),SEEK_CUR); }
    int Bad=0;
    for (double Room:{0.,14.}) for (unsigned Kind=0;Kind<4;++Kind) for (double Wait:{.95,1.,1.3,1.5,2.,2.5,3.,4.,5.,5.4,6.,7.,8.,10.,15.,20.,30.})
    {
        const FTake* Best=nullptr;
        for (auto& Take:Takes)
            if (Take.Body==Kind%2 && Take.Low==Kind/2 && (!Best || (Take.Hold<=Wait+.01 ? Take.Hold>Best->Hold : Take.Hold<Best->Hold && Best->Hold>Wait+.01))) Best=&Take;
        if (!Best) return 1;
        // The step back beside the piece takes its time from the hands.
        const double Length=Wait-StepLead(Room,Wait);
        double Was=ClipTime(*Best,Length,0),Top=0,Back=0;
        int Breaks=0,Opens=0,Out=0;
        for (int I=1;I<=int(Length*1000+.5);++I)
        {
            const double Now=ClipTime(*Best,Length,I/1000.),Rate=(Now-Was)*1000;
            Top=std::max(Top,Rate); Back=std::min(Back,Rate);
            Breaks+=Best->Swap>0 && Was<Best->Swap && Now>=Best->Swap;
            Opens+=Was<Best->Hold-.45 && Now>=Best->Hold-.45;
            Out+=Now<0 || Now>Best->Hold+.002;
            Was=Now;
        }
        // One break, one opening, the clip ends with the wait, and the hands never go much faster than recorded.
        const bool Good=!Out && Opens==1 && Breaks==(Best->Swap>0) && std::fabs(Was-Best->Hold)<.002 && Top<2.6 && Back>-2.6;
        Bad+=!Good;
        if (!Kind || !Good) printf("wait %5.2f s, step %.2f s, take %.1f s, speed %.2f to %.2f, breaks %d, opens %d %s\n",Wait,Wait-Length,Best->Hold,Back,Top,Breaks,Opens,Good ? "ok" : "FAIL");
    }
    return Bad;
}
"""


def main():
    code = (SOURCE / "ShadyportUnlock.cpp").read_text(encoding="utf-8")
    clock = code[code.index("    double ClipTime("):code.index("    double Time(const")]
    times = re.search(r"constexpr double StepSeconds=[^\n]*", code)[0] + "\n" + "\n".join(re.findall(r"constexpr double [^\n]*(?:Stow|Shortest)=[^\n]*", (SOURCE / "ShadyportUnlock.h").read_text(encoding="utf-8")))
    assert (ROOT / "Assets/Characters/Motion/Unlock.bin").read_bytes() == (ROOT / "Content/Shadyport/Motion/Unlock.bin").read_bytes(), "Bake again"
    content = ROOT / "Content/Shadyport"
    for name, takes in (("Pin", 4), ("Snap", 3), ("Open", 3)):
        for take in range(1, takes + 1):
            assert (content / f"Audio/Unlock/Unlock_{name}_{take}.uasset").is_file(), (name, take)
    for name in ("SM_Lockpick", "SM_Lockpick_Wrench", "SM_Lockpick_Stub"):
        assert f'TEXT("{name}")' in code and (content / f"Equipment/Lockpicks/{name}.uasset").is_file(), name
    # The step back measures the furniture on the channel that the furniture blocks.
    gap = code[code.index("    double Gap("):code.index("    void MakeRoom(")]
    cache = (ROOT / "Source/Shadyport/Gameplay/ShadyportFieldCache.cpp").read_text(encoding="utf-8")
    channel = re.search(r"LineTraceSingleByChannel\([^;]*,(ECC_\w+),", gap)[1]
    assert cache.count("SetCollisionResponseToAllChannels(ECR_Ignore)") == cache.count(f"SetCollisionResponseToChannel({channel},ECR_Block)") > 0, channel
    with tempfile.TemporaryDirectory() as folder:
        source = Path(folder) / "clock.cpp"
        source.write_text(HEAD + times + "\n" + clock + MAIN, encoding="utf-8")
        result = subprocess.run(compiler() + f'cl.exe /nologo /std:c++20 /utf-8 /EHsc "{source}" /Fo"{folder}\\\\" /Fe"{folder}\\clock.exe" '
                                f'&& "{folder}\\clock.exe" "{content / "Motion/Unlock.bin"}"', shell=True).returncode
    if result:
        raise SystemExit("Unlock gesture failed")
    print("PASS unlock gesture")


if __name__ == "__main__":
    main()
