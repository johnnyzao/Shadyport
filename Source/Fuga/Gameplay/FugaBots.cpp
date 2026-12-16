#include "FugaGame.h"
#include "FugaCaldeira.h"
#include "FugaBlock.h"
#include "FugaCar.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

void AFugaCharacter::PracticeMode()
{
    if (GetNetMode()==NM_Standalone)
        GetWorld()->GetAuthGameMode<AFugaGameMode>()->ToggleBots();
}
void AFugaGameMode::ToggleBots()
{
    if (!bSimulationAllowed || GetNetMode()!=NM_Standalone) return;
    bBots=!bBots;
    FillTeams();
}

void AFugaGameMode::FillTeams()
{
    auto* GS=GetGameState<AFugaGameState>();
    int32 Humans[2]={}, Count=0;
    for (APlayerState* Player : GS->PlayerArray)
        if (const auto* PS=Cast<AFugaPlayerState>(Player)) ++Humans[PS->bEast];
    for (int32 Team=0; Team<2; ++Team)
    {
        const int32 Needed=bBots ? FMath::Max(0,3-Humans[Team]) : 0;
        for (int32 Slot=1;Slot<=3;++Slot)
        {
            const int32 Id=Team*3+Slot;
            AFugaCharacter* Existing=nullptr;
            for (TActorIterator<AFugaCharacter> It(GetWorld());It;++It)
                if (It->BotNumber==Id) {Existing=*It; break;}
            if (Slot>Needed)
            {
                if (Existing)
                {
                    if (Holder.Get()==Existing) DropCase(false);
                    Existing->Destroy();
                }
                continue;
            }
            if (!Existing)
            {
                const FTransform T(FRotator(0,Team ? -90 : 90,0),FVector(-10700+Slot*155,(Team ? 1 : -1)*(11800-Slot*260),105));
                auto* Bot=GetWorld()->SpawnActorDeferred<AFugaCharacter>(AFugaCharacter::StaticClass(),T,nullptr,nullptr,
                    ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
                if (!Bot) continue;
                Bot->BotNumber=Id;
                Bot->bBotEast=Team!=0;
                Bot->GetCharacterMovement()->bRunPhysicsWithNoController=true;
                Bot->GetCharacterMovement()->MaxWalkSpeed=510+Slot*40;
                Bot->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
                Bot->FinishSpawning(T);
            }
            ++Count;
        }
    }
    GS->BotCount=Count;
}

namespace
{
    // Corridor junctions at street level, stairs, balcony, both market lanes and gangway.
    FVector NextJunction(FVector P,FVector Goal,int32 Slot)
    {
        const double Side=Slot%2 ? 1 : -1;
        const double Shift=(Slot%3-1)*95;
        const double Lane=Side*(1540+Shift);
        if (FVector::Dist2D(P,Goal)<205) return Goal;
        if (Goal.X>P.X)
        {
            if (P.X<-9000 && FMath::Abs(P.Y)>160)
                return FVector(-10500+Shift,0,100);
            if (P.X<-2300) return FVector(-1950,Shift,300);
            if (P.X<880) return FVector(1090,Shift,300);
            if (Goal.X<1420 && FMath::Abs(Goal.Y)<1190) return Goal;
            if (P.X<1450 && FMath::Abs(P.Y)<1380) return FVector(1100,Lane,105);
            if (P.X<11500) return FVector(11900,P.Y<0 ? -FMath::Abs(Lane) : FMath::Abs(Lane),100);
            if (FMath::Abs(P.Y)>88) return FVector(12200,0,100);
            return Goal;
        }
        if (P.X>11600 && Goal.X<11000 && FMath::Abs(P.Y)<1320) return FVector(11900,Lane,100);
        if (P.X>1450 && Goal.X<1450) return FVector(1090,P.Y<0 ? -FMath::Abs(Lane) : FMath::Abs(Lane),100);
        if (P.X>840 && FMath::Abs(P.Y)>1170 && FMath::Abs(Goal.Y)<1170) return FVector(1100,0,290);
        return Goal;
    }
}
void AFugaCharacter::Think(float Dt)
{
    if (BlindUntil>Clock()) { Rival.Reset(); return; }
    const auto* GS=GetWorld()->GetGameState<AFugaGameState>();
    if (GS->Block)
    {
        if (GS->Block->Shop.bLab) { GS->Block->Roam(*this); return; }
        if (BotNumber>=6 || GS->Block->bPaused) return;
        if (BotNumber<4) { GS->Block->Walk(*this); return; }
    }
    const FVector P=GetActorLocation();
    const double Now=Clock();
    if (Now>=ThinkAt)
    {
        ThinkAt=Now+.15+BotNumber*.008;
        if (GS->Block)
            Goal=FFugaBlock::Origin+FVector(BotNumber==4 ? -630 : 630,-650,95);
        else
        {
        const FVector Destination=HasCase() ? GS->Pier : GS->Courier ? GS->Courier->GetActorLocation() : GS->Bag;
        Goal=NextJunction(P,Destination,BotNumber);
        const bool Ally=GS->Courier && GS->Courier!=this && GS->Courier->East()==East();
        if (Ally && FVector::Dist2D(P,Destination)<400) Goal=P;
        if (!HasCase() && !GS->Courier && FVector::Distance(P,GS->Bag)<220)
        {
            Goal=P;
            GetWorld()->GetAuthGameMode<AFugaGameMode>()->Interact(this,GS->Revision,false);
        }
        if (HasCase() && FVector::Dist2D(P,GS->Pier)<120) Goal=P;
        if (FVector::Dist2D(P,LastBotPlace)<9 && FVector::Dist2D(P,Goal)>210)
            Goal+=GetActorRightVector()*(BotNumber%2 ? -510 : 510);
        LastBotPlace=P;
        }
        AFugaCharacter* Closest=nullptr;
        double Range=2600;
        if (!HasCase())
        {
            for (TActorIterator<AFugaCharacter> It(GetWorld());It;++It)
            {
                if (GS->Block && It->BotNumber<4) continue;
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
