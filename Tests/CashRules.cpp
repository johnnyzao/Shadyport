#include "../Source/Shadyport/Gameplay/ShadyportCashRules.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
using namespace ShadyportCashRules;
int main()
{
    Layout L;
    auto check=[&](int Balance){
        L.Set(Balance);
        assert(L.Full>=0 && L.Full<=Slots && L.Loose>=0 && L.Loose<Stack);
        assert(L.Full*Stack+L.Loose==Visible(Balance) && L.Full*Count(Stack)+Count(L.Loose)==Count(Balance));
        assert(L.Balance()==Visible(Balance));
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
    // One press: nothing leaves from under another stack, and stopping anywhere is safe.
    const auto Stands=[](const Layout& Pile)
    {
        for (int I=0;I<Slots;++I)
        {
            if (!Pile.Has(I) || !Spots[I].Z) continue;
            int Support=0;
            for (int J=0;J<Slots;++J) Support+=Pile.Has(J) && RestsOn(Spots[J],Spots[I]);
            if (Support!=4) return false;
        }
        return true;
    };
    int Hauls=0;
    for (int Amount=0;Amount<=Cap;Amount+=15000)
        for (int Side:{-1,1})
            for (double Y:{-60.,0.,45.})
                for (int Room:{0,1,2,7,30,43})
                {
                    L.Set(Amount);
                    int Out[Slots+1]={};
                    const int Count=L.Haul(Y,65,Side,Room,Out);
                    assert(Count<=Room && Count<=L.Full+(L.Loose>0));
                    const int Before=L.Balance();
                    int Sum=0;
                    for (int I=0;I<Count;++I)
                    {
                        assert(L.Has(Out[I]) && L.Free(Out[I]) && std::abs(Spots[Out[I]].Y-Y)<=65);
                        Sum+=L.Worth(Out[I]);
                        L.Take(Out[I]);
                        assert(!L.Has(Out[I]) && Stands(L) && L.Balance()==Before-Sum);
                    }
                    ++Hauls;
                }
    // Everything on the table goes when it is within reach and fits.
    L.Set(Cap-Stack+15000);
    int All[Slots+1]={};
    assert(L.Haul(0,100,1,Slots+1,All)==Slots && All[0]!=All[1]);
    for (int I=0;I<Slots;++I) L.Take(All[I]);
    assert(!L.Balance() && !L.Held);
    printf("PASS cash layout, support and conservation, 100000 transitions, %d hauls\n",Hauls);
}
