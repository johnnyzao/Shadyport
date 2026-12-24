#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShadyportRules.h"
#include "ShadyportGameMode.generated.h"

class AShadyportCharacter;
class AShadyportCar;

UCLASS()
class AShadyportGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    void RecoverInventoryCase(AShadyportCharacter* Player)
    {
        if (Holder.Get()==Player) DropCase(true);
    }
    AShadyportGameMode();
    virtual void InitGameState() override;
    // Every rename (login, setname) keeps the 3 to 14 character rule of the nametags.
    virtual void ChangeName(AController* Controller,const FString& NewName,bool bNameChange) override;
    void CityAction(AShadyportCharacter* Player, int32 Choice);
    void CityTick(float Dt);
    bool TradeAction(AShadyportCharacter* Player,bool Drop,AActor* Target);
    int32 AllocateFieldItem() { return NextFieldItem++; }
    void SpawnFieldCaches();
    void NoteBayConflict(FVector From,FVector To);
    bool IsBayClear(FVector At,const APawn* Ignore) const;
    TMap<int32,double> BayQuietUntil;
    int32 NextFieldItem=1;
    void TradeStep();
    double RefillAt[2]{};
    void ResetBank();
    void ClearJob(AShadyportCharacter* Player);
    double BankTimeout=0;
    virtual FString InitNewPlayer(APlayerController* PC,const FUniqueNetIdRepl& UniqueId,const FString& Options,const FString& Portal) override;
    void LeavePlay(AController* Exiting);
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void Logout(AController* Exiting) override;
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
    void Interact(AShadyportCharacter* Player, int32 ExpectedRevision, bool bDrop,AActor* Target=nullptr);
    // Back to an entrance. A runner who is still alive keeps health, plates, knock and supplies:
    // only a death or an explicit practice restart (bNewLife) begins a new life.
    void ResetRunner(AShadyportCharacter* Player,bool bNewLife=false);
    void Eliminate(AShadyportCharacter* Victim,bool bArrest=false);
    // Health reached zero from damage: knocked when a squad mate stands or the runner carries a syringe.
    void Fall(AShadyportCharacter* Victim);
    // Knocked squad mates die when nobody in the squad stands any more.
    void CheckSquadWipe(int32 Squad);
    bool SquadInteract(AShadyportCharacter* Player);
    void LeaveSquad(class AShadyportPlayerState* PS);
    int32 NextSquad=1;
    // Guild squads (ShadyportGuildTicket) by service id, mapped to room squad ids.
    TMap<FString,int32> GuildSquads;
    void JoinGuildSquad(class AShadyportPlayerState& PS,const FString& GuildSquad,const FString& Tag,const FString& Emblem);
    void Throw(AShadyportCharacter* Player,int32 ExpectedRevision);
#if !UE_BUILD_SHIPPING
    bool bBalcony=false;
    int32 Trial=0;
    int32 MetalHits=0;
    void PrepareTrial(int32 Mode);
    void StartTrial(bool Early=false);
#endif
    void AdvanceBag(float Dt);
    void Store(AShadyportCar* Car);
    void ReleaseCargo(AShadyportCar* Car);
    void AssignCargo(AShadyportCharacter* Player);
private:
    ShadyportRules::CaseState Rules;
    TWeakObjectPtr<AShadyportCharacter> Holder;
    FVector CaseStart = FVector(1000,0,265);
    FVector Flight = FVector::ZeroVector;
    double FlightEnd = 0;
    int32 FlightRevision=-1;
    FVector SafeBag = FVector(1000,0,265);
    bool AssignGarageVehicle(class AShadyportPlayerController& PC,int32 Variant,bool bEast,int32 Coat=0);
    void DropCase(bool bRecover);
    void Publish();
};
