#include "ShadyportGame.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportCar.h"
#include "ShadyportImpactRules.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"

// Shadyport.TestRunOver in the Pátio: a driven car runs people over, a shunted car only shoves them.
// A car never kills, takes the vest first, and never ends with someone inside its body.
struct FShadyportRunOverTest
{
    static void Run(UWorld* World)
    {
        if (!World || World->GetNetMode()!=NM_Standalone || !World->GetAuthGameMode<AShadyportGameMode>() ||
            !World->GetMapName().EndsWith(TEXT("Patio"))) return;
        using namespace ShadyportImpact::RunOver;
        TGuardValue<bool> Training(World->GetGameState<AShadyportGameState>()->bCity,false);
        const FVector Centre(0,0,12000);
        const FRotator Facing(0,0,0);
        const FVector Ahead=Facing.Vector();
        auto* Driver=World->SpawnActor<AShadyportCharacter>(Centre-FVector(0,3000,0),Facing);
        auto* Target=World->SpawnActor<AShadyportCharacter>(Centre+FVector(0,3000,0),Facing);
        auto* Car=World->SpawnActor<AShadyportCar>(Centre,Facing);
        auto* Parked=World->SpawnActor<AShadyportCar>(Centre+FVector(0,-6000,0),Facing);
        if (!Driver || !Target || !Car || !Parked)
        {
            for (AActor* Actor:TArray<AActor*>{Driver,Target,Car,Parked}) if (Actor) Actor->Destroy();
            UE_LOG(LogTemp,Error,TEXT("SHADYPORT_RUNOVER_TEST FAIL spawn"));
            return;
        }
        Driver->BotNumber=1;
        Target->BotNumber=2;
        Target->bBotEast=true;
        int32 Failed=0;
        auto Check=[&](const TCHAR* Case,bool bPass,int32 HP,const FVector& Launch)
        {
            if (!bPass) ++Failed;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RUNOVER_TEST %s %s hp=%d armor=%d out=%d launch=%.0f,%.0f,%.0f mode=%d"),
                bPass ? TEXT("PASS") : TEXT("FAIL"),Case,HP,Target->Armor,int32(Target->Out()),Launch.X,Launch.Y,Launch.Z,
                int32(Target->GetCharacterMovement()->MovementMode));
        };
        // Place the target just ahead of the car, reset everything that a previous case touched.
        auto Prepare=[&](AShadyportCar& Striker,float Speed,const FVector& Lent,bool bSameTeam)
        {
            Target->StartLife(Striker.GetActorLocation()+Ahead*(Striker.CollisionExtent().X+70),Facing);
            Target->Armor=0;
            Target->ShieldUntil=0;
            // Stand the runner up as in a match. A character spawned without a tick has no movement mode yet.
            Target->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
            Target->GetCharacterMovement()->PendingLaunchVelocity=FVector::ZeroVector;
            Driver->bBotEast=bSameTeam;
            Striker.ClearContact();
            Striker.Struck.Reset();
            Striker.Speed=Speed;
            Striker.Slip=0;
            Striker.Lent=Lent;
            Striker.LastDriver=Driver;
            Striker.LastDriverAt=World->TimeSeconds;
        };
        auto Drive=[&](AShadyportCar& Striker)
        {
            FRotator Face=Striker.GetActorRotation();
            const FVector From=Striker.GetActorLocation();
            const FVector To=Striker.SweepDrive(From,From+Ahead*160,Face,Ahead,160.f/FMath::Max(1.f,Striker.Speed));
            // The car carries on: the person never acts as a wall.
            return FVector::Dist(From,To)>150.;
        };
        auto Launched=[&]{ return Target->GetCharacterMovement()->PendingLaunchVelocity; };
        // The capsule footprint still overlaps the car's body box.
        auto Inside=[&](const AShadyportCar& Striker)
        {
            const FVector Local=Striker.GetActorTransform().InverseTransformPosition(Target->GetActorLocation());
            const FVector Box=Striker.CollisionExtent();
            const float Radius=Target->GetCapsuleComponent()->GetScaledCapsuleRadius();
            return FMath::Abs(Local.X)<Box.X+Radius-1 && FMath::Abs(Local.Y)<Box.Y+Radius-1;
        };

