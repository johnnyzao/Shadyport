#include "ShadyportTrade.h"
#include "ShadyportMaps.h"
#include "ShadyportShops.h"
#include "ShadyportRoles.h"
#include "Heists/TierTwo.h"
#include "ShadyportConnection.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportCar.h"
#include "ShadyportRepair.h"
#include "ShadyportDownRules.h"
#include "ShadyportConsume.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
    const TCHAR* Refusal(ShadyportTrade::Result Result)
    {
        switch (Result)
        {
        case ShadyportTrade::Full: return TEXT("No space. Store an item first.");
        case ShadyportTrade::Poor: return TEXT("Insufficient balance");
        case ShadyportTrade::Already: return TEXT("You already carry this item");
        case ShadyportTrade::Missing: return TEXT("Item not in cargo");
        default: return TEXT("Invalid request");
        }
    }

    bool PaceAllowed(const AShadyportCharacter& P,int32 Id)
    {
        // The syringe is the only supply a knocked runner can use, and only while knocked.
        if (Id==ShadyportTrade::Syringe) return P.Downed();
        // In a seat every supply works, at any speed. The repair kit is only for outside the car.
        if (P.Ride) return !P.Out() && (ShadyportTrade::TrialKit(Id) || (Id>ShadyportTrade::RepairKit && Id<ShadyportTrade::Count));
        if (ShadyportTrade::TrialKit(Id)) return P.OnFootNow();
        return P.OnFootNow() && ShadyportTrade::CanContinueUse(Id,
            P.GetCharacterMovement()->IsMovingOnGround(),P.GetVelocity().Size2D());
    }
}

void AShadyportPlayerController::FinishOrder(int32 Id,bool Store)
{
    using namespace ShadyportTrade;
    if (!Store && !Wear(Id) && !FieldFitsTradeItem(uint8(Id)))
    {
        CityNotice(TEXT("No space in backpack"),true);
        return;
    }
    const int32 Balance=Wallet.Credits;
    const auto Result=Order(Wallet,Id,Goods().Load(),Store,bFieldReady);
    if (Result!=Ok) { CityNotice(Refusal(Result),true); return; }
    if (bFieldReady)
        if (auto* PawnRunner=Cast<AShadyportCharacter>(GetPawn())) SyncFieldPack(*PawnRunner);
    if (auto* PS=GetPlayerState<AShadyportPlayerState>())
    {
        PS->MarketPack=uint8(Wallet.Pack);
        PS->ForceNetUpdate();
    }
    if (Id>=Harbor && Id<=Riverside)
        if (auto* Runner=Cast<AShadyportCharacter>(GetPawn())) UpdateMarketVest(*Runner,uint8(Wallet.Vest),true);
    CityNotice(FString::Printf(TEXT("%s   /   %s"),ItemName(Id),Store ? TEXT("Stored in the shop") :
        Wear(Id) ? TEXT("Equipped") : TEXT("Added to cargo")));
    ClientStatement(Wallet.Encode(),-2,Balance-Wallet.Credits);
}

void AShadyportPlayerController::ServerTrade_Implementation(int32 Id,bool Store,bool Use)
{
    ProcessTrade(Id,Store,Use,0);
}

