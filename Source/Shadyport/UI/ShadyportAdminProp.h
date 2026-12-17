#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShadyportAdminProp.generated.h"

// An object placed from the admin inventory. Every machine builds the same meshes from the replicated look.
UCLASS(NotPlaceable)
class AShadyportAdminProp : public AActor
{
    GENERATED_BODY()
public:
    enum EShape : uint8 { Asset, Bag, Safe };

    AShadyportAdminProp();
    static AShadyportAdminProp* Create(UWorld& World,const FVector& At,const FRotator& Facing,const FString& Path,EShape Shape);
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    UPROPERTY(ReplicatedUsing=OnRep_Look) FString Path;
    UPROPERTY(ReplicatedUsing=OnRep_Look) uint8 Shape=Asset;
    bool bBuilt=false;
    UFUNCTION() void OnRep_Look();
    void Build();
};
