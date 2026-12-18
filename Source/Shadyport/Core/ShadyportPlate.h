#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShadyportRules.h"
#include "ShadyportPlate.generated.h"

class UStaticMeshComponent;

UCLASS()
class AShadyportPlate : public AActor
{
    GENERATED_BODY()
public:
    AShadyportPlate();
    virtual void Tick(float Dt) override;
    float TiltDegrees() const { return Angle; }
    int32 Segments() const { return Remaining; }
    virtual void BeginPlay() override;
    bool RegisterHit(bool& bCleared);
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Board;
    UPROPERTY() TObjectPtr<USceneComponent> Hinge;
    UPROPERTY() TObjectPtr<class UStaticMesh> Disc;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Lamps;
    UPROPERTY() TObjectPtr<class UMaterialInterface> LitLamp;
    UPROPERTY() TObjectPtr<class UMaterialInterface> DarkLamp;
    UPROPERTY(ReplicatedUsing=OnRep_Cleared) uint8 Remaining = 3;
    float Angle=0, AngularSpeed=0;
    UFUNCTION() void OnRep_Cleared();
    FTimerHandle ResetTimer;
    ShadyportRules::Plate Counter;
};
