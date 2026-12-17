#include "ShadyportBlock.h"
#include "ShadyportNametags.h"
#include "ShadyportAlpha.h"
#include "ShadyportKeys.h"
#include "ShadyportCaldeira.h"
#include "EngineUtils.h"
#include "ShadyportGame.h"
#include "ShadyportCar.h"
#include "ShadyportCity.h"
#include "ShadyportConnection.h"
#include "ShadyportContact.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

namespace
{
    AShadyportCharacter* Visitor(UWorld* World)
    {
        const auto* PC=World->GetFirstPlayerController();
        return PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
    }
    FVector Parking(int32 Index)
    {
        return FShadyportBlock::Origin+(Index==2 ? FVector(-2360,303,73) : FVector(Index ? 2300 : -2300,-1150,73));
    }
    void ReturnCar(AShadyportCar& Car,int32 Index)
    {
        Car.Park();
        Car.SetActorLocationAndRotation(Parking(Index),FRotator(0,Index==1 ? 180 : 0,0));
        Car.ResetMotion();
    }
}

FVector FShadyportBlock::Spawn(int32 Id) const
{
    if (Shop.bLab)
    {
        // Staggered rows leave clear lines of fire and keep the roaming circles apart.
        static const FVector2D Posts[]={
            {7900,-740},{7900,0},{7900,740},{7900,-1480},{7900,1480},
            {7200,-1110},{7200,-370},{7200,370},{7200,1110},
            {8600,-1110},{8600,0},{8600,1110}
        };
        static_assert(UE_ARRAY_COUNT(Posts)==LabLast-LabFirst+1);
        if (Id>=LabFirst && Id<=LabLast) return Origin+FVector(Posts[Id-LabFirst],100);
        if (Id>=RigFirst && Id<=RigLast) return Origin+RigPost(Id)+FVector(0,0,100);
        return Origin+FVector(-5120,0,100);
    }
    static const FVector Starts[]={
        {-2360,0,100},{-1540,780,100},{2180,390,100},{-1920,1250,100},
        {-1600,-590,100},{1580,-590,100},
        {-1900,-5000,100},{-900,-5000,100},{100,-5000,100}
    };
    return Origin+Starts[FMath::Clamp(Id,0,8)];
}

void FShadyportBlock::Begin(AShadyportGameMode& GM)
{
    UWorld* World=GM.GetWorld();
    if (ShadyportAlpha::Active(World))
    {
        // Only the players. The room is ready without waiting for the host's pawn.
        bReady=true;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_ALPHA room net=%d port=%d"),int32(World->GetNetMode()),World->URL.Port);
        return;
    }
    for (int32 I=Shop.bLab ? LabFirst : 1;I<=(Shop.bLab ? LabLast : 8);++I)
    {
        const FTransform T(FRotator::ZeroRotator,Spawn(I));
        auto* Bot=World->SpawnActorDeferred<AShadyportCharacter>(AShadyportCharacter::StaticClass(),T,nullptr,nullptr,
            ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if (!Bot) continue;
        auto* PS=World->SpawnActor<AShadyportPlayerState>();
        if (!PS) { Bot->Destroy(); continue; }
        PS->SetPlayerId(10000+I);
        PS->SetIsABot(true);
        PS->Profile=Shop.bLab ? ShadyportCity::Thief : I==3 ? ShadyportCity::Civil : I==2 || I==5 || I>=6 ? ShadyportCity::Police : ShadyportCity::Thief;
        Bot->BotNumber=I;
        Bot->bBotEast=PS->bEast=PS->Profile==ShadyportCity::Police;
        if (Shop.bLab) ShadyportNametags::DressBot(*PS);
        Bot->SetPlayerState(PS);
        auto* Movement=Bot->GetCharacterMovement();
        Movement->bRunPhysicsWithNoController=true;
        Movement->MaxWalkSpeed=Shop.bLab ? 230.f+I%4*45.f : I==3 ? 250.f : I==2 ? 430.f : 370.f;
        Movement->SetMovementMode(MOVE_Walking);
        Bot->FinishSpawning(T);
        Agents[I].Pawn=Bot;
        ++GM.GetGameState<AShadyportGameState>()->BotCount;
    }
    if (Shop.bLab)
    {
        // The run-over rig stays apart from the targets: its two rivals are not counted as bots.
        BuildRig(GM);
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PATIO bots=%d cars=%d rig=%d"),GM.GetGameState<AShadyportGameState>()->BotCount,
            int32(RigCars[0].IsValid())+int32(RigCars[1].IsValid()),int32(RigBots[0].IsValid())+int32(RigBots[1].IsValid()));
        return;
    }
    for (int32 I=0;I<3;++I)
    {
        auto* Car=World->SpawnActor<AShadyportCar>(Parking(I),FRotator::ZeroRotator);
        if (!Car) continue;
        Cars[I]=Car;
        Car->bEast=I==1;
        ReturnCar(*Car,I);
    }
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_BLOCK bots=%d cars=%d"),GM.GetGameState<AShadyportGameState>()->BotCount,
        int32(Cars[0].IsValid())+int32(Cars[1].IsValid())+int32(Cars[2].IsValid()));
}

