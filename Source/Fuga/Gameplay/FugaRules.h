#pragma once

#ifndef FUGA_NO_CRT
#include <cmath>
#endif

// Pure gameplay state. All timestamps are server milliseconds relative to round start.
namespace FugaRules
{
    enum class Result : unsigned char { Open, West, East, Expired };

    constexpr int Respawn = 8000;
    constexpr int Vault = 2000;
    constexpr int Unload = 1000;
    enum class HitZone : unsigned char { Head, Torso, Arms, Legs };

    // Coordinates relative to the capsule centre, normalized by half-length and radius.
    constexpr HitZone BodyZoneAt(double along, double lateral)
    {
        if (along<-.15) return HitZone::Legs;
        return lateral>=.55 || lateral<=-.55 ? HitZone::Arms : HitZone::Torso;
    }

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
#ifdef FUGA_NO_CRT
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

    struct DamageProfile
    {
        int Values[4]; // Head, torso, arms, legs per contact.
        constexpr int At(HitZone zone) const { return Values[static_cast<unsigned char>(zone)]; }
    };

    // Estaleiro design order. Player and bot use the same selected model.
    inline constexpr DamageProfile Designs[]={
        {{93,31,25,22}},  // Vaga
        {{60,24,19,17}},  // Brasa
        {{18,12,10,8}},   // Salina
        {{150,90,72,63}}, // Falesia
        {{90,30,24,21}},  // Duna
        {{44,20,16,14}},  // Norte
        {{36,22,18,15}}   // Basalto
    };
    constexpr int FacetDamage(bool strong) { return strong ? 65 : 35; }

    constexpr int AfterHit(int hp, bool friendly, bool protectedNow, int damage)
    {
        if (hp<=0 || friendly || protectedNow || damage<=0) return hp;
        return damage<hp ? hp-damage : 0;
    }

    struct Round
    {
        static constexpr int Limit = 180000;
        static constexpr int Hold = 2000;
        bool Continuous = false;
        int Owner = -1;
        int Started = -1;
        int Revision = 0;
        Result Outcome = Result::Open;

        bool Pickup(int player, int expectedRevision, int now)
        {
            if (player < 0 || Owner >= 0 || expectedRevision != Revision ||
                Outcome != Result::Open || (!Continuous && now >= Limit))
                return false;
            Owner = player;
            ++Revision;
            return true;
        }

        bool Drop(int player)
        {
            if (player < 0 || Owner != player || Outcome != Result::Open)
                return false;
            Owner = Started = -1;
            ++Revision;
            return true;
        }

        bool EndFlight(int expectedRevision)
        {
            if (expectedRevision!=Revision || Owner>=0 || Outcome!=Result::Open) return false;
            ++Revision;
            return true;
        }

        void Advance(int now, bool onDeck, bool east)
        {
            if (Outcome != Result::Open) return;
            if (Owner < 0 || !onDeck) Started = -1;
            else if (Started < 0 && now < Limit) Started = now;
            if (Started >= 0 && now - Started >= Hold)
                Outcome = east ? Result::East : Result::West;
            else if (now >= Limit && Started < 0)
                Outcome = Result::Expired;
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
