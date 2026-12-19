#pragma once

#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class UStaticMesh;
class UStaticMeshComponent;

struct FShadyportDents
{
    static uint8 GTPane(const FVector3f& Centre,const FVector2f& MidUV);
    // GT body and lenses are raised to the height of their class.
    static const struct FMeshDescription* RestMesh(UStaticMesh& Source);
    static FBox RaisedBounds(const UStaticMesh& Body);
    static void Bend(TArray<FVector3f>& Points,const UStaticMesh& Body,uint32 Packed,uint64 SideFolds);
    static void Bend(TArray<FVector3f>& Points,const FBox& Bounds,uint32 Packed,uint64 SideFolds,
        TConstArrayView<FBox> Batches={},int32 BatchVertices=0);
    void Prepare(UStaticMeshComponent* Body,UStaticMeshComponent* Lenses);
    // Packed stores front, rear, left and right. SideFolds stores rear, centre
    // and front for the left side, then the same three for the right side.
    bool Apply(UStaticMeshComponent* Body, uint32 Packed, uint8 Integrity, uint64 SideFolds=0,uint8 Broken=0);

private:
    static constexpr uint32 FallbackZoneCount=10;
    TWeakObjectPtr<UStaticMesh> Original;
    TWeakObjectPtr<UStaticMeshComponent> Glass;
    TStrongObjectPtr<UStaticMesh> OriginalGlass;
    TWeakObjectPtr<UStaticMeshComponent> Fallback[FallbackZoneCount];
    uint8 VisibleBroken=0;
    uint32 VisibleDamage=0;
    uint64 VisibleSideFolds=0;
};
