#pragma once

#include "CoreMinimal.h"
#include "Farm/ShadyportFarmApi.h"

class AHUD;
class APawn;
class AShadyportPlayerController;
class UCanvas;

// Owned by the local basement stations. The store is the sole source of inventory and progress.
struct FShadyportFarmPanel
{
    enum class EPage : uint8 { Processing, Weapons, Upgrades, Shelf, Locker, Cargo };

    bool IsOpen() const { return bOpen; }
    void Open(AShadyportPlayerController& PC,EPage Page);
    void Close(AShadyportPlayerController& PC);
    void Returned(const ShadyportFarm::Report& Report);
    void Tick(AShadyportPlayerController& PC,ShadyportFarm::Store& Farm,ShadyportFarm::Wallet& Account,ShadyportFarm::Time Now);
    void Draw(AHUD& HUD,UCanvas& Canvas,const AShadyportPlayerController& PC,const ShadyportFarm::State& State) const;

private:
    EPage Station=EPage::Processing;
    TWeakObjectPtr<APawn> Suspended;
    bool bOpen=false,bAwaitRelease=false,bError=false;
    int32 Tab=0,Row=0,Credits=INDEX_NONE;
    uint64 OpenFrame=0;
    ShadyportFarm::Time BalanceAt=-1,HeldBag=0;
    double HoldStart=0,FeedbackUntil=0,ReturnUntil=0,ChangedAt=0;
    ShadyportFarm::Report Summary{};
    FString Feedback;
};
