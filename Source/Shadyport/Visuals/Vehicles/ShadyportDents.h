#pragma once

#include "CoreMinimal.h"

struct FShadyportDents
{
    static void Bend(TArray<FVector3f>& Points,const FBox& Bounds,uint32 Packed,uint64 SideFolds,
        TConstArrayView<FBox> Batches={},int32 BatchVertices=0);
};
