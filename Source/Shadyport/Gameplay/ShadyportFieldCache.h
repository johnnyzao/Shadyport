#pragma once

#include "CoreMinimal.h"
#include "ShadyportFieldGrid.h"
#include "GameFramework/Actor.h"
#include "ShadyportFieldCache.generated.h"

class AShadyportCharacter;
class UAudioComponent;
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
    virtual void Tick(float Delta) override;
    static AShadyportFieldCache* Nearby(const AShadyportCharacter& Runner);
    static AShadyportFieldCache* Create(UWorld& World, EKind Kind, const FVector& Position,
        const FString& Name, TArray<FShadyportFieldItem> Contents, FRotator Rotation=FRotator::ZeroRotator);
    // Point the reach is measured to. Standalone pieces stand on the ground, so theirs is raised to mid height.
    FVector Handle() const;
    // Where an item lies inside the open top drawer. False for furniture without drawn drawers.
    bool LootPoint(FVector& Point) const;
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
    UPROPERTY(ReplicatedUsing=OnRep_Furniture)
    double OpeningUntil=0;
    void SetOpening(double Until);
    // Seconds the use key is held to open this piece. Zero opens at once.
    int32 OpenSeconds() const;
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
    // Drawers follow the hold on each client. Slid is the drawn travel, from 0 to 1.
    TWeakObjectPtr<UStaticMeshComponent> SlidingDrawers;
    double Slid=0;
    double DrawerTravel() const;
    // One pull per hold. Letting go early fades it out.
    void SoundDrawers();
    TWeakObjectPtr<UAudioComponent> PullVoice;
    bool bPulled=false;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Mesh;
    UFUNCTION()
    void OnRep_Kind();
};
