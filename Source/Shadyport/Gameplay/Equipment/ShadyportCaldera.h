#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShadyportCaldera.generated.h"

class AShadyportCharacter;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;

namespace Caldera
{
    // One flight for the projectile and its preview.
    struct FFlight
    {
        FVector Position=FVector::ZeroVector, Velocity=FVector::ZeroVector;
        double Age=0.;
        // Speed into the surface touched in the last step, 0 without a contact.
        double Struck=0.;
        int32 Bounces=0;
        bool bResting=false;
    };
    enum EKind : uint8 { Mist, Shock, Light, Fire, Flare, Gas, Decoy, Count };
    // Keep legacy wire, inventory and shader IDs stable.
    inline constexpr EKind Active[]={Mist,Shock,Light,Gas};
    inline constexpr bool IsActive(int32 K) { return K==Mist || K==Shock || K==Light || K==Gas; }
    const TCHAR* Label(int32 Kind);
    FLinearColor Color(int32 Kind);
    UStaticMesh* Model(int32 Kind);
    bool Obscured(UWorld* World,FVector From,FVector To);
    bool CanSee(const AShadyportCharacter& Observer,FVector Target);
    void Cut(UWorld* World,FVector Start,FVector End);
}

UCLASS()
class AShadyportCloud : public AActor
{
    GENERATED_BODY()
public:
    AShadyportCloud();
    virtual void PostNetInit() override;
    void Launch(AShadyportCharacter& Player,uint8 Type,FVector Velocity);
    UFUNCTION(NetMulticast, Reliable) void PlayThrowCue(FVector_NetQuantize10 Point,bool bImpact);
    virtual void Tick(float Dt) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(Replicated) uint8 Kind=0;
    UPROPERTY(Replicated) double ActiveAt=-1;
    UPROPERTY(Replicated) FVector_NetQuantize10 Origin;
    UPROPERTY(Replicated) double ReleasedAt=-1.;
    UPROPERTY(Replicated) double ShotAt=-10;
    UPROPERTY(Replicated) double BlastAt=-10;
    UPROPERTY(Replicated) FVector_NetQuantize10 CutPoint;
    UPROPERTY(Replicated) FVector_NetQuantizeNormal CutDir;
    UPROPERTY(Replicated) bool bSourceEast=false;
    bool Dense(FVector Point,double Now) const;
    double Clock() const;
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Item;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Volume;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Material;
    UPROPERTY() TObjectPtr<UPointLightComponent> Glow;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Sparks;
    Caldera::FFlight Flight;
    double FlightRemainder=0;
    FQuat Spin=FQuat::Identity;
    FVector SpinAxis=FVector::ZeroVector, LastHeading=FVector::ZeroVector;
    TOptional<FVector> PreviousTrailPoint;
    FVector VisualOffset=FVector::ZeroVector;
    double NextPulse=0,LastCut=-10;
    double LocalBurstAt=-1;
    bool bSawFlight=false;
    bool bShown=false,bPopped=false;
    void Fly(float Dt);
    void Burst();
    void Affect();
    void Present(double Now);
};
