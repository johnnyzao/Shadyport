#pragma once

#include "CoreMinimal.h"

// Overall height per vehicle class, in cm above the road and in garage order.
// Source is the height of the original model. Everything above Start is
// stretched to reach Target. Wheels, sills and bumpers keep their place.
namespace ShadyportFleetHeight
{
    struct FProfile { double Start,Source,Target; };
    inline constexpr FProfile Profiles[]={
        {0,1,1},{0,1,1},{0,1,1},{0,1,1},{0,1,1},{0,1,1},{0,1,1}, // Retired IDs
        {70.,121.,121.}, // Lambo
        {60.,145.52,145.52}, // Wind RS
        {60.,138.23,138.23}, // Spark 600
        {40.,163.8,163.8}, // Auroch
        {40.,144.2,144.2}, // Tartan
        {40.,150.3,150.3}, // Stern
        {40.,135.9,135.9}, // Nightline
        {40.,129.5,129.5}, // Kouki
        {40.,127.5,127.5}, // Sopra
        {40.,130.2,130.2}, // Rennard
        {40.,188.,188.}, // Proxity, without the aerial
        {40.,200.7,200.7}, // Ironhorn, with the roof lamps
    };
    // Height of the GT mesh origin above the road.
    inline constexpr double GTBase=14.;

    constexpr double Stretch(int32 Variant)
    {
        const auto& P=Profiles[Variant];
        return (P.Target-P.Start)/(P.Source-P.Start);
    }
    constexpr double Raise(int32 Variant,double Z)
    {
        const double Start=Profiles[Variant].Start;
        return Z>Start ? Start+(Z-Start)*Stretch(Variant) : Z;
    }
    constexpr double Restore(int32 Variant,double Z)
    {
        const double Start=Profiles[Variant].Start;
        return Z>Start ? Start+(Z-Start)/Stretch(Variant) : Z;
    }
    inline FVector3f RaiseNormal(int32 Variant,double SourceZ,const FVector3f& N)
    {
        return SourceZ>Profiles[Variant].Start ?
            FVector3f(N.X,N.Y,N.Z/float(Stretch(Variant))).GetSafeNormal() : N;
    }
}
