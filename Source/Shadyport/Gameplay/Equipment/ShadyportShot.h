#pragma once

#include "CoreMinimal.h"
#include "CollisionQueryParams.h"

namespace ShadyportShot
{
    bool IsHead(const FHitResult& Hit);
    void Resolve(UWorld* World,const FVector& Start,const FVector& End,FCollisionQueryParams Params,
                 FHitResult& Hit,uint8& Kind,uint64& Address,double SecondsAgo=0.);
}
