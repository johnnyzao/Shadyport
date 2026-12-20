#pragma once
#include "CoreMinimal.h"
#include "ShadyportMaps.h"

// Canvas and cursor share the same transform, including on ultrawide viewports.
struct FShadyportChart
{
    float Scale,L,T,W,H;
    bool Dock,Bahia,Lab;
    // City window in world centimetres, per map.
    double Span,West,North;
    FShadyportChart(float Width,float Height,bool InDock,bool InBahia=false,bool InLab=false,const UWorld* World=nullptr) : Dock(InDock),Bahia(InBahia && !InDock),Lab(InLab)
    {
        const auto& Map=ShadyportMaps::Chart(World);
        Span=Map.Span; West=Map.West; North=Map.North;
        Scale=Dock ? FMath::Min(Width/1152.f,Height/684.f) : FMath::Min(Width/1600.f,Height/900.f);
        L=Width*.5f/Scale-(Dock ? 390.f : 478.f);
        T=Height*.5f/Scale-(Dock ? 146.f : 231.f);
        W=Dock ? 516.f : 655.f;
        H=Dock ? 318.f : W*368.f/480.f;
        if (Lab) { L=Width*.5f/Scale-255; T=Height*.5f/Scale-154; W=510; H=308; }
    }
    FVector2D Project(const FVector& At) const
    {
        if (Lab) return {L+255+At.X*.017,T+154+(At.Y-36000.)*308./19600.};
        if (Dock) return {L+258+At.X*.021,T+159+(At.Y-32600.)*.021};
        if (Bahia) return {L+W*(At.Y-West)/Span,T+W*(North-At.X)/Span};
        return {L+W*(At.Y+24000.)/48000.,T+W*(19000.-At.X)/48000.};
    }
    bool Unproject(float MouseX,float MouseY,FVector& Result) const
    {
        const double U=MouseX/Scale-L,V=MouseY/Scale-T;
        if (U<0 || U>W || V<0 || V>H) return false;
        Result=Lab ? FVector((U-255)/.017,36000.+(V-154)*19600./308.,0) : Dock ? FVector((U-258)/.021,32600.+(V-159)/.021,0) :
            Bahia ? FVector(North-V*Span/W,U*Span/W+West,0) :
            FVector(19000.-V*48000./W,U*48000./W-24000.,0);
        return true;
    }
};
