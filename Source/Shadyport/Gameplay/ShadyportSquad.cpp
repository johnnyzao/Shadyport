// Squads inside a room, knockdown, revive and the legendary syringe.
#include "ShadyportPlayerState.h"
#include "ShadyportGameMode.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportDownRules.h"
#include "ShadyportTradeRules.h"
#include "ShadyportCity.h"
#include "ShadyportKeys.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
    AShadyportPlayerController* Owner(const AShadyportCharacter* Runner)
    {
        return Runner ? Cast<AShadyportPlayerController>(Runner->GetController()) : nullptr;
    }

    void Notice(const AShadyportCharacter* Runner,const FString& Text)
    {
        if (auto* PC=Owner(Runner)) PC->CityNotice(Text);
    }

    // Standing members keep a squad alive: on foot or in a car, but not knocked or out.
    bool Standing(const AShadyportCharacter& Runner) { return !Runner.Out() && !Runner.bKnocked; }
}

int32 AShadyportCharacter::SquadId() const
{
    const auto* PS=GetPlayerState<AShadyportPlayerState>();
    return PS ? PS->Squad : 0;
}

bool AShadyportCharacter::SquadMate(const AShadyportCharacter& Other) const
{
    const int32 Squad=SquadId();
    return Squad && &Other!=this && Other.SquadId()==Squad;
}

bool AShadyportCharacter::CarriesSyringe() const
{
    const auto* PC=Cast<AShadyportPlayerController>(GetController());
    if (!PC) return false;
    return ShadyportTrade::Amount(PC->Wallet.Carry,ShadyportTrade::Syringe) || PC->FieldCarries(ShadyportTrade::Syringe);
}

bool AShadyportPlayerController::FieldCarries(uint8 Kind) const
{
    return FieldCarried().ContainsByPredicate([Kind](const FShadyportFieldItem& Item) { return Item.Kind==Kind; });
}

void AShadyportCharacter::StopRescue(bool bNotice)
{
    if (!HasAuthority()) return;
    // Called on either side of a revive. Clears both ends.
    AShadyportCharacter* Down=Patient ? Patient.Get() : this;
    AShadyportCharacter* Helper=Down->Rescuer;
    if (!Helper && !Patient) return;
    if (bNotice && Down->bKnocked)
    {
        Notice(Down,TEXT("Revive interrupted"));
        Notice(Helper,TEXT("Revive interrupted"));
    }
    Down->Rescuer=nullptr;
    Down->RescueStart=Down->RescueEnd=0;
    Down->ForceNetUpdate();
    if (Helper)
    {
        Helper->Patient=nullptr;
        Helper->ForceNetUpdate();
    }
    Patient=nullptr;
}

void AShadyportCharacter::DownTick(float Dt)
{
    auto* Move=GetCharacterMovement();
    // Capsule and pace follow the replicated state on the server and on the owner.
    if (HasAuthority() || IsLocallyControlled())
    {
        if (Downed())
        {
            Move->MaxWalkSpeedCrouched=ShadyportDown::CrawlSpeed;
            if (!bIsCrouched) SetLowHeight(ShadyportLocomotion::CrouchHalfHeight);
        }
        else if (bWasDown && !Out() && bIsCrouched)
        {
            UnCrouch();
            ApplyPaceLimit(PaceMode);
        }
    }
    bWasDown=Downed();
    if (!HasAuthority()) return;
    if (auto* PS=GetPlayerState<AShadyportPlayerState>(); PS && PS->SquadInviteFrom && Clock()>PS->SquadInviteUntil)
    {
        PS->SquadInviteFrom=0;
        PS->ForceNetUpdate();
    }

    // A reviver who stops standing, leaves or fights drops the revive.
    if (Patient && (!OnFootNow() || !Patient->Downed() || Patient->Rescuer!=this)) StopRescue(true);
    if (!Downed()) return;

    const double Now=Clock();
    if (AShadyportCharacter* Helper=Rescuer)
    {
        const bool bClose=FVector::Dist(Helper->GetActorLocation(),GetActorLocation())<=ShadyportDown::ReviveKeep;
        if (!Helper->OnFootNow() || Helper->Patient!=this || !bClose)
        {
            StopRescue(true);
        }
        else if (Now>=RescueEnd)
        {
            StopRescue(false);
            Notice(Helper,TEXT("Squad mate revived"));
            StandUp(ShadyportDown::ReviveHealth);
            return;
        }
    }
    // Bleeding pauses while a squad mate revives or the syringe is going in.
    if (Rescuer || Consuming==ShadyportTrade::Syringe)
    {
        UseStart=0;
        return;
    }
    if (UseStart && Now-UseStart>=ShadyportDown::GiveUpSeconds)
    {
        if (auto* GM=GetWorld()->GetAuthGameMode<AShadyportGameMode>()) GM->Eliminate(this);
        return;
    }
    BleedCarry+=Dt*float(ShadyportDown::BleedRate);
    const int32 Loss=FMath::FloorToInt32(BleedCarry);
    if (Loss<=0) return;
    BleedCarry-=Loss;
    DownHP=FMath::Max(0,DownHP-Loss);
    if (!DownHP)
    {
        if (auto* GM=GetWorld()->GetAuthGameMode<AShadyportGameMode>()) GM->Eliminate(this);
        return;
    }
    ForceNetUpdate();
}

