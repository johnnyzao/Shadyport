#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportCaldeira.h"
#include "ShadyportBlock.h"
#include "ShadyportCar.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

void AShadyportCharacter::Think(float Dt)
{
    if (BlindUntil>Clock()) { Rival.Reset(); return; }
    const auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    if (!GS || !GS->Block) return;
    if (GS->Block->Shop.bLab) { GS->Block->Roam(*this); return; }
    if (BotNumber>=6 || GS->Block->bPaused) return;
    if (BotNumber<4) { GS->Block->Walk(*this); return; }
    const FVector P=GetActorLocation();
    const double Now=Clock();
    if (Now>=ThinkAt)
    {
        ThinkAt=Now+.15+BotNumber*.008;
        Goal=FShadyportBlock::Origin+FVector(BotNumber==4 ? -630 : 630,-650,95);
        AShadyportCharacter* Closest=nullptr;
        double Range=2600;
        if (!HasCase())
        {
            for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
            {
                if (It->BotNumber<4) continue;
                if (It->East()==East() || !It->OnFootNow() || It->ShieldUntil>Now || It->GetActorLocation().X<-11400) continue;
                const double D=FVector::Distance(P,It->GetActorLocation());
                if (D>=Range) continue;
                FHitResult Hit;
                GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,68),It->GetActorLocation(),
                    ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(BotSight),false,this));
                if (Hit.GetActor()==*It && Caldeira::CanSee(*this,It->GetActorLocation())) {Range=D; Closest=*It;}
            }
        }
        if (!Rival.IsValid() && Closest) BotFireAt=Now+.75;
        Rival=Closest;
    }
    if (Now<LuredUntil && !HasCase() && !Rival.IsValid()) Goal=LurePoint;
    if (Rival.IsValid() && !Caldeira::CanSee(*this,Rival->GetActorLocation())) Rival.Reset();
    FVector Move=(Goal-P).GetSafeNormal2D();
    if (FVector::Dist2D(Goal,P)<42) Move=FVector::ZeroVector;
    const bool Fighting=Rival.IsValid() && Rival->OnFootNow() && !HasCase();
    FVector Look=Move;
    if (Fighting)
    {
        Look=Rival->GetActorLocation()-P;
        if (Now>=BotFireAt)
        {
            BotFireAt=Now+FMath::FRandRange(.46,.79);
            if (!Ammo()) ServerReload_Implementation();
            else
            {
                const FVector Scatter=FMath::VRand()*FMath::FRandRange(10.f,125.f);
                AimBot=(Look-FVector(0,0,68)+Scatter).GetSafeNormal();
                ServerAttempt_Implementation();
            }
        }
    }
    if (!Look.IsNearlyZero()) SetActorRotation(FRotator(0,Look.Rotation().Yaw,0));
    if (!Move.IsNearlyZero()) AddMovementInput(Move,Fighting ? .58 : 1,true);
}
