#pragma once

#include "CoreMinimal.h"

class UInstancedStaticMeshComponent;
class USceneComponent;

struct FShadyportPitting
{
    static class UStaticMesh* CrackMesh();
    void Clear();
    void Add(USceneComponent& Parent, const FVector& LocalPoint, const FVector& LocalNormal, bool Glass, int32 Seed);

private:
    TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>, TInlineAllocator<2>> Batches;
    int32 MarkCount = 0;
};