void FShadyportBlock::Announce(UWorld* World,const FString& Line)
{
    Bulletin=Line;
    NoticeUntil=World->GetTimeSeconds()+2.8;
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_BLOCK %s"),*Line);
}

void FShadyportBlock::Reset(AShadyportGameMode& GM,bool Cycle)
{
    auto* World=GM.GetWorld();
    for (TActorIterator<AShadyportCloud> It(World);It;++It) It->Destroy();
    auto* P=Visitor(World);
    auto* PC=P ? Cast<AShadyportPlayerController>(P->GetController()) : nullptr;
    auto* PS=P ? P->GetPlayerState<AShadyportPlayerState>() : nullptr;
    if (!PC || !PS) return;
    if (P->Ride) P->Dismount(true);
    if (Shop.bLab)
    {
        auto* Movement=P->GetCharacterMovement();
        if (Movement->IsFlying())
        {
            Movement->MaxAcceleration=WalkAcceleration;
            Movement->SetMovementMode(MOVE_Falling);
        }
        Shop.ClearFleet();
        Shop.Reset(*PC,*P);
        GM.ResetRunner(P);
        PC->ResetPatioInventory(*P);
        for (auto& Agent:Agents) if (Agent.Pawn.IsValid()) GM.ResetRunner(Agent.Pawn.Get());
        ResetRig(GM);
        Falls=0;
        bReady=true;
        Announce(World,TEXT("Rivermouth Yard   /   Free practice"));
        return;
    }
    GM.ResetBank();
    PC->ReportUntil=PC->NextReport=PC->NextAction=PC->MessageUntil=0;
    if (Cycle) PS->Profile=(PS->Profile+1)%3;
    PS->bEast=PS->Profile==ShadyportCity::Police;
    P->SuspendMatchInput();
    Shop.Reset(*PC,*P);
    P->KOs=0;
    GM.ResetRunner(P);
    for (int32 I=1;I<=8;++I)
    {
        auto& A=Agents[I];
        if (!A.Pawn.IsValid()) continue;
        A.NextAction=A.NextReport=0;
        A.Pawn->KOs=0;
        GM.ResetRunner(A.Pawn.Get());
    }
    for (int32 I=0;I<3;++I)
        if (Cars[I].IsValid()) ReturnCar(*Cars[I],I);
    ShadyportContact::Clear(World);
    Crashes=Falls=Reports=Arrests=Deliveries=Hauls=0;
    bReady=true;
    bPaused=bCollision=false;
    EnterAt=World->GetTimeSeconds();
    TrafficAt=EnterAt+2.5;
    PatrolAt=StepAt=0;
    Announce(World,FString::Printf(TEXT("Dock 09   /   %s   /   Free practice"),ShadyportCity::Name(PS->Profile)));
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_BLOCK reset profile=%d"),int32(PS->Profile));
}

