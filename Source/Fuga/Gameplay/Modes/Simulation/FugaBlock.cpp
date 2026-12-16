#include "FugaBlock.h"
#include "FugaKeys.h"
#include "FugaCaldeira.h"
#include "EngineUtils.h"
#include "FugaGame.h"
#include "FugaCar.h"
#include "FugaCity.h"
#include "FugaConnection.h"
#include "FugaContact.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

namespace
{
    AFugaCharacter* Visitor(UWorld* World)
    {
        const auto* PC=World->GetFirstPlayerController();
        return PC ? Cast<AFugaCharacter>(PC->GetPawn()) : nullptr;
    }
    FVector Parking(int32 Index)
    {
        return FFugaBlock::Origin+(Index==2 ? FVector(-2360,303,73) : FVector(Index ? 2300 : -2300,-1150,73));
    }
    void ReturnCar(AFugaCar& Car,int32 Index)
    {
        Car.Park();
        Car.SetActorLocationAndRotation(Parking(Index),FRotator(0,Index==1 ? 180 : 0,0));
        Car.ResetMotion();
    }
}

FVector FFugaBlock::Spawn(int32 Id) const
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
        return Origin+FVector(-5120,0,100);
    }
    static const FVector Starts[]={
        {-2360,0,100},{-1540,780,100},{2180,390,100},{-1920,1250,100},
        {-1600,-590,100},{1580,-590,100},
        {-1900,-5000,100},{-900,-5000,100},{100,-5000,100}
    };
    return Origin+Starts[FMath::Clamp(Id,0,8)];
}

void FFugaBlock::Begin(AFugaGameMode& GM)
{
    UWorld* World=GM.GetWorld();
    for (int32 I=Shop.bLab ? LabFirst : 1;I<=(Shop.bLab ? LabLast : 8);++I)
    {
        const FTransform T(FRotator::ZeroRotator,Spawn(I));
        auto* Bot=World->SpawnActorDeferred<AFugaCharacter>(AFugaCharacter::StaticClass(),T,nullptr,nullptr,
            ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if (!Bot) continue;
        auto* PS=World->SpawnActor<AFugaPlayerState>();
        if (!PS) { Bot->Destroy(); continue; }
        PS->SetPlayerId(10000+I);
        PS->SetIsABot(true);
        PS->Profile=Shop.bLab ? FugaCity::Thief : I==3 ? FugaCity::Civil : I==2 || I==5 || I>=6 ? FugaCity::Police : FugaCity::Thief;
        Bot->BotNumber=I;
        Bot->bBotEast=PS->bEast=PS->Profile==FugaCity::Police;
        Bot->SetPlayerState(PS);
        auto* Movement=Bot->GetCharacterMovement();
        Movement->bRunPhysicsWithNoController=true;
        Movement->MaxWalkSpeed=Shop.bLab ? 230.f+I%4*45.f : I==3 ? 250.f : I==2 ? 430.f : 370.f;
        Movement->SetMovementMode(MOVE_Walking);
        Bot->FinishSpawning(T);
        Agents[I].Pawn=Bot;
        ++GM.GetGameState<AFugaGameState>()->BotCount;
    }
    if (Shop.bLab)
    {
        UE_LOG(LogTemp,Display,TEXT("FUGA_PATIO bots=%d cars=0"),GM.GetGameState<AFugaGameState>()->BotCount);
        return;
    }
    for (int32 I=0;I<3;++I)
    {
        auto* Car=World->SpawnActor<AFugaCar>(Parking(I),FRotator::ZeroRotator);
        if (!Car) continue;
        Cars[I]=Car;
        Car->bEast=I==1;
        ReturnCar(*Car,I);
    }
    UE_LOG(LogTemp,Display,TEXT("FUGA_BLOCK bots=%d cars=%d"),GM.GetGameState<AFugaGameState>()->BotCount,
        int32(Cars[0].IsValid())+int32(Cars[1].IsValid())+int32(Cars[2].IsValid()));
}

void FFugaBlock::Announce(UWorld* World,const FString& Line)
{
    Bulletin=Line;
    NoticeUntil=World->GetTimeSeconds()+2.8;
    UE_LOG(LogTemp,Display,TEXT("FUGA_BLOCK %s"),*Line);
}

void FFugaBlock::Reset(AFugaGameMode& GM,bool Cycle)
{
    auto* World=GM.GetWorld();
    for (TActorIterator<AFugaCloud> It(World);It;++It) It->Destroy();
    auto* P=Visitor(World);
    auto* PC=P ? Cast<AFugaPlayerController>(P->GetController()) : nullptr;
    auto* PS=P ? P->GetPlayerState<AFugaPlayerState>() : nullptr;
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
        Falls=0;
        bReady=true;
        Announce(World,TEXT("Pátio da Foz   /   Ensaio livre"));
        return;
    }
    GM.ResetBank();
    PC->ReportUntil=PC->NextReport=PC->NextAction=PC->MessageUntil=0;
    if (Cycle) PS->Profile=(PS->Profile+1)%3;
    PS->bEast=PS->Profile==FugaCity::Police;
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
    FugaContact::Clear(World);
    Crashes=Falls=Reports=Arrests=Deliveries=Hauls=0;
    bReady=true;
    bPaused=bCollision=false;
    EnterAt=World->GetTimeSeconds();
    TrafficAt=EnterAt+2.5;
    PatrolAt=StepAt=0;
    Announce(World,FString::Printf(TEXT("Doca 09   /   %s   /   Treino livre"),FugaCity::Name(PS->Profile)));
    UE_LOG(LogTemp,Display,TEXT("FUGA_BLOCK reset profile=%d"),int32(PS->Profile));
}

