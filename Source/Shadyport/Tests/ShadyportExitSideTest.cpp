#include "CoreMinimal.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportCar.h"
#include "ShadyportCharacter.h"
#include "ShadyportImpactRules.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

// Shadyport.TestExitSide in the TestZone. Every occupant leaves on the side they sit on.
// The other side is only for a blocked own side, and the ends for two blocked sides.
// Leaving is possible at any speed and costs health above 30 km/h.
namespace
{
    void TestExitSide(UWorld* World)
    {
        if (!World || World->GetNetMode()!=NM_Standalone || !World->GetMapName().EndsWith(TEXT("TestZone"))) return;
        auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        const FVector Centre(0,0,12000);
        FActorSpawnParameters Always;
        Always.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        TArray<AActor*> Made;
        const auto Box=[&](const FVector& At,const FVector& Size)
        {
            auto* Block=World->SpawnActor<AStaticMeshActor>(At,FRotator::ZeroRotator,Always);
            Block->SetMobility(EComponentMobility::Movable);
            Block->GetStaticMeshComponent()->SetStaticMesh(Cube);
            Block->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
            Block->SetActorScale3D(Size/100.);
            Made.Add(Block);
            return Block;
        };
        Box(Centre-FVector(0,0,10),FVector(4000,4000,20));
        int32 Checks=0,Failed=0;
        enum { Open, Tight, OwnBlocked, BothBlocked, SlideLeft, SlideRight, Neighbour, Cases };
        const TCHAR* Names[]={TEXT("open"),TEXT("tight"),TEXT("own_blocked"),TEXT("both_blocked"),TEXT("slide_left"),TEXT("slide_right"),TEXT("neighbour")};
        for (const int32 Model:{7,10,11,12,13,14,15,16,17,18})
        {
            auto* Car=World->SpawnActor<AShadyportCar>(Centre+FVector(0,0,73),FRotator::ZeroRotator,Always);
            auto* Rider=World->SpawnActor<AShadyportCharacter>(Centre+FVector(0,1500,100),FRotator::ZeroRotator,Always);
            auto* Other=World->SpawnActor<AShadyportCharacter>(Centre+FVector(300,1500,100),FRotator::ZeroRotator,Always);
            Made.Append({Car,Rider,Other});
            const bool bReady=Car && Rider && Other && Car->SelectFleetCar(Model);
            if (!bReady) { ++Failed; UE_LOG(LogTemp,Error,TEXT("EXIT_SIDE FAIL spawn model=%d"),Model); break; }
            Car->SetActorTickEnabled(false);
            Rider->SetActorTickEnabled(false);
            Other->SetActorTickEnabled(false);
            Rider->BotNumber=1;
            Other->BotNumber=2;
            const FVector Extent=Car->CollisionExtent();
            for (int32 Seat=0;Seat<Car->SeatCount();++Seat)
            {
                const double Own=Seat==0 ? -1. : 1.;
                for (int32 Case=0;Case<Cases;++Case)
                {
                    if (Case==Neighbour && Seat!=2) continue;
                    TArray<AActor*> Walls;
                    const auto Wall=[&](double Side,double Gap)
                    { Walls.Add(Box(Car->GetActorLocation()+FVector(0,Side*(Extent.Y+Gap+10),30),FVector(900,20,300))); };
                    if (Case==Tight) Wall(Own,100);
                    if (Case==OwnBlocked || Case==BothBlocked) Wall(Own,25);
                    if (Case==BothBlocked) Wall(-Own,25);
                    Car->Speed=Case==SlideLeft || Case==SlideRight ? 600 : 0;
                    Car->Slip=Case==SlideLeft ? -30 : Case==SlideRight ? 30 : 0;
                    // An old left-hand entry must not decide the way out of the rear seat.
                    Car->bRearAccessLeft=true;
                    const auto Leave=[&](AShadyportCharacter& Who,int32 From)
                    {
                        Who.Ride=Car;
                        Who.RideSeat=From;
                        Who.GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                        if (!From) Car->Driver=&Who;
                        Who.Dismount(false,FRotator::ZeroRotator);
                        Who.GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
                        return Car->GetActorTransform().InverseTransformPosition(Who.GetActorLocation());
                    };
                    Other->SetActorLocation(Centre+FVector(300,1500,100));
                    if (Case==Neighbour) Leave(*Other,1);
                    const FVector At=Leave(*Rider,Seat);
                    const double Out=At.Y*(Case==OwnBlocked ? -Own : Own);
                    const bool bOk=!Rider->Ride && (Case==BothBlocked ? FMath::Abs(At.X)>Extent.X : Out>Extent.Y);
                    ++Checks;
                    if (!bOk) ++Failed;
                    UE_LOG(LogTemp,Display,TEXT("EXIT_SIDE %s model=%d seat=%d case=%s x=%.0f y=%.0f"),
                        bOk ? TEXT("ok") : TEXT("FAIL"),Model,Seat,Names[Case],At.X,At.Y);
                    Rider->Ride=nullptr;
                    Car->Driver=nullptr;
                    Rider->SetActorLocation(Centre+FVector(0,1500,100));
                    for (AActor* Block:Walls) { Made.Remove(Block); Block->Destroy(); }
                }
            }
            for (const double Kmh:{0.,30.,50.,80.,100.,140.}) for (const bool bForced:{false,true})
            {
                Car->Slip=0;
                Car->Speed=Kmh/3.6*100.;
                const int32 Loss=bForced ? 0 : ShadyportImpact::Exit(Car->ExitSpeedCmSec());
                Rider->HP=100;
                Rider->Ride=Car;
                Rider->RideSeat=0;
                Car->Driver=Rider;
                Rider->Dismount(bForced,FRotator::ZeroRotator);
                const bool bOk=!Rider->Ride && Rider->HP==100-Loss;
                ++Checks;
                if (!bOk) ++Failed;
                UE_LOG(LogTemp,Display,TEXT("EXIT_SIDE %s model=%d speed=%.0f forced=%d hp=%d"),
                    bOk ? TEXT("ok") : TEXT("FAIL"),Model,Kmh,int32(bForced),Rider->HP);
                Rider->Ride=nullptr;
                Car->Driver=nullptr;
                Car->Speed=0;
                Rider->SetActorLocation(Centre+FVector(0,1500,100));
            }
            for (AActor* Actor:TArray<AActor*>{Car,Rider,Other}) { Made.Remove(Actor); Actor->Destroy(); }
        }
        for (AActor* Actor:Made) if (Actor) Actor->Destroy();
        UE_LOG(LogTemp,Display,TEXT("EXIT_SIDE_TEST %s checks=%d failed=%d"),Failed || !Checks ? TEXT("FAIL") : TEXT("PASS"),Checks,Failed);
    }

    FAutoConsoleCommandWithWorld ExitSideTest(TEXT("Shadyport.TestExitSide"),TEXT("Check the side each car occupant leaves on."),
        FConsoleCommandWithWorldDelegate::CreateStatic(&TestExitSide));
}
#endif
