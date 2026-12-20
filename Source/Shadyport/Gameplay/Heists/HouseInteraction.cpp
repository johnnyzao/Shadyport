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
                    Box->OpeningUntil=0;
                    Box->ForceNetUpdate();
                }
                Home->Cycle.Locks[Index].Release(GetWorld()->GetTimeSeconds());
            }
        }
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
    if (!Home || !Runner || GetPawn()!=Runner || !State || Runner->Out() || Runner->Downed() ||
        Runner->HP+Runner->Armor<OpeningHealth || !Box->CanReach(*Runner) || !Home->Permitted(*Runner) || !ShadyportRoles::CanRob(*Runner))
    {
        Cancel();
        return;
    }
    const int32 Index=Box->FurnitureIndex;
    auto& Holder=Home->Opening[Index];
    if (Holder.IsValid() && Holder.Get()!=this) { Cancel(); return; }
    auto Spec=BahiaHeists::ContainerAt(Home->SiteId,Index);
    if (Spec.RequiredItem==109 && Home->DispatchCode!=0 &&
        Home->KnownCodes.FindRef(State->GetPlayerId())==Home->DispatchCode) Spec.RequiredItem=0;
    if (Box->bDrilling || Home->Cycle.Locks[Index].Open) Spec.RequiredItem=0;
    int32 Pick=FieldPack.IndexOfByPredicate([&](const FShadyportFieldItem& Item)
        {return Item.Kind==Spec.RequiredItem && Item.Count>0;});
    if (Pick==INDEX_NONE && Spec.RequiredItem==BahiaHeists::MedicalPass)
    {
        Pick=FieldPack.IndexOfByPredicate([](const FShadyportFieldItem& Item)
            {return Item.Kind==BahiaHeists::CrowbarKind && Item.Count>0;});
        if (Pick!=INDEX_NONE) Spec.RequiredItem=BahiaHeists::CrowbarKind;
    }
    if (Pick==INDEX_NONE && (Spec.RequiredItem==BahiaHeists::PolicePass || Spec.RequiredItem==109))
    {
        Pick=FieldPack.IndexOfByPredicate([](const FShadyportFieldItem& Item)
            {return Item.Kind==BahiaHeists::DrillKind && Item.Count>0;});
        if (Pick!=INDEX_NONE) Spec.RequiredItem=BahiaHeists::DrillKind;
    }
    if (Spec.RequiredItem && Pick==INDEX_NONE)
    {
        CityNotice(Spec.RequiredItem==BahiaHeists::PickKind ? TEXT("Lockpick required") :
            Spec.RequiredItem==BahiaHeists::CrowbarKind ? TEXT("Crowbar required") :
            Spec.RequiredItem==109 ? TEXT("Shipping code or drill required") :
            Spec.RequiredItem==BahiaHeists::MedicalPass ? TEXT("Medical pass or crowbar required") :
            Spec.RequiredItem==BahiaHeists::DrillKind ? TEXT("Drill required") :
            Spec.RequiredItem==BahiaHeists::PolicePass ? TEXT("Police pass or drill required") : TEXT("Matching safe key required"));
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
            Box->OpeningUntil=Now+Spec.OpenSeconds-Lock.Progress;
            Box->ForceNetUpdate();
        }
        // The first second mounts the drill. The site owns the rest of the cycle.
        if (Spec.RequiredItem==BahiaHeists::DrillKind && Lock.Progress>=1)
        {
            if (!SpendHeistTool(BahiaHeists::DrillKind)) { Cancel(); return; }
            Box->bDrilling=true;
            if (Home->SiteId==34 && Index==3)
                if (auto* Board=FindComponentByClass<UHeistMissions>()) Board->Opened(34,3);
            CityNotice(TEXT("Drill mounted"));
        }
        return;
    }
    Box->SetFurnitureState(Box->Stock.IsEmpty() ? 2 : 1);
    if (Home->SiteId==32 && Index<4)
        if (auto* Board=FindComponentByClass<UHeistMissions>()) Board->Opened(Home->SiteId,Index);
    Home->Crime(*Runner);
    if (BahiaHeists::IsControl(Home->SiteId,Index))
    {
        Home->DisableControl();
        CityNotice(Home->SiteId==29 ? TEXT("Cameras offline for 3 minutes") :
            Home->SiteStatus==2 ? TEXT("Police already notified") : TEXT("Alarm disabled"));
        Cancel();
        return;
    }
    ServerFieldAccess_Implementation(FieldAuthorityRequest,uint8(ShadyportFieldInventoryUI::EMode::Loot),Box);
}
