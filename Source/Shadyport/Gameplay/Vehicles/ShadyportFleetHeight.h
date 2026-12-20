#pragma once

#include "CoreMinimal.h"

// Overall height per vehicle class, in cm above the road and in garage order.
// Source is the height of the original model. Everything above Start is
// stretched to reach Target. Wheels, sills and bumpers keep their place.
namespace ShadyportFleetHeight
{
    struct FProfile { double Start,Source,Target; };
    inline constexpr FProfile Profiles[]={
        {75.0,134.9,145.0}, // Tidal GT, supercar with a rear wing
        {28.8,142.3,156.0}, // Bica, city car
        {35.3,204.6,228.0}, // Wharf, medium roof van
        {62.3,270.5,300.0}, // Thunder, 6x6 off-roader
        {43.6,175.2,198.0}, // Apex, sport SUV
        {38.2,164.6,188.0}, // Regent, sport saloon
        {75.0,156.0,156.0}, // Tidal GT, approved mesh at its authored height
        {70.,121.,121.}, // Lambo
        {60.,145.52,145.52}, // Wind RS
        {60.,138.23,138.23}, // Spark 600
        {40.,163.8,163.8}, // Urus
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
