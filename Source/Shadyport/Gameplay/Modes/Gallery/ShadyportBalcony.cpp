#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"
#include "GameFramework/PlayerState.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportCar.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

// F5/F6/F7 are separate starts. Never move a car to meet a flying bag.
void AShadyportGameMode::PrepareTrial(int32 Mode)
{
    auto* GS=GetGameState<AShadyportGameState>();
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* P=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
    if (!bBalcony || !P || !P->GetPlayerState() || GS->bFlying ||
        GS->Elapsed()<0) return;
    for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
    {
        It->UseStart=0;
        if (It->Ride) It->Dismount(true);
    }
    Trial=Mode;
    MetalHits=0;
    P->StartLife(FVector(1320,44175,294),FRotator::ZeroRotator);
    PC->SetControlRotation(FRotator::ZeroRotator);
    PC->ClientSetRotation(FRotator::ZeroRotator,true);
    bool Placed[2]={false,false};
    int32 Aside=0;
    for (TActorIterator<AShadyportCar> It(GetWorld());It;++It)
    {
        AShadyportCar* Car=*It;
        Car->Park();
        const bool Rival=Car->bEast!=P->East();
        if (Mode!=2 && Rival) continue;
        // One car per lane. Extra cars (the TestZone practice rig) wait behind the thrower, where StartTrial skips them.
        if (Placed[Rival])
        {
            Car->SetActorLocationAndRotation(FVector(-3000,44175+1500*++Aside,73),FRotator::ZeroRotator);
            Car->bOpen=false;
            Car->OpenAngle=0.f;
            Car->ResetMotion();
            Car->ForceNetUpdate();
            continue;
        }
        Placed[Rival]=true;
        // Two lanes of play: in trial 2 the opponent is between thrower and teammate.
        const bool Lead=Mode==2 && !Rival;
        const FVector Origin=Mode==3 ? FVector(2517,43555,73) : FVector(Lead ? 2980 : 2094,44175,73);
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
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TRIAL mode=%d rev=%d"),Trial,Rules.Revision);
}

void AShadyportGameMode::StartTrial(bool Early)
{
    if (!bBalcony || !Trial) return;
    for (TActorIterator<AShadyportCar> It(GetWorld());It;++It)
    {
        AShadyportCar* Car=*It;
        if (Car->Driver || Car->TrialSpeed>0 || Car->GetActorLocation().X<0) continue;
        Car->TrialSpeed=650;
        // F8 starts from rest. V alone starts a rolling run at the release mark.
        if (!Early) Car->Speed=Car->TrialSpeed;
    }
}
#endif