void AShadyportCharacter::StandUp(int32 Health)
{
    if (!HasAuthority() || !Downed()) return;
    StopRescue(false);
    RescueStart=RescueEnd=0;
    bKnocked=false;
    DownCredit={};
    DownHP=0;
    BleedCarry=0;
    HP=FMath::Clamp(Health,1,100);
    UseStart=0;
    ForceNetUpdate();
}

void AShadyportCharacter::Knock()
{
    if (!HasAuthority() || Out() || bKnocked) return;
    if (Ride) Dismount(true);
    StopRescue(false);
    bKnocked=true;
    DownCredit={};
    DownHP=ShadyportDown::Health;
    DownAt=Clock();
    RescueStart=RescueEnd=0;
    ConsumeStart=ConsumeEnd=0;
    BleedCarry=0;
    TemporaryHP=0;
    HP=0;
    PainkillerRecoveryStart=RegeneratorStart=-1.;
    ReloadUntil=EquipUntil=UseStart=0;
    bFiring=bAiming=false;
    ForceNetUpdate();
}

void AShadyportGameMode::Fall(AShadyportCharacter* Victim)
{
    if (!Victim || Victim->Out()) return;
    if (Victim->bKnocked) { Eliminate(Victim); return; }
    const int32 Squad=Victim->SquadId();
    bool bMate=false;
    if (Squad)
        for (TActorIterator<AShadyportCharacter> It(GetWorld());It && !bMate;++It)
            bMate=*It!=Victim && It->SquadId()==Squad && Standing(**It);
    if (!ShadyportDown::Knocks(bMate,Victim->CarriesSyringe()))
    {
        Eliminate(Victim);
        return;
    }
    if (Holder.Get()==Victim) DropCase(false);
    Victim->Knock();
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_KNOCK squad=%d mate=%d syringe=%d"),Squad,int32(bMate),int32(Victim->CarriesSyringe()));
    Notice(Victim,bMate ? TEXT("Knocked   /   Wait for your squad") : TEXT("Knocked   /   Use the syringe"));
}

void AShadyportGameMode::CheckSquadWipe(int32 Squad)
{
    if (!Squad) return;
    TArray<AShadyportCharacter*,TInlineAllocator<4>> Knocked;
    for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
    {
        if (It->SquadId()!=Squad || It->Out()) continue;
        if (!It->bKnocked) return;
        // A knocked syringe carrier can still stand and revive the rest.
        if (It->CarriesSyringe()) return;
        Knocked.Add(*It);
    }
    for (auto* Runner:Knocked) Eliminate(Runner);
}