void FShadyportBlock::Traffic(AShadyportGameMode& GM,bool Force)
{
    auto* GS=GM.GetGameState<AShadyportGameState>();
    auto* Player=Visitor(GM.GetWorld());
    if (!Cars[0].IsValid() || !Cars[1].IsValid() || !Player) return;
    TrafficAt=GM.GetWorld()->GetTimeSeconds()+1;
    for (int32 I=0;I<2;++I)
    {
        auto* C=Cars[I].Get();
        if (C->Driver || GS->Cargo==C || FVector::Dist2D(Parking(I),Player->GetActorLocation())<325 ||
            (Cars[2].IsValid() && FVector::Dist2D(Parking(I),Cars[2]->GetActorLocation())<500) ||
            (!Force && (FVector::Dist2D(Player->GetActorLocation(),C->GetActorLocation())<420 ||
                        FMath::Abs(C->GetActorLocation().Y-Origin.Y+1150)>350)))
        {
            if (Force) Announce(GM.GetWorld(),TEXT("Clear the cars and the starting area"));
            return;
        }
    }
    for (int32 I=0;I<2;++I)
    {
        auto& Car=*Cars[I].Get();
        ReturnCar(Car,I);
        Car.Speed=2230;
        Car.ReleaseDriver(true);
    }
    TrafficAt=GM.GetWorld()->GetTimeSeconds()+16;
    bCollision=false;
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_BLOCK traffic=1"));
}

void FShadyportBlock::ReportCrime(UWorld* World)
{
    ++Reports;
    // Alternate a prompt response with a late patrol so both outcomes can be observed.
    if (!PatrolAt) PatrolAt=World->GetTimeSeconds()+((Arrests+Hauls)%2 ? 20. : 3.2);
    Announce(World,TEXT("Civilian report   /   Dock Bank"));
}

void FShadyportBlock::Reward(AShadyportGameMode& GM,uint8 Profile)
{
    if (Profile==ShadyportCity::Civil) ++Deliveries;
    else
    {
        PatrolAt=0;
        if (auto* PC=Cast<AShadyportPlayerController>(GM.GetWorld()->GetFirstPlayerController()))
            PC->ReportUntil=0;
        if (Profile==ShadyportCity::Police) ++Arrests;
        else ++Hauls;
    }
    Announce(GM.GetWorld(),Profile==ShadyportCity::Civil ? TEXT("Package delivered") :
        Profile==ShadyportCity::Police ? TEXT("Arrest on the block") : TEXT("Ferry extraction"));
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_BLOCK arrests=%d deliveries=%d hauls=%d"),Arrests,Deliveries,Hauls);
}

void FShadyportBlock::Step(AShadyportGameMode& GM)
{
    auto* World=GM.GetWorld();
    if (ShadyportAlpha::Active(World)) { ShadyportAlpha::Step(GM); return; }
    if (!bReady) { Reset(GM,false); return; }
    if (Shop.bLab)
    {
        if (auto* P=Visitor(World))
        {
            if (P->GetActorLocation().Z < -500) GM.ResetRunner(P);
            if (auto* PC=Cast<AShadyportPlayerController>(P->GetController()))
            {
                PC->TradeTick(P);
                PC->FieldTick(*P);
            }
        }
        TendRig(*World);
        return;
    }
    if (Shop.Open())
    {
        auto* P=Visitor(World);
        if (!P || !Shop.Available(*P) || (Shop.View==FShadyportBlockShop::EView::Shop && !Shop.Near(*P)))
            if (auto* PC=Cast<AShadyportPlayerController>(World->GetFirstPlayerController()))
                Shop.SetView(*PC,FShadyportBlockShop::EView::Closed);
    }
    const double Now=World->GetTimeSeconds();
    if (Now<StepAt) return;
    StepAt=Now+.1;
    for (int32 I=0;I<3;++I)
        if (auto* C=Cars[I].Get(); C && !C->Driver && FVector::Dist2D(C->GetActorLocation(),Origin)>18000)
            ReturnCar(*C,I);
    if (!bCollision && Cars[0].IsValid() && Cars[1].IsValid() &&
        Cars[0]->Integrity<100 && Cars[1]->Integrity<100 && FVector::Dist2D(Cars[0]->GetActorLocation(),Cars[1]->GetActorLocation())<700)
    {
        ++Crashes;
        bCollision=true;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_BLOCK crash=%d integrity=%d,%d"),Crashes,int32(Cars[0]->Integrity),int32(Cars[1]->Integrity));
    }
    if (!bPaused && Now>=TrafficAt) Traffic(GM,false);
}

