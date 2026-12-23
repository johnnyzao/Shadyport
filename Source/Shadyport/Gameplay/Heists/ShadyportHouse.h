#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HeistCatalog.h"
#include "ShadyportHouse.generated.h"

class AShadyportFieldCache;
class AShadyportCharacter;
class AHeistSecurity;
struct FHeistMissionReservation;

UCLASS()
class AShadyportHouse : public AActor
{
    GENERATED_BODY()
public:
    AShadyportHouse();
    UPROPERTY(Replicated)
    int32 SiteId=0;
    UPROPERTY(Replicated)
    FVector SitePoint=FVector::ZeroVector;
    UPROPERTY(Replicated)
    uint8 SiteStatus=0;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    virtual void BeginPlay() override;
    BayHeists::HouseCycle Cycle;
    TWeakObjectPtr<APlayerController> Opening[20];
    double CamerasOffUntil=0;
    // Only stock generated during this cycle can advance a mission.
    uint64 LootCycle=0;
    TMap<int32,int32> OriginalUnits;
    // At most one mission prop per house (wardrobe or warehouse pallet).
    TWeakPtr<FHeistMissionReservation> MissionProp;
    bool AdminCommand(int32 Action,AShadyportCharacter& Runner);
    void DisableControl();
    // Nothing is left in any container.
    bool Emptied() const;
    bool AddEventLoot(int32 Index,uint8 Kind,int32 Count);
    void RefreshCode();
    bool GrantCode(AShadyportCharacter& Runner);
    UFUNCTION() void OnRep_Alarm();
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(ReplicatedUsing=OnRep_Alarm) double SirenEnds=0;
    TWeakObjectPtr<class UAudioComponent> Siren;
    FTimerHandle SirenTimer;
    bool Permitted(AShadyportCharacter& Runner) const;
    bool Resolve(AShadyportCharacter& Officer);
    int32 DispatchCode=0;
    TMap<int32,int32> KnownCodes;
    double CloseAt=0;
    TWeakObjectPtr<AHeistSecurity> Security;
#if !UE_BUILD_SHIPPING
    void TestLockdown();
#endif
    void Crime(AShadyportCharacter& Runner,bool bTaken=false);
private:
    TArray<TWeakObjectPtr<AShadyportFieldCache>> Boxes;
    FTimerHandle Maintenance;
    double AlertEnds=0;
    void Publish(uint8 Status);
    void Check();
    void Fill();
};
