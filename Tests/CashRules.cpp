#include "../Source/Shadyport/Gameplay/ShadyportCashRules.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace ShadyportCashRules;
int main()
{
    Layout L;
    auto check=[&](int Balance){
        L.Set(Balance);
        assert(L.Full>=0 && L.Full<=Slots && L.Loose>=0 && L.Loose<Stack);
        assert(L.Full*Stack+L.Loose==Visible(Balance) && L.Full*Count(Stack)+Count(L.Loose)==Count(Balance));
        assert(L.Target()==(L.Full ? L.Full-1 : Slots));
    };
    // Every stack above the table rests on four earlier stacks, and none share a place or leave the 154 x 58 cm top.
    for (int I=0;I<Slots;++I)
    {
        const Spot& S=Spots[I];
        assert(std::abs(S.Y)+7.5<77 && S.X-3.5>-17 && S.X+3.5<41);
        int Support=0;
        for (int J=0;J<Slots;++J)
        {
            const Spot& O=Spots[J];
            if (I!=J && O.Z==S.Z) assert(std::abs(O.X-S.X)>7 || std::abs(O.Y-S.Y)>15);
            if (S.Z-O.Z==Height(Stack) && std::abs(O.X-S.X)<4 && std::abs(O.Y-S.Y)<8) { assert(J<I); ++Support; }
        }
        assert(Support==(S.Z>0 ? 4 : 0));
        if (!S.Z) assert(std::abs(Spots[Slots].X-S.X)>7 || std::abs(Spots[Slots].Y-S.Y)>15);
    }
    for (int I=-Stack;I<=Cap+Stack;I+=500) check(I);
    unsigned Seed=123;
    int Balance=0;
    for (int I=0;I<100000;++I)
    {
        Seed=1664525*Seed+1013904223;
        const int Move=Amount(int(Seed%85000));
        Balance+=(Seed&0x80000000) && Balance>=Move ? -Move : Move;
        check(Balance);
    }
    assert(Height(5000)==.9 && Height(Stack)==9. && Count(500001)==51 && Cap==2100000);
    puts("PASS cash layout, support and conservation, 100000 transitions");
}
