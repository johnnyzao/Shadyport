#include "ShadyportBlock.h"
#include "ShadyportNametags.h"
#include "ShadyportCar.h"
#include "ShadyportCity.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

// Two rivals stand still. The shunt mark has no vest, the open lane keeps its vest:
// one just ahead of a parked car (the shunt), one alone in the next lane.
FVector FShadyportBlock::RigPost(int32 Id)
{
    const double Front=RigParked.X+AShadyportCar::FleetExtent(0).X+90.;
    return Id==RigFirst ? FVector(Front,RigParked.Y,0) : FVector(Front,RigOpen.Y,0);
}

void FShadyportBlock::BuildRig(AShadyportGameMode& GM)
{
    UWorld* World=GM.GetWorld();
    for (int32 Id=RigFirst;Id<=RigLast;++Id)
    {
        const FTransform T(FRotator(0,180,0),Spawn(Id));
        auto* Bot=World->SpawnActorDeferred<AShadyportCharacter>(AShadyportCharacter::StaticClass(),T,nullptr,nullptr,
            ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if (!Bot) continue;
        auto* PS=World->SpawnActor<AShadyportPlayerState>();
        if (!PS) { Bot->Destroy(); continue; }
        PS->SetPlayerId(10000+Id);
        PS->SetIsABot(true);
        PS->Profile=ShadyportCity::Thief;
        Bot->BotNumber=Id;
        Bot->bBotEast=PS->bEast=false;
        ShadyportNametags::DressBot(*PS);
        Bot->SetPlayerState(PS);
        auto* Movement=Bot->GetCharacterMovement();
        Movement->bRunPhysicsWithNoController=true;
        Movement->MaxWalkSpeed=220.f;
        Movement->SetMovementMode(MOVE_Walking);
        Bot->FinishSpawning(T);
        RigBots[Id-RigFirst]=Bot;
    }
    for (int32 I=0;I<2;++I)
    {
        const FVector Home=Origin+(I ? RigParked : RigStart);
        auto* Car=World->SpawnActor<AShadyportCar>(Home,FRotator::ZeroRotator);
        if (!Car) continue;
        // Orange is yours to drive, green waits to be shunted.
        Car->bEast=I==0;
        Car->SetGarageHome(Home);
        Car->Park();
        RigCars[I]=Car;
    }
}

void FShadyportBlock::ResetRig(AShadyportGameMode& GM)
{
    for (auto& Bot:RigBots) if (Bot.IsValid()) GM.ResetRunner(Bot.Get(),true);
    for (auto& Car:RigCars) if (Car.IsValid() && Car->Seats()==0) Car->Park();
    RigIdleAt=0;
}

bool FShadyportBlock::HoldRig(AShadyportCharacter& Bot)
{
    if (Bot.BotNumber<RigFirst || Bot.BotNumber>RigLast) return false;
    // The shunt mark goes without a vest, the open lane keeps the TestZone vest to show it absorbing first.
    if (Bot.BotNumber==RigFirst && Bot.PlateVest) Bot.SetPlateVest(0,true);
    if (Bot.GetCharacterMovement()->IsFalling()) return true;
    // After a shove, walk back to the mark and face the lane again.
    const FVector Way=Spawn(Bot.BotNumber)-Bot.GetActorLocation();
    if (Way.SizeSquared2D()>FMath::Square(60.))
    {
        Bot.SetActorRotation(FRotator(0,Way.Rotation().Yaw,0));
        Bot.AddMovementInput(Way.GetSafeNormal2D(),FMath::Clamp(Way.Size2D()/200.,.3,.8),true);
    }
    else Bot.SetActorRotation(FRotator(0,180,0));
    return true;
}

void FShadyportBlock::TendRig(UWorld& World)
{
    // A shunted car goes back to its bay, repaired, once it rests and nobody stands there.
    auto* Car=RigCars[1].Get();
    const FVector Home=Origin+RigParked;
    if (!Car || Car->Driver || Car->Seats() || Car->Speed!=0 || FVector::DistSquared2D(Car->GetActorLocation(),Home)<FMath::Square(150.))
    {
        RigIdleAt=0;
        return;
    }
    const double Now=World.GetTimeSeconds();
    if (!RigIdleAt) RigIdleAt=Now;
    if (Now-RigIdleAt<3.) return;
    // Only someone standing on the bay itself blocks the return. The mark ahead of it stays clear.
    const FVector Bay=AShadyportCar::FleetExtent(0)+FVector(45,45,0);
    for (TActorIterator<AShadyportCharacter> It(&World);It;++It)
    {
        const FVector Off=It->GetActorLocation()-Home;
        if (!It->Out() && !It->Ride && FMath::Abs(Off.X)<Bay.X && FMath::Abs(Off.Y)<Bay.Y) return;
    }
    Car->Park();
    RigIdleAt=0;
}
