#include <initializer_list>
#include "../Source/Shadyport/Gameplay/ShadyportCashRules.h"
#include <cassert>
#include <cstdio>
using namespace ShadyportCashRules;
int main()
{
    Layout L;
    auto check=[&](int Balance){
        L.Set(Balance);
        int Total=0, Bundles=0, Partial=0;
        for (int P:L.Piles)
        {
            assert(P>=0 && P<=Stack);
            Total+=P;
            Bundles+=Count(P);
            Partial+=P!=0 && P!=Stack;
        }
        assert(Total==Visible(Balance) && Bundles==Count(Balance) && Partial<=1);
    };
    for(int I=0;I<=1000000;I+=Stack) check(I);
    for(int I=1000000;I>=0;I-=Stack) check(I);
    for(int V:{5000,10000,20000,25000,30000,40000,8300})
    {
        check(V); check(V+Stack); assert(L.Piles[0]==V);
        check(V); check(0);
    }
    unsigned Seed=123;
    int Balance=0;
    for(int I=0;I<100000;++I)
    {
        Seed=1664525*Seed+1013904223;
        const int Move=Amount(int(Seed%85000));
        Balance+=(Seed&0x80000000) && Balance>=Move ? -Move : Move;
        check(Balance);
    }
    assert(Height(5000)==.9 && Height(Stack)==9. && Count(500001)==50);
    puts("PASS cash layout and conservation, 100000 transitions");
}
