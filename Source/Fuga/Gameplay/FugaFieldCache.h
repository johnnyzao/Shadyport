#pragma once

#include "CoreMinimal.h"
#include "FugaFieldGrid.h"
#include "GameFramework/Actor.h"
#include "FugaFieldCache.generated.h"

class AFugaCharacter;
class UStaticMeshComponent;

UCLASS()
class AFugaFieldCache : public AActor
{
    GENERATED_BODY()
public:
    enum EKind : uint8 { House, Locker, Crate, Safe, Person };

    AFugaFieldCache();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual void BeginPlay() override;
    static AFugaFieldCache* Nearby(const AFugaCharacter& Runner);
    static AFugaFieldCache* Create(UWorld& World, EKind Kind, const FVector& Position,
        const FString& Name, TArray<FFugaFieldItem> Contents);
    bool CanReach(const AFugaCharacter& Runner) const;
    static const TCHAR* Label(EKind Kind);

    UPROPERTY(Replicated)
    FString Title;
    UPROPERTY(ReplicatedUsing=OnRep_Kind)
    uint8 Kind=House;
    TArray<FFugaFieldItem> Stock;

private:
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Mesh;
    UFUNCTION()
    void OnRep_Kind();
};
