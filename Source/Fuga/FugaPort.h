#pragma once

#include "CoreMinimal.h"

class UWorld;

namespace FugaPort
{
    // Build the same static dressing in each copy of the Baía world.
    void Build(UWorld* World);
    bool Aboard(const FVector& Position);
    FVector Destination();
}