        // 1. Driven at 60 km/h into a rival: heavy hit, thrown clear, car keeps going.
        Prepare(*Car,60/.036f,FVector::ZeroVector,false);
        bool Through=Drive(*Car);
        Check(TEXT("driven60"),Through && Target->HP==100-Damage(60/.036) && !Target->Out() && Launched().Z>=500 && !Inside(*Car),
            Target->HP,Launched());

        // 2. Same car and speed, but all of it lent by a push: no damage, only a low shove.
        Prepare(*Car,60/.036f,Ahead*(60/.036f),false);
        Through=Drive(*Car);
        Check(TEXT("lent60"),Through && Target->HP==100 && Launched().Z>0 && Launched().Z<200 && Launched().Dot(Ahead)<=650,Target->HP,Launched());

        // 3. A teammate behind the wheel: thrown, never hurt.
        Prepare(*Car,60/.036f,FVector::ZeroVector,true);
        Through=Drive(*Car);
        Check(TEXT("teammate"),Through && Target->HP==100 && Launched().Z>=500,Target->HP,Launched());

        // 4. Flat out at 200 km/h: 60 at most, nobody knocked out.
        Prepare(*Car,200/.036f,FVector::ZeroVector,false);
        const int32 KOs=Driver->KOs;
        Through=Drive(*Car);
        Check(TEXT("top200"),Through && Target->HP==100-MaxDamage && !Target->Out() && Driver->KOs==KOs && !Inside(*Car),
            Target->HP,Launched());

        // 5. Same hit on someone already hurt: left on 1 HP, still standing.
        Prepare(*Car,200/.036f,FVector::ZeroVector,false);
        Target->HP=30;
        Through=Drive(*Car);
        Check(TEXT("never-kills"),Through && Target->HP==1 && !Target->Out() && Driver->KOs==KOs,Target->HP,Launched());

        // 6. A vest takes the hit first.
        Prepare(*Car,200/.036f,FVector::ZeroVector,false);
        Target->Armor=50;
        Through=Drive(*Car);
        Check(TEXT("vest-first"),Through && Target->Armor==0 && Target->HP==90,Target->HP,Launched());

        // 7. Someone already half inside the nose of a slow car is cleared out, never swallowed.
        Prepare(*Car,10/.036f,FVector::ZeroVector,false);
        Target->SetActorLocation(Car->GetActorLocation()+Ahead*(Car->CollisionExtent().X-20)+FVector(0,0,0));
        Through=Drive(*Car);
        Check(TEXT("inside"),Through && !Inside(*Car) && Target->HP==100,Target->HP,Launched());

        // 8. The real PIT: a rammer hits a parked car, which slides into someone standing ahead of it.
        Parked->SetActorLocationAndRotation(Centre+FVector(0,-6000,0),Facing);
        Prepare(*Parked,0,FVector::ZeroVector,false);
        Parked->LastDriver.Reset();
        Car->SetActorLocationAndRotation(Parked->GetActorLocation()-Ahead*(Parked->CollisionExtent().X+Car->CollisionExtent().X+40),Facing);
        Car->ClearContact();
        Car->Struck.Reset();
        Car->Speed=80/.036f;
        Car->LastDriver=Driver;
        Car->LastDriverAt=World->TimeSeconds;
        {
            FRotator Face=Car->GetActorRotation();
            const FVector From=Car->GetActorLocation();
            Car->SweepDrive(From,From+Ahead*120,Face,Ahead,120.f/Car->Speed);
        }
        const float Pushed=Parked->Speed;
        const double LentShare=Parked->Lent.Dot(Ahead);
        Through=Drive(*Parked);
        Check(TEXT("pit"),Pushed>300 && LentShare>=Pushed-1 && Through && Target->HP==100 && !Target->Out() &&
            Launched().Z>0 && Launched().Z<200 && !Inside(*Parked),Target->HP,Launched());

        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RUNOVER_TEST %s failed=%d pushed=%.0f lent=%.0f"),
            Failed ? TEXT("FAIL") : TEXT("PASS"),Failed,Pushed,LentShare);
        for (AActor* Actor:TArray<AActor*>{Driver,Target,Car,Parked}) Actor->Destroy();
    }
};

namespace
{
    FAutoConsoleCommandWithWorld RunOverTest(TEXT("Shadyport.TestRunOver"),TEXT("Check car impacts on people on foot."),
        FConsoleCommandWithWorldDelegate::CreateStatic(&FShadyportRunOverTest::Run));
}
#endif
