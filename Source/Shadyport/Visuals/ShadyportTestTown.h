#pragma once

#include "CoreMinimal.h"

class AActor;

// The town of the TestZone: streets, shops, houses, cover and firing line, from ShadyportTestTownPlan.inl.
namespace ShadyportTestTown
{
    // Furniture that opens. The server spawns it, everything else is built locally on each machine.
    struct FPiece
    {
        int32 Model;
        FVector At;
        double Yaw;
    };
    TConstArrayView<FPiece> Pieces();
    void Build(AActor& Owner);
}