bool AShadyportGameMode::SquadInteract(AShadyportCharacter* Player)
{
    if (!Player || !Player->OnFootNow()) return false;
    const double Now=Player->Clock();
    // 1. Revive the nearest knocked squad mate in reach.
    AShadyportCharacter* Best=nullptr;
    double BestDistance=ShadyportDown::ReviveReach;
    for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
    {
        if (!Player->SquadMate(**It) || !It->Downed() || It->Rescuer || It->Consuming==ShadyportTrade::Syringe) continue;
        const double Distance=FVector::Dist(It->GetActorLocation(),Player->GetActorLocation());
        if (Distance<=BestDistance) { Best=*It; BestDistance=Distance; }
    }
    if (Best)
    {
        if (Player->Patient) Player->StopRescue(false);
        Best->UseStart=0;
        Best->Rescuer=Player;
        const double Saved=FMath::Clamp(Best->RescueEnd-Now,0.,ShadyportDown::ReviveSeconds);
        Best->RescueStart=Now-Saved;
        Best->RescueEnd=Best->RescueStart+ShadyportDown::ReviveSeconds;
        Player->Patient=Best;
        Player->ReloadUntil=0;
        Best->ForceNetUpdate();
        Player->ForceNetUpdate();
        return true;
    }

    // 2. Invite the same-side player in front, or accept their invitation.
    auto* Mine=Player->GetPlayerState<AShadyportPlayerState>();
    if (Player->IsBot() || !Mine || !Mine->PendingSquad.IsEmpty()) return false;
    const FVector View=Player->GetControlRotation().Vector().GetSafeNormal2D();
    AShadyportCharacter* Target=nullptr;
    double Closest=250.;
    for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
    {
        if (*It==Player || It->IsBot() || !It->OnFootNow() || !It->GetPlayerState<AShadyportPlayerState>() || It->GetPlayerState<AShadyportPlayerState>()->Profile!=Mine->Profile) continue;
        const FVector Offset=It->GetActorLocation()-Player->GetActorLocation();
        const double Distance=Offset.Size2D();
        if (Distance>Closest || FVector::DotProduct(Offset.GetSafeNormal2D(),View)<.85) continue;
        Target=*It;
        Closest=Distance;
    }
    auto* Theirs=Target ? Target->GetPlayerState<AShadyportPlayerState>() : nullptr;
    if (!Theirs || !Theirs->PendingSquad.IsEmpty() || (Mine->Squad && Mine->Squad==Theirs->Squad)) return false;

    const auto Members=[this](int32 Squad)
    {
        int32 Count=0;
        if (Squad)
            for (const APlayerState* Entry:GetGameState<AShadyportGameState>()->PlayerArray)
                if (const auto* Member=Cast<AShadyportPlayerState>(Entry); Member && Member->Squad==Squad) ++Count;
        return Count;
    };
    if (Mine->SquadInviteFrom==Theirs->GetPlayerId() && Now<=Mine->SquadInviteUntil)
    {
        if (!Theirs->Squad) Theirs->Squad=NextSquad++;
        if (Members(Theirs->Squad)>=ShadyportDown::SquadSize)
        {
            Notice(Player,TEXT("That squad is full"));
            return true;
        }
        LeaveSquad(Mine);
        Mine->Squad=Theirs->Squad;
        Mine->SquadProfile=Mine->Profile;
        Theirs->SquadProfile=Theirs->Profile;
        Mine->SquadInviteFrom=0;
        Mine->ForceNetUpdate();
        Theirs->ForceNetUpdate();
        Notice(Player,FString::Printf(TEXT("Joined %s's squad"),*Theirs->GetPlayerName()));
        Notice(Target,FString::Printf(TEXT("%s joined your squad"),*Mine->GetPlayerName()));
        return true;
    }
    if (Mine->Squad && Members(Mine->Squad)>=ShadyportDown::SquadSize)
    {
        Notice(Player,TEXT("Your squad is full"));
        return true;
    }
    if (Now<Mine->NextLocalInvite || (Theirs->SquadInviteFrom==Mine->GetPlayerId() && Now<Theirs->SquadInviteUntil)) return true;
    Mine->NextLocalInvite=Now+10.;
    Theirs->SquadInviteFrom=Mine->GetPlayerId();
    Theirs->SquadInviteUntil=Now+20.;
    Theirs->ForceNetUpdate();
    Notice(Player,FString::Printf(TEXT("Squad invite sent to %s"),*Theirs->GetPlayerName()));
    Notice(Target,FString::Printf(TEXT("%s invites you to their squad   /   Face them and press %s"),
        *Mine->GetPlayerName(),*ShadyportKeys::Name(EShadyportAction::Use)));
    return true;
}

void AShadyportGameMode::LeaveSquad(AShadyportPlayerState* PS)
{
    if (!PS || !PS->Squad) return;
    const int32 Squad=PS->Squad;
    PS->Squad=0;
    PS->ForceNetUpdate();
    if (auto* Runner=PS->GetPawn<AShadyportCharacter>())
    {
        Runner->StopRescue(false);
        if (Runner->Downed() && !Runner->CarriesSyringe()) Eliminate(Runner);
    }
    // A squad of one is solo again.
    AShadyportPlayerState* Last=nullptr;
    int32 Count=0;
    for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
        if (It->SquadId()==Squad) { ++Count; Last=It->GetPlayerState<AShadyportPlayerState>(); }
    if (Count==1 && Last)
    {
        Last->Squad=0;
        Last->ForceNetUpdate();
        if (auto* Runner=Last->GetPawn<AShadyportCharacter>(); Runner && Runner->Downed() && !Runner->CarriesSyringe())
            Eliminate(Runner);
        return;
    }
    CheckSquadWipe(Squad);
}
