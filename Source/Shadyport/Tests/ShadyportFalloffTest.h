#pragma once
#include "../Gameplay/ShadyportRules.h"

// Independent expected damage per trigger, including seven contacts for shotguns.
inline bool ShadyportCheckFalloff()
{
    using namespace ShadyportRules;
    constexpr int Metres[]={5,12,20,35,50,75,100,150};
    constexpr int Damage[][8][2]={
        {{35,30},{35,30},{35,30},{35,30},{32,26},{29,23},{26,21},{23,18}},
        {{16,12},{16,12},{16,12},{14,11},{14,10},{14,10},{14,10},{14,10}},
        {{110,110},{79,75},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0}},
        {{150,95},{150,95},{150,95},{150,95},{150,95},{150,95},{150,95},{150,95}},
        {{35,28},{35,28},{35,28},{35,28},{32,26},{30,24},{28,22},{25,19}},
        {{24,17},{24,17},{21,14},{16,10},{12,7},{9,5},{8,5},{8,5}},
        {{65,56},{56,45},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0}},
        {{21,15},{21,15},{18,12},{13,8},{10,6},{8,4},{7,4},{7,4}},
        {{90,48},{90,48},{90,48},{77,48},{58,46},{45,42},{45,38},{45,38}},
    };
    for (int Model=0;Model<9;++Model)
    for (int Zone=0;Zone<3;++Zone)
    {
        const auto& Profile=Designs[Model];
        const auto Part=static_cast<HitZone>(Zone);
        const bool Fan=Model==2 || Model==6;
        double Last=1.;
        for (int Step=0;Step<=2000;++Step)
        {
            const double Scale=Profile.Scale(Step*.1,Part);
            if (Scale>Last+1.e-9 || Scale<0. || (Fan && Step>=200 && Scale!=0.)) return false;
            Last=Scale;
        }
        if (Fan && Profile.Scale(19.99,Part)<=0.) return false;
        if (Zone>=2) continue;
        for (int I=0;I<8;++I)
        {
            DamageEvent Shot;
            for (int N=0;N<(Fan ? 7 : 1);++N) Shot.Add(Profile,Part,Metres[I]);
            const int D=Damage[Model][I][Zone];
            if (DamageProfile::Round(Shot.Total)!=D) return false;
            for (int Vest=0;Vest<=100;Vest+=100)
            {
                Protection State{100,Vest};
                const int Count=D ? (100+Vest+D-1)/D : 1;
                for (int N=0;N<Count;++N)
                {
                    if (State.HP<=0) return false;
                    State=Shot.Resolve(State,false,false).Remaining;
                }
                if (D ? State.HP!=0 : (State.HP!=100 || State.Armor!=Vest)) return false;
            }
        }
    }
    return true;
}