void FShadyportBlock::Walk(AShadyportCharacter& Bot)
{
    if (!bReady || bPaused || Bot.Out()) return;
    auto* World=Bot.GetWorld();
    auto* GM=World->GetAuthGameMode<AShadyportGameMode>();
    auto* GS=World->GetGameState<AShadyportGameState>();
    auto* P=Visitor(World);
    auto* PS=P ? P->GetPlayerState<AShadyportPlayerState>() : nullptr;
    if (!GM || !PS) return;
    const FVector At=Bot.GetActorLocation();
    const double Now=World->GetTimeSeconds();
    auto& A=Agents[Bot.BotNumber];
    FVector Goal=At;
    auto* Thief=PS->Profile==ShadyportCity::Thief ? P : Agents[1].Pawn.Get();
    const auto* Identity=Thief ? Thief->GetPlayerState<AShadyportPlayerState>() : nullptr;
    const bool Wanted=Identity && Identity->bWanted && Thief->OnFootNow();
    if (Bot.LuredUntil>Now && !Bot.HasCase()) Goal=Bot.LurePoint;
    else if (Bot.BotNumber==1)
    {
        if (Thief!=&Bot) Goal=Origin+FVector(-1950,510,95);
        else if (Bot.HasCase()) Goal=Ferry;
        else
        {
            Goal=!GS->bLocked ? GS->Bag : A.bCard ? Vault : Card;
            if (FVector::Dist2D(At,Goal)<145 && Now>=A.NextAction)
            {
                if (GS->bLocked && A.Cipher)
                {
                    const int32 Divisor=A.Decoded==0 ? 1 : A.Decoded==1 ? 10 : 100;
                    GM->CityAction(&Bot,A.Cipher/Divisor%10);
                }
                else GM->Interact(&Bot,GS->Revision,false);
                A.NextAction=Now+.62;
            }
        }
    }
    else if (Bot.BotNumber==2)
    {
        if (!Wanted) PatrolAt=0;
        if (Wanted && PatrolAt && Now>=PatrolAt && Caldeira::CanSee(Bot,Thief->GetActorLocation()))
        {
            Goal=Thief->GetActorLocation();
            if (FVector::Dist(Goal,At)<190 && Now>=A.NextAction)
                GM->CityAction(&Bot,0);
        }
        else Goal=Origin+FVector(2110+290*FMath::Sin((Now-EnterAt)*.85),435,95);
    }
    else
    {
        Goal=A.bParcel ? Depot : Dispatch;
        if (Wanted && Now>=A.NextReport && Now>=A.NextAction && !PatrolAt)
            GM->CityAction(&Bot,4);
        else if (FVector::Dist2D(Goal,At)<140 && Now>=A.NextAction)
            GM->CityAction(&Bot,0);
    }
    // Route around either end of the central wall when following a visitor.
    const FVector Here=At-Origin,There=Goal-Origin;
    if (Here.X*There.X<0 && (FMath::Abs(Here.Y)<535 || FMath::Abs(There.Y)<535 || Here.Y*There.Y<0))
    {
        const double Side=There.Y<0 ? -1. : 1.;
        Goal=Origin+FVector((Here.X<0 ? -1. : 1.)*(Here.Y*Side<530 ? 310. : -310.),Side*620,95);
    }
    const FVector Direction=(Goal-At).GetSafeNormal2D();
    if (FVector::Dist2D(At,Goal)>52)
    {
        Bot.SetActorRotation(FRotator(0,Direction.Rotation().Yaw,0));
        Bot.AddMovementInput(Direction,1,true);
    }
}

