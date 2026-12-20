#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HeistParkedVan.generated.h"

// Scenery only. No driver seats, garage ownership, engine simulation or second boot inventory.
UCLASS()
class AHeistParkedVan : public AActor
{
    GENERATED_BODY()
public:
    AHeistParkedVan();
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    void Unlock();

private:
    UPROPERTY(ReplicatedUsing=ApplyDoors) bool bUnlocked=false;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Doors;
    UFUNCTION() void ApplyDoors();
};
