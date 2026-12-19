#pragma once

#include "Engine/World.h"

namespace ShadyportShoulderCover
{
    // Only a nearby vertical edge can be cleared by the exposed half of the torso.
    // Keep the eye height and require a connected path inside the player's footprint.
    inline bool Clear(UWorld& World,const FVector& Eye,const FVector& Camera,const FVector& Right,
        const FVector& Target,const FHitResult& Obstacle,const FCollisionQueryParams& Params)
    {
        if (Obstacle.bStartPenetrating || Obstacle.Distance>100. || FMath::Abs(Obstacle.ImpactNormal.Z)>.35)
            return false;
        const double Offset=FMath::Clamp(FVector::DotProduct(Camera-Eye,Right),-14.,14.);
        if (FMath::Abs(Offset)<1.) return false;
        const FVector Shoulder=Eye+Right*Offset;
        return !World.LineTraceTestByChannel(Eye,Shoulder,ECC_Visibility,Params)
            && !World.LineTraceTestByChannel(Shoulder,Target,ECC_Visibility,Params);
    }
}
