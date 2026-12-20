#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HeistEvents.generated.h"

class AHeistParkedVan;
class AShadyportCharacter;
class AShadyportFieldCache;
class AShadyportHouse;

UCLASS()
class AHeistEvents : public AActor
{
    GENERATED_BODY()
public:
    AHeistEvents();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    static AHeistEvents* Find(UWorld* World);
    static FString EventName(int32 EventIndex);
    FString Summary() const;
    bool Marker(FVector& Point) const;
    // Called by the authorised server-side admin handler. No client RPC here.
    void AdminStart(int32 EventIndex);
    int32 Bonus(uint8 Kind,int32 BaseCredits) const;
    bool Blackout(FVector Point) const;
    bool ShipmentActive() const;
    bool Protects(int32 SiteId) const;
    void ReadCode(AShadyportCharacter& Runner,AShadyportFieldCache& Box);

private:
    // Deadline is the start during a warning and the end during an event.
    // No ticking countdown or server-only inventory is sent to clients.
    UPROPERTY(Replicated) int32 Index=INDEX_NONE;
    UPROPERTY(Replicated) int32 Variant=0;
    UPROPERTY(Replicated) FVector TargetPoint=FVector::ZeroVector;
    UPROPERTY(Replicated) double Deadline=0;
    UPROPERTY(Replicated) bool bStarted=false;

    double Now() const;
    int32 Active() const;
    FString Bulletin() const;
    void Announce();
    void Schedule();
    void Warn();
    bool Prepare(int32 EventIndex);
    void Start();
    bool AddLot();
    bool ParkVan();
    void CheckLot();
    void Finish();

    FTimerHandle Rotation, Transition, Watch;
    TWeakObjectPtr<AShadyportHouse> Home;
    TWeakObjectPtr<AShadyportFieldCache> Prize, ClueBox;
    TWeakObjectPtr<AHeistParkedVan> Van;
    int32 LotId=INDEX_NONE;
    FString PreviousTitle;
};
