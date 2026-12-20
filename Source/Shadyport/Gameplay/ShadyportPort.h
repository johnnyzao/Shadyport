#pragma once

#include "CoreMinimal.h"

class UWorld;

namespace ShadyportPort
{
    // Build the same static dressing in each copy of the Baía world.
    void Build(UWorld* World);
    bool AtQuay(const UWorld* World,const FVector& Position);
    // Delivery lane nearest to a position.
    FVector Destination(const UWorld* World,const FVector& Near);
}
