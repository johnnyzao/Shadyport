#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShadyportScenery.generated.h"

// A single batch of decorative geometry, saved with the map by build_porto_gaia.py.
// Movement, queries and replication remain on the original level geometry.
UCLASS()
class AShadyportScenery : public AActor
{
    GENERATED_BODY()
public:
    AShadyportScenery();
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Shadyport")
    TObjectPtr<class UHierarchicalInstancedStaticMeshComponent> Pieces;
};
