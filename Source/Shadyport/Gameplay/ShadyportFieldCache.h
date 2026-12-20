#pragma once

#include "CoreMinimal.h"
#include "ShadyportFieldGrid.h"
#include "GameFramework/Actor.h"
#include "ShadyportFieldCache.generated.h"

class AShadyportCharacter;
class UStaticMeshComponent;

UCLASS()
class AShadyportFieldCache : public AActor
{
    GENERATED_BODY()
public:
    enum EKind : uint8 { House, Locker, Crate, Safe, Person };

    AShadyportFieldCache();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual void BeginPlay() override;
    static AShadyportFieldCache* Nearby(const AShadyportCharacter& Runner);
    static AShadyportFieldCache* Create(UWorld& World, EKind Kind, const FVector& Position,
        const FString& Name, TArray<FShadyportFieldItem> Contents, FRotator Rotation=FRotator::ZeroRotator);
    bool CanReach(const AShadyportCharacter& Runner) const;
    static const TCHAR* Label(EKind Kind);

    UPROPERTY(Replicated)
    FString Title;
    UPROPERTY(ReplicatedUsing=OnRep_Furniture)
    int32 FurnitureIndex=INDEX_NONE;
    UPROPERTY(ReplicatedUsing=OnRep_Furniture)
    int32 HeistSite=INDEX_NONE;
    UPROPERTY(ReplicatedUsing=OnRep_Furniture)
    uint8 FurnitureState=0;
    UPROPERTY(Replicated)
    double OpeningUntil=0;
    UPROPERTY(ReplicatedUsing=OnRep_Furniture)
    bool bAlertLight=false;
    void SetAlertLight(bool Enabled);
    bool bDrilling=false;
    void SetFurnitureState(uint8 State);
    UPROPERTY(ReplicatedUsing=OnRep_Kind)
    uint8 Kind=House;
    TArray<FShadyportFieldItem> Stock;

private:
    UFUNCTION()
    void OnRep_Furniture();
    TArray<TWeakObjectPtr<UStaticMeshComponent>> FurnitureParts;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Mesh;
    UFUNCTION()
    void OnRep_Kind();
};
