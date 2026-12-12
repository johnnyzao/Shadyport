#include "FugaGame.h"

#if !UE_BUILD_SHIPPING
#include "FugaCar.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

// F5/F6/F7 are separate starts. Never move a car to meet a flying bag.
void AFugaGameMode::PrepareTrial(int32 Mode)
{
    auto* GS=GetGameState<AFugaGameState>();
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* P=PC ? Cast<AFugaCharacter>(PC->GetPawn()) : nullptr;
    if (!bVaranda || !P || !P->GetPlayerState() || GS->bFlying || GS->Outcome ||
        GS->Elapsed()<0 || GS->Elapsed()>=FugaRules::Round::Limit) return;
    for (TActorIterator<AFugaCharacter> It(GetWorld());It;++It)
    {
        It->UseStart=0;
        if (It->Ride) It->Dismount(true);
    }
    Trial=Mode;
    MetalHits=0;
    P->StartLife(FVector(1320,0,294),FRotator::ZeroRotator);
    PC->SetControlRotation(FRotator::ZeroRotator);
    PC->ClientSetRotation(FRotator::ZeroRotator,true);
    for (TActorIterator<AFugaCar> It(GetWorld());It;++It)
    {
        AFugaCar* Car=*It;
        Car->Park();
        const bool Rival=Car->bEast!=P->East();
        if (Mode!=2 && Rival) continue;
        // Two lanes of play: in trial 2 the opponent is between thrower and teammate.
        const bool Lead=Mode==2 && !Rival;
        const FVector Origin=Mode==3 ? FVector(2517,-620,73) : FVector(Lead ? 2980 : 2094,0,73);
        Car->SetActorLocationAndRotation(Origin,FRotator(0,Mode==3 ? 90 : 0,0));
        Car->bOpen=Mode!=3;
        Car->OpenAngle=Car->bOpen ? 68.f : 0.f;
        Car->ResetMotion();
        Car->ForceNetUpdate();
    }
    Rules.Owner=P->GetPlayerState()->GetPlayerId();
    Rules.Started=-1;
    ++Rules.Revision;
    Holder=P;
    GS->Cargo=nullptr;
    GS->bLocked=false;
    GS->Bag=SafeBag=P->GetActorLocation();
    GS->Beacon=GS->Bag;
    GS->BeaconTime=GetWorld()->GetTimeSeconds();
    Publish();
    UE_LOG(LogTemp,Display,TEXT("FUGA_TRIAL mode=%d rev=%d"),Trial,Rules.Revision);
}

void AFugaGameMode::StartTrial(bool Early)
{
    if (!bVaranda || !Trial) return;
    for (TActorIterator<AFugaCar> It(GetWorld());It;++It)
    {
        AFugaCar* Car=*It;
        if (Car->Driver || Car->TrialSpeed>0 || Car->GetActorLocation().X<0) continue;
        Car->TrialSpeed=650;
        // F8 starts from rest. V alone starts a rolling run at the release mark.
        if (!Early) Car->Speed=Car->TrialSpeed;
    }
}
#endif