void AShadyportPlayerController::ProcessTrade(int32 Id,bool Store,bool Use,int32 ItemId)
{
    if (Use && Id==ShadyportTrade::RepairKit && (!ItemId || !FieldShortcuts.Contains(ItemId))) return;
    using namespace ShadyportTrade;
    const auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    auto* P=Cast<AShadyportCharacter>(GetPawn());
    const double Now=GetWorld()->GetTimeSeconds();
    // Check the full RPC id before narrowing it to a field kind.
    const bool bTool=Id==BayHeists::PickKind || Id==BayHeists::CrowbarKind || Id==BayHeists::DrillKind;
    if (!GS || !GS->bCity || GS->Block || !bHasBase || !P || P->Out() ||
        (P->Ride && (!Use || Store || Id<=RepairKit || Id>=Count)) ||
        (!P->Ride && !(P->OnFootNow() || (Use && Id==Syringe && P->Downed()))) ||
        (!Valid(Id) && !bTool) || Applying || Now<NextTrade) return;
    if (bTool && (!HasAuthority() || Store || Use || ItemId || bVaultRejected || VaultSale || VaultPicks ||
        !bFieldReady || GS->bAlpha || !ShadyportRoles::CanRob(*P) || !Wallet.Check())) return;
    NextTrade=Now+.15;
    if (Use)
    {
        if (!Store && Amount(Wallet.Carry,Id))
        {
            StartUse(*P,Id);
            FieldApplying=Applying==Id ? ItemId : 0;
        }
        return;
    }
    if (!ShadyportMaps::AtMarket(GetWorld(),P->GetActorLocation())) return;
    if (bTool)
    {
        const uint8 Kind=uint8(Id);
        const auto Def=ShadyportFieldGrid::Describe(Kind);
        const int32 Cost=ShadyportShops::Price(ShadyportShops::EShop::Legal,Kind,Def.Rarity);
        if (Cost<=0) return;
        if (Wallet.Credits<Cost) { CityNotice(Refusal(Poor),true); return; }
        // Grant is all-or-nothing, including partial stacks. Only the debit belongs in the vault.
        if (!GrantHeistItem(Kind)) { CityNotice(TEXT("No space in backpack"),true); return; }
        Wallet.Credits-=Cost;
        CityNotice(FString::Printf(TEXT("%s   /   %s"),*Def.Name,TEXT("Added to cargo")));
        ClientStatement(Wallet.Encode(),-2,Cost);
        return;
    }
    if (Id>=Harbor && Id<=Riverside && !Store)
    {
        if (Wallet.Vest==Id) { CityNotice(TEXT("You are already wearing this vest"),true); return; }
        Kit Trial=Wallet;
        const auto Result=Order(Trial,Id,Goods().Load(),false,bFieldReady);
        if (Result!=Ok) { CityNotice(Refusal(Result),true); return; }
        StartUse(*P,Id);
        return;
    }
    FinishOrder(Id,Store);
}

void AShadyportPlayerController::BeginSyringeHold(AShadyportCharacter& Runner)
{
    using namespace ShadyportTrade;
    if (!HasAuthority() || GetPawn()!=&Runner || !Runner.Downed() || Runner.Rescuer || Applying || Runner.Consuming) return;
    const bool bPersonal=Amount(Wallet.Carry,Syringe)>0;
    const auto Carried=FieldCarried();
    const auto* Item=Carried.FindByPredicate([bPersonal](const FShadyportFieldItem& Entry)
        { return Entry.Kind==Syringe && (!Entry.bPersonal || bPersonal); });
    if (!Item && !bPersonal) return;
    // While idle after a release, ConsumeEnd is the server time when progress reaches zero.
    const double Saved=Runner.ConsumeStart==0 ? FMath::Clamp(Runner.ConsumeEnd-Runner.Clock(),0.,ShadyportDown::SyringeSeconds) : 0.;
    StartUse(Runner,Syringe);
    if (Applying!=Syringe) return;
    FieldApplying=Item ? Item->Id : 0;
    Runner.ConsumeStart-=Saved;
    Runner.ConsumeEnd-=Saved;
    ApplyEnd=Runner.ConsumeEnd;
    bHoldingSyringe=true;
}

void AShadyportPlayerController::EndSyringeHold(AShadyportCharacter& Runner)
{
    if (!bHoldingSyringe || Applying!=ShadyportTrade::Syringe || GetPawn()!=&Runner) return;
    bHoldingSyringe=false;
    const double Now=Runner.Clock();
    if (Now>=ApplyEnd) return;
    const bool bInterrupted=Runner.DownHP<HealthAtUse || Runner.Armor<ArmorAtUse;
    Runner.ConsumeEnd=bInterrupted ? 0. : Now+FMath::Clamp(Now-Runner.ConsumeStart,0.,ShadyportDown::SyringeSeconds);
    Applying=FieldApplying=0;
    ApplyEnd=Runner.ConsumeStart=0;
    Runner.Consuming=0;
    Runner.ForceNetUpdate();
    ForceNetUpdate();
}

