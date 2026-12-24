#pragma once
#include "../Gameplay/ShadyportRules.h"

// Independent expected damage per trigger, including eight contacts for shotguns.
inline bool ShadyportCheckFalloff()
{
    using namespace ShadyportRules;
    constexpr int Metres[]={5,12,20,35,50,75,100,150};
    constexpr int Damage[][8][2]={
        {{35,30},{35,30},{35,30},{35,30},{32,26},{29,23},{26,21},{23,18}},
        {{28,20},{28,20},{27,19},{19,14},{14,10},{14,10},{14,10},{14,10}},
        {{145,144},{117,96},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0}},
        {{150,95},{150,95},{150,95},{150,95},{150,95},{150,95},{150,95},{150,95}},
        {{40,33},{40,33},{40,33},{40,33},{36,29},{32,24},{28,22},{25,19}},
        {{29,21},{29,21},{26,18},{18,11},{12,7},{9,5},{8,5},{8,5}},
        {{90,80},{83,64},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0}},
        {{25,18},{25,18},{22,15},{14,9},{10,6},{8,4},{7,4},{7,4}},
        {{71,38},{71,38},{71,38},{62,38},{51,37},{45,34},{45,30},{45,30}},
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
            for (int N=0;N<(Fan ? 8 : 1);++N) Shot.Add(Profile,Part,Metres[I]);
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
