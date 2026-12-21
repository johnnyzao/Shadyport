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

    // Most rounds each design holds, in the order of Shipyard::Designs. Rifles 30, pistols 12 and 7, pump shotgun 6,
    // drum shotgun 12, sniper 1 and SMGs 24. The calibre of each one is ShadyportFieldGrid::AmmoOf.
    inline constexpr int32 Magazines[]={30,12,6,1,30,24,12,24,7};
    inline constexpr int32 Magazine(int32 Design) { return Magazines[Design]; }
    inline constexpr const FMatchSlot& MatchSlot(bool bCompact) { return bCompact ? Compact : Primary; }

    // One reload cycle. The R-880 loads one shell per cycle and the AWX works the bolt for its single round.
    inline constexpr double ShellSeconds=.55, SniperReloadSeconds=2.8;
    inline constexpr bool LoadsByShell(int32 Design) { return Design==2; }
    inline constexpr double ReloadSeconds(int32 Design)
    {
        return LoadsByShell(Design) ? ShellSeconds : Design==3 ? SniperReloadSeconds :
            MatchSlot(Design==1 || Design==8).ReloadSeconds;
    }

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
        {ETrigger::Repeat,MK4AInterval,1,.022}, {ETrigger::Tap,PX9SInterval,1,.010},
        {ETrigger::Tap,.72,7,0},        {ETrigger::Tap,.82,1,0},
        {ETrigger::Repeat,KA47Interval,1,.015}, {ETrigger::Repeat,MX7Interval,1,.036},
        {ETrigger::Tap,GR12Interval,7,0},        {ETrigger::Repeat,VX9Interval,1,.038},
        {ETrigger::Tap,DesertHawkInterval,1,.018}
    };

    // Limits are in game units. ADS and walk share the same steady response.
    inline float Movement(double Speed,double WalkSpeed,bool Steady)
    {
        if (Steady || Speed<=WalkSpeed*.56) return 0.f;
        return float(FMath::Clamp(Speed/WalkSpeed,.58,1.55));
    }
    inline float VisualKick(float Move) { return Move==0 ? .085f : FMath::Min(1.18f,.76f*Move+.2f); }

    // R-880 and GR-12: one pellet on the centre and six on a ring, in radians.
    // Each shot turns the ring by a fixed step, so server and client stay in step.
    constexpr double R880ShotgunRing=.030, GR12ShotgunRing=.023, ShotgunTurn=23.;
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
                const double Ring=Index==2 ? R880ShotgunRing : GR12ShotgunRing;
                X=FMath::Cos(Angle)*Ring;
                Y=FMath::Sin(Angle)*Ring;
            }
        }
        return View.RotateVector(FVector(1,X+XY[0]*Offset,Y+XY[1]*Offset).GetSafeNormal());
    }

    // After a shot the body keeps the sight heading and pose briefly.
    inline constexpr double ShotHold=.45;
    // The R-880 fires every .72 s. Lowered sooner, its support hand would drop to the hip between shots.
    inline constexpr double PumpShotHold=1.2;
    // Crouched, spaced shots share one hold, so the arms do not drop and rise between them.
    inline constexpr double CrouchShotHold=1.2;
    inline constexpr double ShotHoldSeconds(int32 Design,bool bCrouched) { return Design==2 ? PumpShotHold : bCrouched ? CrouchShotHold : ShotHold; }
    // Releasing the sight within this time of a shot takes effect only once it has passed, so the
    // sight cannot be flicked in and out while firing to strafe. Without firing it leaves at once.
    inline constexpr double ShotAimLock=.25;

    inline constexpr float Pace(uint8 Mode)
    {
        return Mode==1 ? 640.f : Mode==2 ? 295.f : Mode==3 ? 175.f : 440.f;
    }
}