void AShadyportPlayerController::ClientUseInterrupted_Implementation(int32 ItemId,uint8 Kind)
{
    InterruptedItemId=ItemId;
    InterruptedKind=Kind;
    InterruptedAt=GetWorld()->GetTimeSeconds();
}

void AShadyportPlayerController::CancelUseOnShot(AShadyportCharacter& Runner)
{
    if (!HasAuthority() || GetPawn()!=&Runner) return;
    // The hands leave the lock, so the piece stays closed.
    if (Runner.UnlockStart>0. && OpeningFurniture.IsValid())
    {
        ReleaseFurniture();
        ClientFieldAccess(FieldAuthorityRequest,0);
    }
    if (ShadyportConsume::ShotCancels(Applying)) InterruptUse(Runner);
}

void AShadyportPlayerController::DropUse(AShadyportCharacter& Runner)
{
    if (HasAuthority() && GetPawn()==&Runner && Applying && Applying!=ShadyportTrade::Syringe) InterruptUse(Runner);
}

void AShadyportPlayerController::InterruptUse(AShadyportCharacter& Runner)
{
    ClientUseInterrupted(FieldApplying,Applying);
    Applying=FieldApplying=0;
    ApplyEnd=Runner.ConsumeStart=Runner.ConsumeEnd=0;
    Runner.Consuming=0;
    Runner.ForceNetUpdate();
    ForceNetUpdate();
}

double AShadyportCharacter::RecoveryWait(int32 Id,double Now,float& Duration) const
{
    using namespace ShadyportTrade;
    double End=0.;
    Duration=0;
    if (Id==Adrenaline) { End=AdrenalineReady; Duration=float(AdrenalineCooldown); }
    else if (Id==Regenerator && RegeneratorStart>=0.)
    {
        End=RegeneratorStart+RegenDuration;
        Duration=float(RegenDuration);
    }
    else if (Id==Pills && RecoveringFromPainkillers())
    {
        End=PainkillerRecoveryStart+PillsDuration;
        Duration=float(PillsDuration);
    }
    return FMath::Max(0.,End-Now);
}

