#include "ShadyportGame.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportBodyMesh.h"
#include "ShadyportCar.h"
#include "ShadyportContact.h"
#include "ShadyportFpsRules.h"
#include "ShadyportLocomotion.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"

// Third-person shots beside a car: the reticle decides whether the car is hit, standing or crouched.
struct FShadyportLowShotTest
{
    static void Run(UWorld* World)
    {
        if (!World || World->GetNetMode()!=NM_Standalone || !World->GetAuthGameMode<AShadyportGameMode>() ||
            !World->GetMapName().EndsWith(TEXT("Patio"))) return;

        auto* GS=World->GetGameState<AShadyportGameState>();
        TGuardValue<bool> Training(GS->bCity,false);
        TGuardValue<double> Started(GS->StartSeconds,-1);
        const FVector Garage(6000,0,12000);
        const double Ground=Garage.Z-73;
        auto* Car=World->SpawnActor<AShadyportCar>(Garage,FRotator::ZeroRotator);
        bool bPassed=Car!=nullptr;
        for (const bool bLow:{false,true})
        {
            auto* Runner=World->SpawnActor<AShadyportCharacter>(Garage-FVector(0,900,0),FRotator(0,90,0));
            if (!Car || !Runner) { bPassed=false; break; }
            Runner->BotNumber=1;
            Runner->StartLife(Runner->GetActorLocation(),FRotator(0,90,0));
            Runner->PrimaryDesign=0;
            Runner->bCompact=false;
            // Without a controller the runner has no movement mode, and cannot crouch.
            Runner->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
            if (bLow && (!Runner->SetLowHeight(ShadyportLocomotion::CrouchHalfHeight) || Runner->LowEyeHeight()>30.f))
            {
                bPassed=false;
                UE_LOG(LogTemp,Error,TEXT("SHADYPORT_LOWSHOT FAIL crouch"));
            }
            // Settle the crouch blend that sets the height of the shoulder camera.
            auto* Pose=CastChecked<UShadyportBodyMesh>(Runner->GetMesh());
            Pose->UpdateLocomotion(EShadyportLowMove::None,bLow,0,0,0,FVector::ZeroVector,2.f);
            if (!FMath::IsNearlyEqual(Pose->ShoulderHeight(),bLow ? 129.f : 160.f,.1f)) bPassed=false;
            const double Half=Runner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

            // Returns whether the car took the shot. Seen: the reticle was on it. Side: the line from
            // the body to the same aim point, at the height of the lens, meets it, so a corner or a curved roof covers the runner.
            const auto Shoot=[&](const FRotator& View,float Aim,bool& bSeen,bool& bSide,bool& bFired)
            {
                Car->RepairInPlace();
                Runner->Charge=Runner->Capacity();
                Runner->ServerReady=Runner->EquipUntil=Runner->ReloadUntil=0;
                const FVector Eye=Runner->GetActorLocation()+FVector(0,0,Runner->LowEyeHeight());
                Runner->Eyes->SetRelativeLocation(FVector(0,0,Runner->LowEyeHeight()));
                const FVector Lens=Runner->ShoulderCamera(Eye,View,1,Aim,1);
                const FVector Way=ShadyportFps::SampleDirection(View,Runner->DesignIndex(),0,0,0);
                FHitResult Sight;
                uint8 Kind=0;
                uint64 Address=0;
                ShadyportContact::Resolve(World,Lens,Lens+Way*20000,FCollisionQueryParams(SCENE_QUERY_STAT(LowShotTest),false,Runner),Sight,Kind,Address);
                bSeen=Sight.GetActor()==Car;
                // Half a centimetre of tolerance: this line and the shot differ by millimetres along an edge,
                // above the roof or below the sills.
                bSide=false;
                for (const double Off:{-.5,0.,.5})
                {
                    const FVector Shift(0,0,Off);
                    FHitResult Body;
                    ShadyportContact::Resolve(World,Lens+FVector(Eye.X-Lens.X,0,0)+Shift,Lens+Way*20000+Shift,
                        FCollisionQueryParams(SCENE_QUERY_STAT(LowShotTest),false,Runner),Body,Kind,Address);
                    bSide|=Body.GetActor()==Car;
                }
                const int32 Before=Runner->Ammo();
                Runner->ResolveAttempt(View,1,Aim,1);
                bFired=Runner->Ammo()<Before;
                return !Car->Pits.IsEmpty() || Car->BrokenPanes!=0;
            };

            for (int32 Model=0;Model<=AShadyportCar::LastGarageCar;++Model)
            {
                if (!Car->SelectFleetCar(Model)) { bPassed=false; continue; }
                int32 Clear=0,Corner=0,Stolen=0,On=0,Lost=0,Tucked=0;
                for (const double Gap:{170.,220.,300.})
                for (const float Aim:{0.f,1.f})
                for (double Pitch=-24;Pitch<=30;Pitch+=.5)
                {
                    Runner->SetActorLocation(FVector(Garage.X,Garage.Y-Gap,Ground+Half));
                    bool bSeen=false,bSide=false,bFired=false;
                    const bool bHit=Shoot(FRotator(Pitch,90,0),Aim,bSeen,bSide,bFired);
                    if (!bFired) { ++Tucked; continue; }
                    if (bSeen) { ++On; Lost+=!bHit; }
                    else if (bSide) ++Corner;
                    else { ++Clear; Stolen+=bHit; }
                }
                const bool bOk=Clear>0 && On>0 && !Stolen && !Lost;
                bPassed&=bOk;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOWSHOT_MODEL %s low=%d model=%d clear=%d corner=%d stolen=%d on=%d lost=%d tucked=%d"),
                    bOk ? TEXT("PASS") : TEXT("FAIL"),int(bLow),Model,Clear,Corner,Stolen,On,Lost,Tucked);
            }

            if (bLow)
            {
                // A slab right above the head keeps the shot below it: the car is in the way again.
                Car->SelectFleetCar(0);
                Runner->SetActorLocation(FVector(Garage.X,Garage.Y-220,Ground+Half));
                auto* Holder=World->SpawnActor<AActor>();
                auto* Slab=NewObject<UBoxComponent>(Holder);
                Holder->SetRootComponent(Slab);
                Slab->InitBoxExtent(FVector(40,40,3));
                Slab->SetWorldLocation(FVector(Garage.X,Garage.Y-220,Ground+135));
                Slab->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                Slab->SetCollisionResponseToAllChannels(ECR_Ignore);
                Slab->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
                Slab->RegisterComponent();
                bool bSeen=false,bSide=false,bFired=false;
                bool bHit=false;
                for (double Pitch=-10;Pitch<=30;Pitch+=.5)
                {
                    // First ray whose reticle clears the roof.
                    bHit=Shoot(FRotator(Pitch,90,0),0,bSeen,bSide,bFired);
                    if (!bSeen && !bSide) break;
                }
                const bool bCeiling=bFired && !bSeen && bHit;
                bPassed&=bCeiling;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOWSHOT_CEILING %s fired=%d seen=%d hit=%d"),
                    bCeiling ? TEXT("PASS") : TEXT("FAIL"),int(bFired),int(bSeen),int(bHit));
                Holder->Destroy();
            }
            Runner->Destroy();
        }
        if (Car) Car->Destroy();
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOWSHOT %s"),bPassed ? TEXT("PASS") : TEXT("FAIL"));
    }
};

namespace
{
    FAutoConsoleCommandWithWorld LowShotTest(TEXT("Shadyport.TestLowShot"),TEXT("Check third-person shots over a car, standing and crouched."),
        FConsoleCommandWithWorldDelegate::CreateStatic(&FShadyportLowShotTest::Run));
}
#endif