// A target bot lent to the player's squad from the admin menu: it follows and revives its mates.
bool FShadyportBlock::SquadFollow(AShadyportCharacter& Bot)
{
    auto* World=Bot.GetWorld();
    auto* GM=World->GetAuthGameMode<AShadyportGameMode>();
    if (!GM || !Bot.OnFootNow()) return Bot.Downed();
    if (Bot.Patient) return true;
    AShadyportCharacter* Lead=nullptr;
    AShadyportCharacter* Hurt=nullptr;
    for (TActorIterator<AShadyportCharacter> It(World);It;++It)
    {
        if (*It==&Bot || It->Out() || !Bot.SquadMate(**It)) continue;
        if (It->Downed()) { if (!It->Rescuer) Hurt=*It; }
        else if (!It->IsBot()) Lead=*It;
    }
    auto* Goal=Hurt ? Hurt : Lead;
    if (!Goal) return false;
    const FVector Way=Goal->GetActorLocation()-Bot.GetActorLocation();
    const FRotator Facing(0,Way.Rotation().Yaw,0);
    Bot.SetActorRotation(FMath::RInterpConstantTo(Bot.GetActorRotation(),Facing,World->GetDeltaSeconds(),540));
    if (Way.Size2D()<=(Hurt ? 120. : 260.))
    {
        if (Hurt) GM->SquadInteract(&Bot);
        return true;
    }
    Bot.AddMovementInput(Way.GetSafeNormal2D(),1.f,true);
    return true;
}

void FShadyportBlock::Roam(AShadyportCharacter& Bot)
{
    if (!bReady || bPaused || Bot.Out() || HoldRig(Bot)) return;
    if (Bot.SquadId() && SquadFollow(Bot)) return;
    const double Now=Bot.GetWorld()->GetTimeSeconds();
    auto& A=Agents[Bot.BotNumber];
    // The deadline also covers a blocked path, so a bot never pushes against a parked car for long.
    if (Now>=A.NextAction)
    {
        const double Radius=LabRoam*FMath::Sqrt(FMath::FRand());
        A.Goal=Spawn(Bot.BotNumber)+FRotator(0,FMath::FRandRange(0.,360.),0).Vector()*Radius;
        A.NextAction=Now+FMath::FRandRange(.9,2.2);
    }
    const FVector Way=A.Goal-Bot.GetActorLocation();
    if (Way.SizeSquared2D()<900) return;
    const FRotator Facing(0,Way.Rotation().Yaw,0);
    Bot.SetActorRotation(FMath::RInterpConstantTo(Bot.GetActorRotation(),Facing,Bot.GetWorld()->GetDeltaSeconds(),540));
    // Ease into the goal, otherwise the stopping distance carries the bot out of its circle.
    Bot.AddMovementInput(Way.GetSafeNormal2D(),FMath::Clamp(Way.Size2D()/150.,.25,1.),true);
}