void AShadyportPlayerController::StartUse(AShadyportCharacter& Runner,int32 Id)
{
    using namespace ShadyportTrade;
    const double Now=GetWorld()->GetGameState()->GetServerWorldTimeSeconds();
    if (Id==Syringe && (!Runner.Downed() || Runner.Rescuer))
    {
        CityNotice(Runner.Downed() ? TEXT("A squad mate is reviving you") : TEXT("Use the syringe when knocked"),!Runner.Downed());
        return;
    }
    if (TrialKit(Id) && !PaceAllowed(Runner,Id)) return;
    float Duration;
    if (Runner.RecoveryWait(Id,Now,Duration)>0.) return;
    if ((Id==MedicKit || Id==Pills || Id==Regenerator) && Runner.HP>=100) return;
    // The shortcut already displays the remaining cooldown.
    if (Id==Cocaine && Now<CocaineReady) return;
    if (Id==Plate)
    {
        if (!ShadyportRules::VestPlates(Runner.PlateVest)) { CityNotice(TEXT("Put on a vest first"),true); return; }
        if (Runner.Armor>=ShadyportRules::PlateCapacity(Runner.PlateVest)) return;
    }
    if (Id==RepairKit)
    {
        if (!PaceAllowed(Runner,Id)) { CityNotice(TEXT("Stand still to repair the car"),true); return; }
        double Best=ShadyportRepair::Reach;
        RepairTarget.Reset();
        for (TActorIterator<AShadyportCar> It(GetWorld());It;++It)
        {
            if (!ShadyportRepair::CanRepair(**It)) continue;
            const double D=ShadyportRepair::Distance(**It,Runner);
            if (D<=Best) { Best=D; RepairTarget=*It; }
        }
        if (!RepairTarget.IsValid()) { CityNotice(TEXT("Move close to a damaged, stopped car"),true); return; }
    }
    // One action at a time in the hands. In a seat they hold nothing.
    if (Id!=Syringe && !Runner.Ride)
    {
        // A held interaction or a throw already leaving the hand is not cut by a supply key.
        if (Runner.Patient || Runner.UnlockStart>0. || Runner.UseStart || Runner.WindingUp()) return;
        if (Runner.Utility) Runner.ServerUtility(0);
        Runner.ReloadUntil=0;
    }
    double Seconds=TrialKit(Id) ? KitSeconds : Id==Syringe ? ShadyportDown::SyringeSeconds : Id==RepairKit ? 6. : Id==MedicKit ? 5. : Id==Plate ? ShadyportRules::PlateSeconds :
        Id==Cocaine ? ShadyportTrade::CocaineSeconds : 2.;
    if (!TrialKit(Id) && Id!=Plate && Id!=Syringe && !Wear(Id) && Wallet.Pack==Duffel4 && Wallet.Used()+Goods().Load()>6) Seconds+=.5;
    bHoldingSyringe=false;
    Applying=Id;
    ApplyEnd=Now+Seconds;
    if (Id==RepairKit)
    {
        RepairTarget->bRepairHood=true;
        RepairTarget->ForceNetUpdate();
    }
    // Everyone sees the use: the controller state replicates to its owner only.
    if (Id==Syringe) Runner.UseStart=0;
    Runner.Consuming=uint8(Id);
    Runner.ConsumeStart=Now;
    Runner.ConsumeEnd=ApplyEnd;
    Runner.ForceNetUpdate();
    // The syringe watches knock health: any damage interrupts it.
    HealthAtUse=Id==Syringe ? Runner.DownHP : Runner.HP;
    ArmorAtUse=Runner.Armor;
}

void AShadyportCharacter::StartPainkillerRecovery(double Now)
{
    if (!HasAuthority() || RecoveringFromPainkillers()) return;
    PainkillerRecoveryStart=Now;
    PainkillerRecoveryGranted=0;
}

int32 AShadyportCharacter::TickPainkillerRecovery(double Now)
{
    if (!HasAuthority() || (!RecoveringFromPainkillers() && RegeneratorStart<0.)) return 0;
    if (HP<=0 || Downed() || Out())
    {
        PainkillerRecoveryStart=RegeneratorStart=-1.;
        return 0;
    }

    const int32 Before=HP;
    const auto Heal=[this,Now](double& Start,int32& Granted,double Duration,int32 Total)
    {
        if (Start<0.) return;
        const double Progress=FMath::Clamp((Now-Start)/Duration,0.,1.);
        const int32 Due=FMath::FloorToInt32(Progress*Total);
        HP+=FMath::Clamp(Due-Granted,0,100-HP);
        Granted=Due;
        if (Due==Total) Start=-1.;
    };
    Heal(PainkillerRecoveryStart,PainkillerRecoveryGranted,ShadyportTrade::PillsDuration,50);
    Heal(RegeneratorStart,RegeneratorGranted,ShadyportTrade::RegenDuration,ShadyportTrade::RegenTotal);
    if (HP>=100) RegeneratorStart=-1.;
    return HP-Before;
}

