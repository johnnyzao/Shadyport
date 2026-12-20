#pragma once

#ifndef SHADYPORT_NO_CRT
#include <cmath>
#endif

// Pure gameplay state. All timestamps are server milliseconds relative to session start.
namespace ShadyportRules
{

    constexpr int Respawn = 8000;
    constexpr int Vault = 2000;
    constexpr int Unload = 1000;
    enum class HitZone : unsigned char { Head, Upper, Legs }; // Upper is torso and arms.

    // Height relative to the capsule centre, normalized by half-length.
    constexpr HitZone BodyZoneAt(double along) { return along<-.15 ? HitZone::Legs : HitZone::Upper; }

    // The coordinates are scaled by the volume's radii. Return the first
    // fraction of the finite segment inside the ellipsoid, or -1 on a miss.
    inline double SegmentEllipsoid(double x,double y,double z,double dx,double dy,double dz)
    {
        const double outside=x*x+y*y+z*z-1.;
        if (outside<=0.) return 0.;
        const double travel=dx*dx+dy*dy+dz*dz;
        const double approach=-(x*dx+y*dy+z*dz);
        const double discriminant=approach*approach-travel*outside;
        if (travel<=0. || approach<=0. || discriminant<0.) return -1.;
#ifdef SHADYPORT_NO_CRT
        const double root=__builtin_sqrt(discriminant);
#else
        const double root=std::sqrt(discriminant);
#endif
        const double fraction=outside/(approach+root);
        return fraction<=1. ? fraction : -1.;
    }

    // The start and delta are in units of the capsule radius. A vertical
    // cylinder joins the two hemispheres at the given heights.
    inline double SegmentCapsule(double x,double y,double z,double dx,double dy,double dz,
                                 double low,double high)
    {
        double first=-1.;
        const auto consider=[&](double fraction)
        {
            if (fraction>=0. && (first<0. || fraction<first)) first=fraction;
        };
        consider(SegmentEllipsoid(x,y,z-low,dx,dy,dz));
        consider(SegmentEllipsoid(x,y,z-high,dx,dy,dz));
        const double side=SegmentEllipsoid(x,y,0.,dx,dy,0.);
        if (side>=0. && z+dz*side>=low && z+dz*side<=high) consider(side);
        return first;
    }

    struct DamagePoint { double Metres, Head, Upper; };
    // Head/upper knots in metres. See Docs/Identidade/Dano-Distancia.md for TTK thresholds.
    inline constexpr DamagePoint VagaCurve[]={{50,32,26},{75,29,23},{100,26,21},{150,23,18}};
    inline constexpr DamagePoint PX9SCurve[]={{45,13.5,10}}; // Preserve the original unrounded damage at range.
    inline constexpr DamagePoint DunaCurve[]={{50,32,26},{75,30,24},{100,28,22},{150,25,19}};
    inline constexpr DamagePoint NorteCurve[]={{20,21,14},{35,16,10},{50,12,7},{75,9,5},{100,8,5}};
    inline constexpr DamagePoint CorrenteCurve[]={{20,18,12},{35,13,8},{50,10,6},{75,8,4},{100,7,4}};

    struct DamageProfile
    {
        int Values[3]; // Head, upper, legs per contact.
        double Near, Far, Floor; // Full damage up to Near metres, then linear to Floor at Far.
        int ShotLimit=0; // Zero means uncapped.
        const DamagePoint* Curve=nullptr;
        int PointCount=0; // Ends at Far. Legs follow upper falloff.
        constexpr int At(HitZone zone) const { return Values[static_cast<unsigned char>(zone)]; }
        constexpr double Scale(double metres,HitZone zone=HitZone::Upper) const
        {
            if (metres<=Near) return 1.;
            if (Curve)
            {
                const bool head=zone==HitZone::Head;
                const double base=Values[head ? 0 : 1];
                double start=Near, value=base;
                for (auto point=Curve; point<Curve+PointCount; ++point)
                {
                    const double next=head ? point->Head : point->Upper;
                    if (metres<=point->Metres)
                        return (value+(next-value)*(metres-start)/(point->Metres-start))/base;

                    start=point->Metres;
                    value=next;
                }
                return value/base;
            }
            if (metres>=Far) return Floor;
            return 1.-(1.-Floor)*(metres-Near)/(Far-Near);
        }
        // Rounded once per shot so pellets do not lose damage individually.
        static constexpr int Round(double damage) { return damage>0. ? int(damage+.5) : 0; }
    };

    // Estaleiro design order. Player and bot use the same selected model.
    inline constexpr DamageProfile Designs[]={
        {{35,30,22},40,150,18./30.,0,VagaCurve,sizeof(VagaCurve)/sizeof(DamagePoint)},    // Vaga · automatic rifle
        {{16,12,9},18,45,10./12.,0,PX9SCurve,sizeof(PX9SCurve)/sizeof(DamagePoint)},    // Brasa · pistol
        {{17,16,11},8,20,0.,110},      // Salina · seven pellets
        {{150,95,62},50,150,1.},  // Falesia · precision rifle
        {{35,28,21},45,150,19./28.,0,DunaCurve,sizeof(DunaCurve)/sizeof(DamagePoint)},    // Duna · automatic rifle (Dune, 400 rpm)
        {{24,17,13},15,100,5./17.,0,NorteCurve,sizeof(NorteCurve)/sizeof(DamagePoint)},    // Norte · compact automatic
        {{16,15,8},10,20,0.,105},       // Basalto · seven pellets capped per target
        {{21,15,11},12,100,4./15.,0,CorrenteCurve,sizeof(CorrenteCurve)/sizeof(DamagePoint)}, // Corrente · compact automatic (Riptide, 1000 rpm)
        {{55,36,26},25,60,.50} // Ancora · heavy pistol (Anchor)
    };