bool FShadyportBlock::Input(AShadyportPlayerController& PC,const FKey& Key)
{
    auto* World=PC.GetWorld();
    if (ShadyportAlpha::Active(World))
    {
        // Every player leaves alone. The cars, shop and flight of the admin run on the server.
        // The yard reset, bots and clearing stay with the solo rehearsal: they would change the room for everyone.
        if (ShadyportKeys::Is(EShadyportAction::Leave,Key))
        {
            UGameplayStatics::OpenLevel(&PC,TEXT("/Game/Shadyport/Maps/Menu"),true,TEXT("Alpha"));
            return true;
        }
        if (Shop.Input(PC,Key)) return true;
        if (!PC.AdminMode() || !ShadyportKeys::Is(EShadyportAction::Flight,Key)) return false;
        auto* P=Cast<AShadyportCharacter>(PC.GetPawn());
        if (P && !P->Ride && !P->Out())
            Announce(World,PC.ToggleAdminFlight(*P) ? TEXT("Flight · Point the camera and move forward") : TEXT("Flight off"));
        return true;
    }
    auto* GM=World->GetAuthGameMode<AShadyportGameMode>();
    if (!GM || !bReady) return false;
    if (Shop.Input(PC,Key)) return true;
    if (PC.AdminMode() && ShadyportKeys::Is(EShadyportAction::Flight,Key))
    {
        auto* P=Visitor(World);
        if (!P || P->Ride || P->Out()) return true;
        Announce(World,PC.ToggleAdminFlight(*P) ? TEXT("Flight · Point the camera and move forward") : TEXT("Flight off"));
    }
    else if (ShadyportKeys::Is(EShadyportAction::Leave,Key))
        UGameplayStatics::OpenLevel(&PC,TEXT("/Game/Shadyport/Maps/Menu"));
    else if (Shop.bLab)
    {
        if (ShadyportKeys::Is(EShadyportAction::Trial1,Key)) Reset(*GM,false);
        else if (ShadyportKeys::Is(EShadyportAction::Trial3,Key))
        {
            auto* P=Visitor(World);
            if (!P || !P->OnFootNow()) { Announce(World,TEXT("Exit the car to go to the targets")); return true; }
            P->GetCharacterMovement()->StopMovementImmediately();
            if (P->TeleportTo(Origin+FVector(6550,0,100),FRotator::ZeroRotator))
            {
                PC.SetControlRotation(FRotator::ZeroRotator);
                Announce(World,FString::Printf(TEXT("Targets   /   %d bots with vests"),LabLast-LabFirst+1));
            }
            else Announce(World,TEXT("Target access is occupied"));
        }
        else if (ShadyportKeys::Is(EShadyportAction::Trial2,Key))
        {
            if (auto* P=Visitor(World); P && !P->Ride)
            {
                Shop.ClearFleet();
                Announce(World,TEXT("Yard cleared of cars"));
            }
            else Announce(World,TEXT("Exit the car before clearing the yard"));
        }
        else return false;
    }
    else if (ShadyportKeys::Is(EShadyportAction::Trial1,Key) || ShadyportKeys::Is(EShadyportAction::Trial2,Key))
        Reset(*GM,ShadyportKeys::Is(EShadyportAction::Trial2,Key));
    else if (ShadyportKeys::Is(EShadyportAction::Trial3,Key)) Traffic(*GM,true);
    else if (ShadyportKeys::Is(EShadyportAction::Trial4,Key))
    {
        AShadyportCharacter* Nearest=nullptr;
        double Distance=1e9;
        for (int32 I : {4,5,1,2})
        {
            auto* Bot=Agents[I].Pawn.Get();
            if (!Bot || Bot->Out() || !PC.GetPawn()) continue;
            const double D=FVector::Dist2D(PC.GetPawn()->GetActorLocation(),Bot->GetActorLocation());
            if (D<Distance) { Distance=D; Nearest=Bot; }
        }
        if (Nearest) GM->Eliminate(Nearest);
    }
    else if (ShadyportKeys::Is(EShadyportAction::Practice,Key))
    {
        bPaused=!bPaused;
        if (bPaused)
        {
            for (auto& Agent : Agents)
                if (Agent.Pawn.IsValid()) Agent.Pawn->GetCharacterMovement()->StopMovementImmediately();
            for (int32 I=0;I<2;++I)
                if (auto* Car=Cars[I].Get(); Car && !Car->Driver) { Car->Speed=0; Car->ClearContact(); }
        }
        else TrafficAt=World->GetTimeSeconds()+1;
        Announce(World,bPaused ? TEXT("Automatic activity paused") : TEXT("Activity resumed"));
    }
    else return false;
    return true;
}