void FFugaBlock::Traffic(AFugaGameMode& GM,bool Force)
{
    auto* GS=GM.GetGameState<AFugaGameState>();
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
            if (Force) Announce(GM.GetWorld(),TEXT("Liberta os carros e a zona de partida"));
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
    UE_LOG(LogTemp,Display,TEXT("FUGA_BLOCK traffic=1"));
}

void FFugaBlock::ReportCrime(UWorld* World)
{
    ++Reports;
    // Alternate a prompt response with a late patrol so both outcomes can be observed.
    if (!PatrolAt) PatrolAt=World->GetTimeSeconds()+((Arrests+Hauls)%2 ? 20. : 3.2);
    Announce(World,TEXT("Denúncia civil   /   Banco da Doca"));
}

void FFugaBlock::Reward(AFugaGameMode& GM,uint8 Profile)
{
    if (Profile==FugaCity::Civil) ++Deliveries;
    else
    {
        PatrolAt=0;
        if (auto* PC=Cast<AFugaPlayerController>(GM.GetWorld()->GetFirstPlayerController()))
            PC->ReportUntil=0;
        if (Profile==FugaCity::Police) ++Arrests;
        else ++Hauls;
    }
    Announce(GM.GetWorld(),Profile==FugaCity::Civil ? TEXT("Encomenda entregue") :
        Profile==FugaCity::Police ? TEXT("Detenção no quarteirão") : TEXT("Extração no ferry"));
    UE_LOG(LogTemp,Display,TEXT("FUGA_BLOCK arrests=%d deliveries=%d hauls=%d"),Arrests,Deliveries,Hauls);
}

void FFugaBlock::Step(AFugaGameMode& GM)
{
    auto* World=GM.GetWorld();
    if (!bReady) { Reset(GM,false); return; }
    if (Shop.bLab)
    {
        if (auto* P=Visitor(World))
        {
            if (P->GetActorLocation().Z < -500) GM.ResetRunner(P);
            if (auto* PC=Cast<AFugaPlayerController>(P->GetController()))
            {
                PC->TradeTick(P);
                PC->FieldTick(*P);
            }
        }
        return;
    }
    if (Shop.Open())
    {
        auto* P=Visitor(World);
        if (!P || !Shop.Available(*P) || (Shop.View==FFugaBlockShop::EView::Shop && !Shop.Near(*P)))
            if (auto* PC=Cast<AFugaPlayerController>(World->GetFirstPlayerController()))
                Shop.SetView(*PC,FFugaBlockShop::EView::Closed);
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
        UE_LOG(LogTemp,Display,TEXT("FUGA_BLOCK crash=%d integrity=%d,%d"),Crashes,int32(Cars[0]->Integrity),int32(Cars[1]->Integrity));
    }
    if (!bPaused && Now>=TrafficAt) Traffic(GM,false);
}

