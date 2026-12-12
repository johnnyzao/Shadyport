#pragma once
#include "CoreMinimal.h"

// Canvas and cursor share the same transform, including on ultrawide viewports.
struct FFugaChart
{
    float Scale,L,T,W,H;
    bool Dock;
    FFugaChart(float Width,float Height,bool InDock) : Dock(InDock)
    {
        Scale=Dock ? FMath::Min(Width/1152.f,Height/684.f) : FMath::Min(Width/1600.f,Height/900.f);
        L=Width*.5f/Scale-(Dock ? 390.f : 478.f);
        T=Height*.5f/Scale-(Dock ? 146.f : 231.f);
        W=Dock ? 516.f : 655.f;
        H=Dock ? 318.f : W*368.f/480.f;
    }
    FVector2D Project(const FVector& At) const
    {
        if (Dock) return {L+258+At.X*.086,T+159+(At.Y-36000.)*.086};
        return {L+W*(At.Y+24000.)/48000.,T+W*(19000.-At.X)/48000.};
    }
    bool Unproject(float MouseX,float MouseY,FVector& Result) const
    {
        const double U=MouseX/Scale-L,V=MouseY/Scale-T;
        if (U<0 || U>W || V<0 || V>H) return false;
        Result=Dock ? FVector((U-258)/.086,36000.+(V-159)/.086,0) :
            FVector(19000.-V*48000./W,U*48000./W-24000.,0);
        return true;
    }
};
