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
    // drum shotgun 12, sniper 5 and SMGs 32. The calibre of each one is ShadyportFieldGrid::AmmoOf.
    inline constexpr int32 Magazines[]={30,12,6,5,30,32,12,32,7};
    inline constexpr int32 Magazine(int32 Design) { return Magazines[Design]; }
    inline constexpr const FMatchSlot& MatchSlot(bool bCompact) { return bCompact ? Compact : Primary; }

    // One reload cycle. The R-880 loads one shell per cycle and the AWX changes its magazine and works the bolt.
    inline constexpr double ShellSeconds=.55, SniperReloadSeconds=2.8;
    inline constexpr bool LoadsByShell(int32 Design) { return Design==2; }
    // The AWX changes its magazine only once all its rounds are spent.
    inline constexpr bool ReloadsOnlyEmpty(int32 Design) { return Design==3; }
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
    // The AWX works its bolt between shots (ShadyportBolt::ShotEnd), with room for the server's shorter interval.
    inline constexpr double SniperInterval=1.5;
    inline constexpr FPattern Patterns[]={
        {ETrigger::Repeat,MK4AInterval,1,.022}, {ETrigger::Tap,PX9SInterval,1,.010},
        {ETrigger::Tap,.72,8,0},        {ETrigger::Tap,SniperInterval,1,0},
        {ETrigger::Repeat,KA47Interval,1,.015}, {ETrigger::Repeat,MX7Interval,1,.036},
        {ETrigger::Tap,GR12Interval,8,0},        {ETrigger::Repeat,VX9Interval,1,.038},
        {ETrigger::Tap,DesertHawkInterval,1,.018}
    };

    // Limits are in game units. ADS and walk share the same steady response.
    inline float Movement(double Speed,double WalkSpeed,bool Steady)
    {
        if (Steady || Speed<=WalkSpeed*.56) return 0.f;
        return float(FMath::Clamp(Speed/WalkSpeed,.58,1.55));
    }
    inline float VisualKick(float Move) { return Move==0 ? .085f : FMath::Min(1.18f,.76f*Move+.2f); }

    constexpr bool IsShotgun(int32 Index) { return Index==2 || Index==6; }

    // Random spread, in radians to each side of the aim on each axis. Standing still has none.
    // Crouched or walking slowly it is barely there. Running adds it to the weapon's own drift.
    inline constexpr float SteadySpread=.003f, RunSpread=.015f, AirSpread=.065f;
    struct FSpread
    {
        float Drift=0.f;  // Factor of the weapon's drift, from Movement.
        float Random=0.f; // Radians.
    };
    // Aiming on the ground stays exact. The air opens every shot, aimed or not.
    inline FSpread Spread(double Speed,float Drift,bool bAimed,bool bCrouched,bool bAir)
    {
        if (bAir) return {Drift,AirSpread};
        if (Drift>0.f) return {Drift,RunSpread*Drift};
        if (bAimed) return {};
        return {0.f,bCrouched || Speed>10. ? SteadySpread : 0.f};
    }
    inline double DriftOf(int32 Index,float Move) { return Move*FMath::Max(.012,Patterns[Index].Drift); }

    // The server and the owner build the same number from the shot they both know.
    inline uint32 SpreadSeed(const FRotator& View,int32 Sequence)
    {
        return (uint32(FRotator::CompressAxisToShort(View.Pitch))<<16 | FRotator::CompressAxisToShort(View.Yaw))^
            uint32(Sequence)*0x9E3779B9u;
    }
    // -1 to 1, evenly spread.
    inline double SpreadRoll(uint32 Seed,uint32 Lane)
    {
        uint32 H=Seed+(Lane+1u)*0x9E3779B9u;
        H^=H>>16; H*=0x85EBCA6Bu;
        H^=H>>13; H*=0xC2B2AE35u;
        H^=H>>16;
        return double(H)/2147483647.5-1.;
    }

    // R-880 and GR-12: eight pellets on a ring with an empty centre, in radians from the hip and aimed.
    // Every pellet also moves at random inside its own small square.
    inline constexpr int32 Pellets=8;
    struct FRing { double Side,Diagonal,Random; };
    inline constexpr FRing HipRing{.041,.024,.02}, AimRing{.010,.0062,.0049};

    // View is the direction already resolved for the shot. Seed comes from SpreadSeed.
    inline FVector SampleDirection(FRotator View,int32 Index,int32 Sample,int32 Sequence,const FSpread& Open={},
        float Aimed=0.f,uint32 Seed=0)
    {
        static constexpr double Drift[][2]={{.36,-.28},{.4,.7},{-.65,.4},{.6,-.3},{-.25,.94},{.8,.2},{-.5,-.4}};
        double X=0,Y=0;
        if (IsShotgun(Index))
        {
            static constexpr int32 Ring[Pellets][2]={{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1}};
            const auto& Slot=Ring[Sample%Pellets];
            const double Reach=Slot[0] && Slot[1] ? FMath::Lerp(HipRing.Diagonal,AimRing.Diagonal,double(Aimed)) :
                FMath::Lerp(HipRing.Side,AimRing.Side,double(Aimed));
            const double Loose=FMath::Lerp(HipRing.Random,AimRing.Random,double(Aimed));
            X=Slot[0]*Reach+Loose*SpreadRoll(Seed,2+2*Sample);
            Y=Slot[1]*Reach+Loose*SpreadRoll(Seed,3+2*Sample);
        }
        // Drift and random spread move the whole shot, so pellets keep their ring.
        const double Offset=DriftOf(Index,Open.Drift);
        const auto& XY=Drift[Sequence%UE_ARRAY_COUNT(Drift)];
        X+=XY[0]*Offset+Open.Random*SpreadRoll(Seed,0);
        Y+=XY[1]*Offset+Open.Random*SpreadRoll(Seed,1);
        if (X==0. && Y==0.) return View.Vector();
        return View.RotateVector(FVector(1,X,Y).GetSafeNormal());
    }

    // After a shot the body keeps the sight heading and pose briefly.
    inline constexpr double ShotHold=.45;
    // The R-880 fires every .72 s. Lowered sooner, its support hand would drop to the hip between shots.
    inline constexpr double PumpShotHold=1.2;
    // The AWX stays at the shoulder while its bolt is worked, up to the next shot.
    inline constexpr double BoltShotHold=SniperInterval;
    // Crouched, spaced shots share one hold, so the arms do not drop and rise between them.
    inline constexpr double CrouchShotHold=1.2;
    inline constexpr double ShotHoldSeconds(int32 Design,bool bCrouched) { return Design==2 ? PumpShotHold : Design==3 ? BoltShotHold : bCrouched ? CrouchShotHold : ShotHold; }
    // Releasing the sight within this time of a shot takes effect only once it has passed, so the
    // sight cannot be flicked in and out while firing to strafe. Without firing it leaves at once.
    inline constexpr double ShotAimLock=.25;

    inline constexpr float Pace(uint8 Mode)
    {
        return Mode==1 ? 640.f : Mode==2 ? 295.f : Mode==3 ? 175.f : 440.f;
    }
}
