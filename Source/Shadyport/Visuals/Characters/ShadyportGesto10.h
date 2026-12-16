#pragma once
#include "CoreMinimal.h"

// Visual clock only. The inventory remains authoritative even during a reversal.
struct FShadyportGesto10
{
    int32 Model=INDEX_NONE;
    int32 Shown=INDEX_NONE;
    double Time=0;
    double Release=0;
    bool Initialized=false;
    bool Moving=false;
    bool Active() const { return Moving || Release>0; }
    bool Small() const { return Model==1; }
    double Gesture() const { return Small() ? .4816 : .56; }
    // The live rig owns the transition to aim. The inventory clock ends at carry.
    double Duration() const { return Gesture(); }
    bool Visible() const { return Model!=INDEX_NONE && Time>=Gesture()*.36; }

    void Tick(int32 Target,double Dt)
    {
        if (!Initialized)
        {
            Initialized=true;
            Model=Target;
            Time=Target==INDEX_NONE ? 0. : Duration();
            return;
        }
        if (Model!=Target && Model!=INDEX_NONE)
        {
            Moving=true;
            Release=0;
            if (Dt<Time) { Time-=Dt; return; }
            Dt-=Time;
            Model=INDEX_NONE;
            Time=0;
        }
        if (Target==INDEX_NONE)
        {
            if (Moving) Release=.12;
            Moving=false;
        }
        else
        {
            Model=Target;
            if (Time<Duration())
            {
                Time=FMath::Min(Duration(),Time+Dt);
                Moving=Time<Duration();
                Release=Moving ? 0. : .12;
                return;
            }
        }
        Release=FMath::Max(0.,Release-Dt);
    }

    double Sample() const
    {
        const double X=Time/Gesture();
        const auto Ease=[](double T){return T*.65+.35*T*T*(3.-2.*T);};
        if (X<.3475) return 6.*Ease(X/.3475);
        if (X<.3725) return 6.;
        if (X<1.) return 6.+9.*Ease((X-.3725)/.6275);
        return 15.;
    }
};