    constexpr int AfterHit(int hp, bool friendly, bool protectedNow, int damage)
    {
        if (hp<=0 || friendly || protectedNow || damage<=0) return hp;
        return damage<hp ? hp-damage : 0;
    }

    constexpr int VestPlates(int vest)
    {
        // Wallet vest IDs from ShadyportTradeRules. Lota and Barra are both common.
        return vest==6 || vest==7 ? 4 : vest==8 ? 3 : vest==9 ? 2 : vest==10 ? 1 : 0;
    }

    constexpr int PlateCapacity(int vest) { return VestPlates(vest) ? 100 : 0; }
    constexpr int PlateBoundary(int segment,int slots)
    {
        return slots>0 ? (100*segment+slots/2)/slots : 0;
    }

    constexpr float PlateFill(float armor,int slot,int slots)
    {
        const int start=PlateBoundary(slot,slots), end=PlateBoundary(slot+1,slots);
        return armor<=start ? 0.f : armor>=end ? 1.f : float(armor-start)/float(end-start);
    }
    constexpr int PlateCount(int armor,int vest)
    {
        const int Capacity=VestPlates(vest);
        if (Capacity<=0 || armor<=0) return 0;
        int Count=0;
        for (int I=1;I<=Capacity;++I)
            if (armor>=PlateBoundary(I,Capacity)) ++Count;
        return Count;
    }

    struct Protection { int HP=100; int Armor=0; };

    constexpr Protection ApplyDamage(Protection State,bool friendly,bool protectedNow,int damage)
    {
        if (State.HP<=0 || friendly || protectedNow || damage<=0) return State;
        const int Absorbed=damage<State.Armor ? damage : State.Armor;
        State.Armor-=Absorbed;
        State.HP=AfterHit(State.HP,false,false,damage-Absorbed);
        return State;
    }

    struct DamageEvent
    {
        double Total=0.;
        bool Head=false;

        constexpr void Add(const DamageProfile& profile,HitZone zone,double metres)
        {
            Total+=profile.At(zone)*profile.Scale(metres,zone);
            if (profile.ShotLimit && Total>profile.ShotLimit) Total=profile.ShotLimit;
            Head=Head || zone==HitZone::Head;
        }

        struct Outcome { Protection Remaining; int Applied; };
        constexpr Outcome Resolve(Protection before,bool friendly,bool shielded) const
        {
            const Protection after=ApplyDamage(before,friendly,shielded,DamageProfile::Round(Total));
            return {after,before.HP-after.HP+before.Armor-after.Armor};
        }
    };

    constexpr int ApplyPlate(int armor,int vest)
    {
        const int Maximum=PlateCapacity(vest);
        const int Capacity=VestPlates(vest);
        if (armor>=Maximum || Maximum==0) return armor;
        const int Count=PlateCount(armor,vest);
        return PlateBoundary(Count+1,Capacity);
    }

    constexpr double PlateSeconds=2.0;
    constexpr double FractureSeconds=.6;

    // Local presentation only. Never grant protection until the server confirms the plate.
    struct PlateDisplay
    {
        int Vest=0, Last=0, LostFrom=0, Start=0;
        double Broken=-1, End=0;
        float Visible=0, Trail=0;

        void Update(int vest,int armor,double now,double applyingUntil)
        {
            if (Vest!=vest || !vest)
            {
                *this={};
                Vest=vest;
                Last=armor;
            }
            if (armor<Last) { LostFrom=Last; Broken=now; }
            if (armor>Last) Broken=-1;
            if (applyingUntil!=End) { Start=armor; End=applyingUntil; }
            Last=armor;
            Visible=Trail=float(armor);
            if (Broken>=0 && now>=Broken && now-Broken<FractureSeconds)
                Trail+=float((LostFrom-armor)*(1.-(now-Broken)/FractureSeconds));
            if (End>0 && Start==armor && now>End-PlateSeconds)
            {
                const double progress=now>=End ? 1. : 1.-(End-now)/PlateSeconds;
                Visible+=float((ApplyPlate(armor,vest)-armor)*progress);
            }
        }
    };

    struct CaseState
    {
        static constexpr int Hold = 2000;
        int Owner = -1;
        int Started = -1;
        int Revision = 0;

        bool Pickup(int player, int expectedRevision)
        {
            if (player < 0 || Owner >= 0 || expectedRevision != Revision)
                return false;
            Owner = player;
            ++Revision;
            return true;
        }

        bool Drop(int player)
        {
            if (player < 0 || Owner != player)
                return false;
            Owner = Started = -1;
            ++Revision;
            return true;
        }

        bool EndFlight(int expectedRevision)
        {
            if (expectedRevision!=Revision || Owner>=0) return false;
            ++Revision;
            return true;
        }
    };

    struct Plate
    {
        int Remaining = 3;
        int ReadyAt = 0;

        bool Hit(int now)
        {
            if (now < ReadyAt) return false;
            if (Remaining == 0) Remaining = 3;
            if (--Remaining == 0) ReadyAt = now + 1600;
            return true;
        }
    };
}
