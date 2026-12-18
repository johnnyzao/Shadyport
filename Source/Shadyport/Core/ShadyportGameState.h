#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "ShadyportGameState.generated.h"

class UAudioComponent;
class USoundBase;
class UStaticMeshComponent;
class AShadyportCharacter;
class AShadyportCar;

struct FShadyportKill
{
    FString Killer,Victim,Assist;
    // Guild tag (sigla) of each name, as on the nametag, or empty without a guild.
    FString KillerTag,VictimTag,AssistTag;
    // Packed guild emblem of each name (ShadyportGuildEmblem::PackLook), or -1 without a guild.
    int32 KillerLook=-1,VictimLook=-1,AssistLook=-1;
    int32 KillerJob=0,VictimJob=0,AssistJob=0;
    bool Head=false,Smoke=false,Blind=false,FlashAssist=false;
    uint8 WeaponId=255;
    double At=0;
};

struct FShadyportLightTrail
{
    FVector Start, End;
    float Life=0;
};

UCLASS()
class AShadyportGameState : public AGameStateBase
{
    GENERATED_BODY()
public:
    TSharedPtr<struct FShadyportBlock> Block;
    UPROPERTY(Replicated) bool bCity = false;
    // Alpha-Tester room in Pátio da Foz. Set once by the server.
    UPROPERTY(Replicated) bool bAlpha = false;
    UPROPERTY(Replicated) bool bSealBroken = false;
    UPROPERTY(Replicated) int32 Carrier = -1;
    UPROPERTY(Replicated) int32 Revision = 0;
    UPROPERTY(Replicated) FVector Bag = FVector(1000,0,265);
    UPROPERTY(Replicated) FVector Pier = FVector(16700,0,100);
    UPROPERTY(Replicated) double StartSeconds = -1;
    UPROPERTY(Replicated) int32 HoldStart = -1;
    UPROPERTY(Replicated) TObjectPtr<AShadyportCharacter> Courier;
    UPROPERTY(Replicated) TObjectPtr<AShadyportCar> Cargo;
    UPROPERTY(Replicated) bool bLocked = true;
    UPROPERTY(Replicated) bool bFlying = false;
    UPROPERTY(Replicated) float BagYaw = 0;
    UPROPERTY(Replicated) int32 BotCount = 0;
    UPROPERTY(Replicated) FVector Beacon = FVector(1000,0,265);
    UPROPERTY(Replicated) double BeaconTime = 0;
    int32 Elapsed() const;
    void ShowTrail(FVector Start,FVector End,int32 Design);
    UFUNCTION(NetMulticast,Unreliable)
    void CaseSound(uint8 Cue,FVector_NetQuantize At);
    TArray<FShadyportKill> Kills;
    UFUNCTION(NetMulticast,Reliable)
    void AnnounceKill(const FString& KillerName,const FString& KillerTag,int32 KillerLook,uint8 KillerRole,
                      const FString& VictimName,const FString& VictimTag,int32 VictimLook,uint8 VictimRole,
                      const FString& AssistName,const FString& AssistTag,int32 AssistLook,uint8 AssistRole,
                      bool bHead,bool bSmoke,bool bBlind,uint8 WeaponId);
    double LastBounceAudio=-1.0;
    virtual void Tick(float Dt) override;
    AShadyportGameState();
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> CaseVisual;
    void PrepareEffects();
    UPROPERTY() TArray<TObjectPtr<USoundBase>> RoundSounds;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> CaseSounds;
    UPROPERTY() TObjectPtr<class UAudioComponent> HarbourAudio;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Trails;
    UPROPERTY() TArray<TObjectPtr<class UMaterialInterface>> TrailPaint;
    FShadyportLightTrail TrailState[12];
    int32 NextTrail=0;
    FTimerHandle VisualTimer;
    FTimerHandle HarbourTimer;
    bool bLastLocked=true;
};
