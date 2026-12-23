#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BankVault.h"
#include "HeistSecurity.generated.h"

class AShadyportCharacter;
class AShadyportHouse;
class AShadyportFieldCache;
class UPointLightComponent;
class UStaticMeshComponent;

UCLASS()
class AHeistSecurity : public AActor
{
    GENERATED_BODY()
public:
    AHeistSecurity();
    static AHeistSecurity* Install(AShadyportHouse* Home);
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void Observe(AShadyportCharacter& Runner);
    void Shot(AShadyportCharacter& Shooter,const FHitResult& Hit);
    void Lockdown();
    void ResetSecurity();
    bool Permitted(AShadyportCharacter& Runner) const;
    // Runners inside right now, at the places with a guarded door.
    int32 Entered() const { return Admitted.Num(); }
    bool DoorOpen(int32 Side) const;
    bool CameraIntact(int32 Index) const;
    bool UseVault(AShadyportCharacter& Runner,AShadyportFieldCache* Panel);
    bool GateReady() const;
    bool GoldReady() const;
    bool DrillJammed() const;
    double DrillProgress() const;
#if !UE_BUILD_SHIPPING
    int32 TestVaultSymbol(int32 Step) const;
#endif

private:
    UPROPERTY(Replicated) int32 SiteId=0;
    // Bits 0..3 are open doors, 4..5 are destroyed cameras.
    UPROPERTY(ReplicatedUsing=ApplyState) uint8 StateBits=0;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Doors;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> GateBars;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Cameras;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Lenses;
    UFUNCTION() void ApplyState();
    void Publish(uint8 Next);

    BayHeists::BankVault Vault;
    UPROPERTY(ReplicatedUsing=ApplyVault) uint8 VaultPhase=0;
    UPROPERTY(Replicated) double DrillClock=0;
    UPROPERTY() TObjectPtr<UPointLightComponent> DrillLight;
    TWeakObjectPtr<AShadyportFieldCache> DrillPanel;
    UFUNCTION() void ApplyVault(uint8 OldPhase);
    void PublishVault();
    void NotifyCrew(const FString& Message) const;

    FTimerHandle DoorTimer;
    bool bLocked=false;
    TMap<TWeakObjectPtr<AShadyportCharacter>,FVector> Previous;
    TSet<TWeakObjectPtr<AShadyportCharacter>> Admitted;
    void CheckDoors();
    bool CanEnter(AShadyportCharacter& Runner,int32 Side) const;
    bool Enter(AShadyportCharacter& Runner,int32 Side);
};