void AShadyportPlayerController::TradeTick(AShadyportCharacter* Runner)
{
    using namespace ShadyportTrade;
    const double Now=GetWorld()->GetGameState()->GetServerWorldTimeSeconds();
#if !UE_BUILD_SHIPPING
    // The animation probe drives the host's replicated state without a purchase.
    static const bool bConsumeProbe=FParse::Param(FCommandLine::Get(),TEXT("ShadyportConsumeTest"));
    if (bConsumeProbe && Runner->IsLocallyControlled()) return;
#endif
    // Finished, interrupted or reset elsewhere. The draw is part of the gesture (ShadyportConsume::GestureBeat).
    const auto FinishGesture=[Runner]()
    {
        if (!Runner->Consuming) return;
        Runner->Consuming=0;
        Runner->ForceNetUpdate();
    };
    if (Runner->Consuming!=Applying) FinishGesture();
    if (Runner->TemporaryHP && Now>=Runner->TemporaryUntil) Runner->TemporaryHP=0;
    const int32 Recovered=Runner->TickPainkillerRecovery(Now);
    // Keep health gained this tick from masking damage that would interrupt an action.
    if (Applying && Applying!=Syringe) HealthAtUse+=Recovered;
    if (!Applying) return;
    const auto* Car=RepairTarget.Get();
    const int32 Watched=Applying==Syringe ? Runner->DownHP : Runner->HP;
    if (!PaceAllowed(*Runner,Applying) || Watched<HealthAtUse || Runner->Armor<ArmorAtUse ||
        (Wear(Applying) && !ShadyportMaps::AtMarket(GetWorld(),Runner->GetActorLocation())) ||
        (Applying==RepairKit && (!Car || ShadyportRepair::Distance(*Car,*Runner)>ShadyportRepair::Reach || !ShadyportRepair::CanRepair(*Car))))
    {
        InterruptUse(*Runner);
        return;
    }
    HealthAtUse=Watched;
    ArmorAtUse=Runner->Armor;
    if (Now<ApplyEnd) return;
    const int32 Id=Applying;
    Applying=0;
    FinishGesture();
    if (Wear(Id)) { FinishOrder(Id,false); return; }
    const auto InUse=[this](const FShadyportFieldItem& Item){return Item.Id==FieldApplying;};
    auto* FieldItem=FieldPack.FindByPredicate(InUse);
    if (!FieldItem) FieldItem=FieldPouch.FindByPredicate(InUse);
    const bool bFieldSupply=FieldItem && !FieldItem->bPersonal;
    if (bFieldSupply ? FieldItem->Kind!=Id : !Amount(Wallet.Carry,Id))
    {
        FieldApplying=0;
        return;
    }
    if ((Id==MedicKit || Id==Pills || Id==Regenerator) && Runner->HP>=100)
    {
        FieldApplying=0;
        return;
    }
    switch (Id)
    {
    case Adrenaline:
        Runner->HP=FMath::Min(100,Runner->HP+AdrenalineHeal);
        Runner->TemporaryHP=AdrenalineBonus;
        Runner->TemporaryUntil=Now+AdrenalineDuration;
        Runner->AdrenalineReady=Now+AdrenalineCooldown;
        break;
    case Regenerator:
        Runner->RegeneratorStart=Now;
        Runner->RegeneratorGranted=0;
        break;
    case MedicKit: Runner->HP=100; break;
    case Pills: Runner->StartPainkillerRecovery(Now); break;
    case Cocaine: CocaineUntil=Now+ShadyportTrade::CocaineBoost; CocaineReady=Now+ShadyportTrade::CocaineWait; break;
    case Plate: if (!Runner->ApplyArmorPlate()) { FieldApplying=0; return; } break;
    case RepairKit: if (!RepairTarget->RepairInPlace()) return; break;
    case Syringe: if (!Runner->Downed()) { FieldApplying=0; return; } Runner->StandUp(ShadyportDown::SyringeHealth); break;
    default: return;
    }
    if (FieldItem) ConsumeFieldSupply(Id);
    else FieldApplying=0;
    if (bFieldSupply) return;
    Wallet.Carry-=Unit(Id);
    if (!GetWorld()->GetGameState<AShadyportGameState>()->Block) ClientStatement(Wallet.Encode(),-2,0);
}
