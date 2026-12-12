#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FugaScenery.generated.h"

// A single batch of decorative geometry, saved with the map by build_baia.py.
// Movement, queries and replication remain on the original level geometry.
UCLASS()
class AFugaScenery : public AActor
{
    GENERATED_BODY()
public:
    AFugaScenery();
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Fuga")
    TObjectPtr<class UHierarchicalInstancedStaticMeshComponent> Pieces;
};
