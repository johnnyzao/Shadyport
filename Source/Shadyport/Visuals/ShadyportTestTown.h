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
    // Middle of the cash table on the floor, from FShadyportBlock::Origin. Its front is +X.
    FTransform CashTable();
    void Build(AActor& Owner);
}
