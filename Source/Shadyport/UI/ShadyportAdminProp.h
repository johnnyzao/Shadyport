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

    AShadyportAdminProp();
    static AShadyportAdminProp* Create(UWorld& World,const FVector& At,const FRotator& Facing,const FString& Path);
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    UPROPERTY(ReplicatedUsing=OnRep_Look) FString Path;
    bool bBuilt=false;
    UFUNCTION() void OnRep_Look();
    void Build();
};
