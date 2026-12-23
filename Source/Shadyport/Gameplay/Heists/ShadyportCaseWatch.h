#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ShadyportRecordRules.h"
#include "ShadyportCaseWatch.generated.h"

class AShadyportCar;
class AShadyportCharacter;
class AShadyportFieldCache;
class AShadyportHouse;
class AShadyportPlayerController;

// What the police learn about one player during a visit. On the owning PlayerController: the server collects the facts
// and sends the player only what they prove. The rules are Core/ShadyportRecordRules.h, the file Core/ShadyportRecord.h.
UCLASS()
class UShadyportCaseWatch final : public UActorComponent
{
    GENERATED_BODY()
public:
    UShadyportCaseWatch();
    virtual void BeginPlay() override;
    virtual void TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Tick) override;

    // Server. Null for bots, for who is not a thief and where nothing counts: the TestZone and the Alpha-Tester rooms.
    static UShadyportCaseWatch* Of(const AController* Player);
    static UShadyportCaseWatch* Of(const AShadyportCharacter& Runner);
    // The police were told about this place: it goes to whoever set the alarm off.
    static void Raised(AShadyportHouse& Home);

    // Facts without more to look at go straight to the rules.
    ShadyportRecord::FNight Night;
    void Took(AShadyportHouse& Home,AShadyportFieldCache& Box,uint8 Kind);
    void Sold(int32 Credits);
    void Stowed(const AShadyportCar& Car);

private:
    UFUNCTION(Client,Reliable) void ClientNotes(const TArray<FIntPoint>& Notes);
    AShadyportPlayerController* Controller() const;
    int32 Gold() const;
    void Look(AShadyportCharacter& Runner);
    void Follow(AShadyportCar& Car,const AShadyportCharacter& Runner);

    // The item leaves its container after the note is taken, so the container is looked at on the next tick.
    struct FTaken
    {
        ShadyportRecord::FTake What;
        TWeakObjectPtr<AShadyportHouse> Home;
        TWeakObjectPtr<AShadyportFieldCache> Box;
    };
    TArray<FTaken> Taken;
    TMap<int32,TWeakObjectPtr<AShadyportHouse>> Places;     // where the rare objects of tonight came from
    TWeakObjectPtr<AShadyportHouse> Alarm;      // last place that rang because of this player
    TWeakObjectPtr<AShadyportCharacter> Body;
    int32 Bank=0;                               // bank of the river: 1 Porto, 2 Gaia, 0 not known
    bool bHadArmour=false;
};
