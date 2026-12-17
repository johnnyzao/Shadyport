#pragma once

#include "ShadyportCar.h"

namespace ShadyportRepair
{
    constexpr double Reach=180.;
    inline double Distance(const AShadyportCar& Car,const AActor& Runner)
    {
        const FVector Local=Car.GetActorTransform().InverseTransformPosition(Runner.GetActorLocation());
        const FVector Extent=Car.CollisionExtent();
        return FMath::Sqrt(FBox(-Extent,Extent).ComputeSquaredDistanceToPoint(Local));
    }

    inline bool CanRepair(const AShadyportCar& Car)
    {
        // A collision can crush a car to zero integrity without an explosion.
        return !Car.bBurnt && FMath::Abs(Car.Speed)<=5 &&
            (Car.Integrity<100 || Car.BrokenPanes || Car.TyreHits || !Car.Pits.IsEmpty() ||
             Car.Crumple || Car.SideFolds || Car.CriticalCount());
    }
}
