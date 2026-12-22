#include "ShadyportConnection.h"
#include "ShadyportHouse.h"
#include "Missions/HeistMissions.h"
#include "ShadyportCharacter.h"
#include "ShadyportFieldCache.h"
#include "ShadyportFieldInventoryUI.h"
#include "ShadyportRoles.h"
#include "ShadyportPlayerState.h"
#include "TimerManager.h"

void AShadyportPlayerController::ReleaseFurniture()
{
    GetWorldTimerManager().ClearTimer(FurnitureTimer);
    if (auto* Box=OpeningFurniture.Get())
    {
        if (auto* Home=Cast<AShadyportHouse>(Box->GetOwner()))
        {
            const int32 Index=Box->FurnitureIndex;
            if (Home->Opening[Index].Get()==this)
            {
                Home->Opening[Index].Reset();
                if (!Box->bDrilling)
                {
                    Box->SetOpening(0);
                }
                Home->Cycle.Locks[Index].Release(GetWorld()->GetTimeSeconds());
            }
        }
        else if (Box->FurnitureIndex==INDEX_NONE && Box->OpeningUntil>0) Box->SetOpening(0);
    }
    OpeningFurniture.Reset();
    OpeningRunner.Reset();
}

void AShadyportPlayerController::AdvanceFurniture()
{
    auto* Box=OpeningFurniture.Get();
    auto* Runner=OpeningRunner.Get();
    auto* Home=Box ? Cast<AShadyportHouse>(Box->GetOwner()) : nullptr;
    auto* State=GetPlayerState<AShadyportPlayerState>();
    const auto Cancel=[this]()
    {
        ReleaseFurniture();
        ClientFieldAccess(FieldAuthorityRequest,0);
    };
    if (Box && Box->FurnitureIndex==INDEX_NONE)
    {
        // A piece outside a heist site has no lock, owner or alarm. Only the hold counts.
        if (!Runner || GetPawn()!=Runner || Runner->Out() || Runner->Downed() ||
            Runner->HP+Runner->Armor<OpeningHealth || !Box->CanReach(*Runner))
        {
            Cancel();
            return;
        }
        const double Time=GetWorld()->GetTimeSeconds();
        if (!Box->FurnitureState)
        {
            if (Box->OpeningUntil<=0) Box->SetOpening(Time+Box->OpenSeconds());
            if (Time<Box->OpeningUntil) return;
            Box->SetFurnitureState(Box->Stock.IsEmpty() ? 2 : 1);
        }
        ServerFieldAccess_Implementation(FieldAuthorityRequest,uint8(ShadyportFieldInventoryUI::EMode::Loot),Box);
        return;
    }
    if (!Home || !Runner || GetPawn()!=Runner || !State || Runner->Out() || Runner->Downed() ||
        Runner->HP+Runner->Armor<OpeningHealth || !Box->CanReach(*Runner) || !Home->Permitted(*Runner) || !ShadyportRoles::CanRob(*Runner))
    {
        Cancel();
        return;
    }
    const int32 Index=Box->FurnitureIndex;
    auto& Holder=Home->Opening[Index];
    if (Holder.IsValid() && Holder.Get()!=this) { Cancel(); return; }
    auto Spec=BayHeists::ContainerAt(Home->SiteId,Index);
    if (Spec.RequiredItem==109 && Home->DispatchCode!=0 &&
        Home->KnownCodes.FindRef(State->GetPlayerId())==Home->DispatchCode) Spec.RequiredItem=0;
    if (Box->bDrilling || Home->Cycle.Locks[Index].Open) Spec.RequiredItem=0;
    int32 Pick=FieldPack.IndexOfByPredicate([&](const FShadyportFieldItem& Item)
        {return Item.Kind==Spec.RequiredItem && Item.Count>0;});
    if (Pick==INDEX_NONE && Spec.RequiredItem==BayHeists::MedicalPass)
    {
        Pick=FieldPack.IndexOfByPredicate([](const FShadyportFieldItem& Item)
            {return Item.Kind==BayHeists::CrowbarKind && Item.Count>0;});
        if (Pick!=INDEX_NONE) Spec.RequiredItem=BayHeists::CrowbarKind;
    }
    if (Pick==INDEX_NONE && (Spec.RequiredItem==BayHeists::PolicePass || Spec.RequiredItem==109))
    {
        Pick=FieldPack.IndexOfByPredicate([](const FShadyportFieldItem& Item)
            {return Item.Kind==BayHeists::DrillKind && Item.Count>0;});
        if (Pick!=INDEX_NONE) Spec.RequiredItem=BayHeists::DrillKind;
    }
    if (Spec.RequiredItem && Pick==INDEX_NONE)
    {
        CityNotice(Spec.RequiredItem==BayHeists::PickKind ? TEXT("Lockpick required") :
            Spec.RequiredItem==BayHeists::CrowbarKind ? TEXT("Crowbar required") :
            Spec.RequiredItem==109 ? TEXT("Shipping code or drill required") :
            Spec.RequiredItem==BayHeists::MedicalPass ? TEXT("Medical pass or crowbar required") :
            Spec.RequiredItem==BayHeists::DrillKind ? TEXT("Drill required") :
            Spec.RequiredItem==BayHeists::PolicePass ? TEXT("Police pass or drill required") : TEXT("Matching safe key required"),true);
        Cancel();
        return;
    }
    const double Now=GetWorld()->GetTimeSeconds();
    auto& Lock=Home->Cycle.Locks[Index];
    if (!Holder.IsValid())
    {
        if (Lock.User>=0) Lock.Release(Now);
        Holder=this;
        Home->Crime(*Runner);
    }
    if (Box->bDrilling && Now<Box->OpeningUntil) return;
    if (!Lock.Hold(Spec,State->GetPlayerId(),Now,true,[this](int Kind){return SpendHeistTool(uint8(Kind));}))
    {
        if (!Box->OpeningUntil)
        {
            Box->SetOpening(Now+Spec.OpenSeconds-Lock.Progress);
        }
        // The first second mounts the drill. The site owns the rest of the cycle.
        if (Spec.RequiredItem==BayHeists::DrillKind && Lock.Progress>=1)
        {
            if (!SpendHeistTool(BayHeists::DrillKind)) { Cancel(); return; }
            Box->bDrilling=true;
            if (Home->SiteId==34 && Index==3)
                if (auto* Board=FindComponentByClass<UHeistMissions>()) Board->Opened(34,3);
        }
        return;
    }
    Box->SetFurnitureState(Box->Stock.IsEmpty() ? 2 : 1);
    if (Home->SiteId==32 && Index<4)
        if (auto* Board=FindComponentByClass<UHeistMissions>()) Board->Opened(Home->SiteId,Index);
    Home->Crime(*Runner);
    if (BayHeists::IsControl(Home->SiteId,Index))
    {
        Home->DisableControl();
        CityNotice(Home->SiteId==29 ? TEXT("Cameras offline for 3 minutes") :
            Home->SiteStatus==2 ? TEXT("Police already notified") : TEXT("Alarm disabled"));
        Cancel();
        return;
    }
    ServerFieldAccess_Implementation(FieldAuthorityRequest,uint8(ShadyportFieldInventoryUI::EMode::Loot),Box);
}
