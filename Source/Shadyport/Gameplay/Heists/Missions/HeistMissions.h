#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HeistMissions.generated.h"

struct FHeistMissionRun;
class AShadyportPlayerController;
class AShadyportCharacter;

// On the owning PlayerController. Clients choose an offer, never a site,
// objective count, team, timestamp, item or amount to credit.
UCLASS()
class UHeistMissions final : public UActorComponent
{
    GENERATED_BODY()
public:
    UHeistMissions();
    void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    void TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Tick) override;
    void BeginPlay() override;
    void EndPlay(const EEndPlayReason::Type Reason) override;

    FString OfferName(int32 Slot) const;
    FString OfferDetail(int32 Slot) const;
    FString ActiveName() const;
    FString ProgressText() const;
    void Choose(int32 Slot);
    void CancelMission();
    void NextOffers();
    static FString MissionName(int32 Id);
    void AdminMission(int32 Id);

    // Server inventory, once per committed destination. Record the original
    // fraction after debiting OriginalUnits. MoveUnits handles the rest of a
    // merge (including deposits), or consumption with ToId == 0.
    void Record(int32 SiteId,int32 Kind,int32 Count,int32 Value,int32 ItemId,int32 IntoId);
    void MoveUnits(int32 FromId,int32 ToId,int32 Count);
    void Sale(int32 Value);
    void Alarm(int32 SiteId);
    void Opened(int32 SiteId,int32 Index);
    void Seen(int32 SiteId);
    void Reported(AShadyportCharacter* Suspect);
    static void Arrested(AShadyportPlayerController* Officer,AShadyportCharacter* Suspect,int32 SeizedValue);
    bool DeliverParcel();

private:
    UFUNCTION(Server,Reliable) void ServerChoose(int32 Slot,uint8 OfferedProfile,uint8 Page);
    UFUNCTION(Server,Reliable) void ServerAdminMission(int32 Id);
    UFUNCTION(Server,Reliable) void ServerCancel(int32 Revision);
    // How a job ended, for the trust of whoever offered it. Only the server knows.
    enum EOutcome : uint8 { JobDone, JobLost, JobDropped };
    UFUNCTION(Client,Reliable) void ClientOutcome(uint8 Task,uint8 Outcome);
    void Tell(EOutcome Outcome);
    // On the owner: the job accepted on the phone starts by itself once the player can work.
    void PhoneJob();
    FTimerHandle Phone;
    double NextPhone=0;

    UPROPERTY(Replicated) uint8 Active=0;
    UPROPERTY(Replicated) int32 Serial=0;
    UPROPERTY(Replicated) FString Status;
    UPROPERTY(Replicated) double ReadyAt=0;
    UPROPERTY(Replicated) double RespondBy=0;
    UPROPERTY(Replicated) FVector Destination=FVector::ZeroVector;

    TSharedPtr<FHeistMissionRun> Run;
    double NextChoice=0;
    uint8 OfferPage=0;
    uint8 PageForProfile() const;
    void BeginMission(int32 Id,int32 Slot);
    AShadyportPlayerController* Controller() const;
    uint8 Profile() const;
    double Now() const;
    bool Eligible() const;
    void Leave(const FString& Result);
    void Finish(const TCHAR* Failure=nullptr);
    void Update();
};
