#pragma once

#include "CoreMinimal.h"
#include "ShadyportCadence.h"

namespace ShadyportFps
{
    inline int32 ReloadAmount(int32 Loaded, int32 Capacity, int32 Reserve)
    {
        return FMath::Clamp(Capacity-Loaded,0,Reserve);
    }

    struct FMatchSlot
    {
        double ReloadSeconds;
    };

    // Two replicated pools: the primary weapon and the pistol.
    inline constexpr FMatchSlot Primary{1.32};
    inline constexpr FMatchSlot Compact{1.05};

    // Most rounds each design holds, in the order of Estaleiro::Designs. Rifles 30, pistols 12 and 7, pump shotgun 6,
    // drum shotgun 12, sniper 1 and SMGs 24. The calibre of each one is ShadyportFieldGrid::AmmoOf.
    inline constexpr int32 Magazines[]={30,12,6,1,30,24,12,24,7};
    inline constexpr int32 Magazine(int32 Design) { return Magazines[Design]; }
    inline constexpr const FMatchSlot& MatchSlot(bool bCompact) { return bCompact ? Compact : Primary; }

    enum class ETrigger : uint8 { Tap, Repeat, Burst };
    struct FPattern
    {
        ETrigger Trigger;
        double Interval;
        int32 Samples;
        double Drift;
    };
    constexpr double BurstInterval=.103;
    inline constexpr FPattern Patterns[]={
        {ETrigger::Repeat,VagaInterval,1,.022}, {ETrigger::Tap,BrasaInterval,1,.010},
        {ETrigger::Tap,.72,7,0},        {ETrigger::Tap,.82,1,0},
        {ETrigger::Repeat,DunaInterval,1,.015}, {ETrigger::Repeat,NorteInterval,1,.036},
        {ETrigger::Tap,BasaltoInterval,7,0},        {ETrigger::Repeat,CorrenteInterval,1,.038},
        {ETrigger::Tap,.45,1,.018}
    };

    // Limits are in game units. ADS and walk share the same steady response.
    inline float Movement(double Speed,double WalkSpeed,bool Steady,bool Sliding)
    {
        if (Sliding) return 1.45f;
        if (Steady || Speed<=WalkSpeed*.56) return 0.f;
        return float(FMath::Clamp(Speed/WalkSpeed,.58,1.55));
    }
    inline float VisualKick(float Move) { return Move==0 ? .085f : FMath::Min(1.18f,.76f*Move+.2f); }

    // Salina and Basalto: one pellet on the centre and six on a ring, in radians.
    // Each shot turns the ring by a fixed step, so server and client stay in step.
    constexpr double BrineShotgunRing=.030, BasaltShotgunRing=.023, ShotgunTurn=23.;
    constexpr bool IsShotgun(int32 Index) { return Index==2 || Index==6; }

    // Only motion shifts the centre. The authored side samples move as a group.
    inline FVector SampleDirection(FRotator View,int32 Index,int32 Sample,int32 Sequence,float Move)
    {
        static constexpr double Fan[][2]={{0,0},{-.305,.065},{.305,.065},
            {-.156,-.062},{.156,-.062},{-.082,.097},{.082,.097}};
        static constexpr double Drift[][2]={{.36,-.28},{.4,.7},{-.65,.4},{.6,-.3},{-.25,.94},{.8,.2},{-.5,-.4}};
        if (Move==0 && !Sample) return View.Vector();
        const auto& P=Patterns[Index];
        const double Offset=Move*FMath::Max(.012,P.Drift);
        const auto& XY=Drift[Sequence%UE_ARRAY_COUNT(Drift)];
        double X=Fan[Sample][0]*.31, Y=Fan[Sample][1]*.31;
        if (IsShotgun(Index))
        {
            X=Y=0;
            if (Sample)
            {
                const double Angle=FMath::DegreesToRadians(30.+60.*(Sample-1)+ShotgunTurn*(Sequence%16));
                const double Ring=Index==2 ? BrineShotgunRing : BasaltShotgunRing;
                X=FMath::Cos(Angle)*Ring;
                Y=FMath::Sin(Angle)*Ring;
            }
        }
        return View.RotateVector(FVector(1,X+XY[0]*Offset,Y+XY[1]*Offset).GetSafeNormal());
    }

    // After a shot the body keeps the sight heading and pose briefly.
    inline constexpr double ShotHold=.45;
    // Releasing the sight within this time of a shot takes effect only once it has passed, so the
    // sight cannot be flicked in and out while firing to strafe. Without firing it leaves at once.
    inline constexpr double ShotAimLock=.25;

    inline constexpr float Pace(uint8 Mode)
    {
        return Mode==1 ? 860.f : Mode==2 ? 295.f : Mode==3 ? 175.f : 560.f;
    }
}