void FFugaBlock::Walk(AFugaCharacter& Bot)
{
    if (!bReady || bPaused || Bot.Out()) return;
    auto* World=Bot.GetWorld();
    auto* GM=World->GetAuthGameMode<AFugaGameMode>();
    auto* GS=World->GetGameState<AFugaGameState>();
    auto* P=Visitor(World);
    auto* PS=P ? P->GetPlayerState<AFugaPlayerState>() : nullptr;
    if (!GM || !PS) return;
    const FVector At=Bot.GetActorLocation();
    const double Now=World->GetTimeSeconds();
    auto& A=Agents[Bot.BotNumber];
    FVector Goal=At;
    auto* Thief=PS->Profile==FugaCity::Thief ? P : Agents[1].Pawn.Get();
    const auto* Identity=Thief ? Thief->GetPlayerState<AFugaPlayerState>() : nullptr;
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

void FFugaBlock::Roam(AFugaCharacter& Bot)
{
    if (!bReady || bPaused || Bot.Out()) return;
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

bool FFugaBlock::Input(AFugaPlayerController& PC,const FKey& Key)
{
    auto* World=PC.GetWorld();
    auto* GM=World->GetAuthGameMode<AFugaGameMode>();
    if (!GM || !bReady) return false;
    if (Shop.Input(PC,Key)) return true;
    if (PC.AdminMode() && FugaKeys::Is(EFugaAction::Flight,Key))
    {
        auto* P=Visitor(World);
        if (!P || P->Ride || P->Out()) return true;
        auto* Move=P->GetCharacterMovement();
        Move->StopMovementImmediately();
        if (!Move->IsFlying()) WalkAcceleration=Move->MaxAcceleration;
        Move->MaxFlySpeed=Shop.bLab ? 5400.f : 1800.f;
        Move->MaxAcceleration=Shop.bLab && !Move->IsFlying() ? 20000.f : WalkAcceleration;
        Move->BrakingDecelerationFlying=Shop.bLab ? 24000.f : 5000.f;
        Move->SetMovementMode(Move->IsFlying() ? MOVE_Falling : MOVE_Flying);
        Announce(World,Move->IsFlying() ? TEXT("Voo · Orienta a câmara e avança") : TEXT("Voo desligado"));
    }
    else if (FugaKeys::Is(EFugaAction::Leave,Key))
        UGameplayStatics::OpenLevel(&PC,TEXT("/Game/Fuga/Maps/Menu"));
    else if (Shop.bLab)
    {
        if (FugaKeys::Is(EFugaAction::Trial1,Key)) Reset(*GM,false);
        else if (FugaKeys::Is(EFugaAction::Trial3,Key))
        {
            auto* P=Visitor(World);
            if (!P || !P->OnFootNow()) { Announce(World,TEXT("Sai do carro para ir aos alvos")); return true; }
            P->GetCharacterMovement()->StopMovementImmediately();
            if (P->TeleportTo(Origin+FVector(6550,0,100),FRotator::ZeroRotator))
            {
                PC.SetControlRotation(FRotator::ZeroRotator);
                Announce(World,FString::Printf(TEXT("Alvos   /   %d bots com colete"),LabLast-LabFirst+1));
            }
            else Announce(World,TEXT("Acesso aos alvos ocupado"));
        }
        else if (FugaKeys::Is(EFugaAction::Trial2,Key))
        {
            if (auto* P=Visitor(World); P && !P->Ride)
            {
                Shop.ClearFleet();
                Announce(World,TEXT("Pátio livre de carros"));
            }
            else Announce(World,TEXT("Sai do carro antes de limpar o pátio"));
        }
        else return false;
    }
    else if (FugaKeys::Is(EFugaAction::Trial1,Key) || FugaKeys::Is(EFugaAction::Trial2,Key))
        Reset(*GM,FugaKeys::Is(EFugaAction::Trial2,Key));
    else if (FugaKeys::Is(EFugaAction::Trial3,Key)) Traffic(*GM,true);
    else if (FugaKeys::Is(EFugaAction::Trial4,Key))
    {
        AFugaCharacter* Nearest=nullptr;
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
    else if (FugaKeys::Is(EFugaAction::Practice,Key))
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
        Announce(World,bPaused ? TEXT("Atividade automática suspensa") : TEXT("Atividade retomada"));
    }
    else return false;
    return true;
}
