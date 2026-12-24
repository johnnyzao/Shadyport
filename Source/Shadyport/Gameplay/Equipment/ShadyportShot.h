#pragma once

#include "CoreMinimal.h"
#include "CollisionQueryParams.h"

class AShadyportCharacter;

namespace ShadyportShot
{
    // Head, chest and hips of the posed body. Sight checks use these, never the wider movement capsule.
    struct FSightPoints { FVector Points[3]; };
    FSightPoints SightPoints(const AShadyportCharacter& Runner);
    bool IsHead(const FHitResult& Hit);
    bool IsLegs(const FHitResult& Hit);
    // Characters met before SkipRunners cm are ignored: the camera sits behind the weapon.
    void Resolve(UWorld* World,const FVector& Start,const FVector& End,FCollisionQueryParams Params,
                 FHitResult& Hit,uint8& Kind,uint64& Address,double SecondsAgo=0.,double SkipRunners=0.);
}
