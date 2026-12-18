#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"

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
            if (!FMath::IsNearlyEqual(Pose->ShoulderHeight(),bLow ? 139.f : 160.f,.1f)) bPassed=false;
            const double Half=Runner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

            // Returns whether the car took the shot, with the panes under the reticle already broken.
            // Seen: the reticle was on the car. Side: the line from the body to the same aim point meets it,
            // as with a pillar beside an open window. That alone must never cost the shot.
            const auto Shoot=[&](const FRotator& View,float Aim,bool& bSeen,bool& bSide,bool& bFired)
            {
                Car->RepairInPlace();
                Runner->Charge=Runner->Capacity();
                Runner->ServerReady=Runner->EquipUntil=Runner->ReloadUntil=0;
                const FVector Eye=Runner->GetActorLocation()+FVector(0,0,Runner->LowEyeHeight());
                Runner->Eyes->SetRelativeLocation(FVector(0,0,Runner->LowEyeHeight()));
                const FVector Lens=Runner->ShoulderCamera(Eye,View,Aim,1);
                const FVector Way=ShadyportFps::SampleDirection(View,Runner->DesignIndex(),0,0,0);
                FHitResult Sight;
                uint8 Kind=0;
                uint64 Address=0;
                ShadyportContact::Resolve(World,Lens,Lens+Way*20000,FCollisionQueryParams(SCENE_QUERY_STAT(LowShotTest),false,Runner),Sight,Kind,Address);
                for (int32 Pane=0;Pane<8 && Sight.GetActor()==Car && Kind==ShadyportContact::Glass && Car->BreakPane(Address);++Pane)
                {
                    Sight=FHitResult();
                    ShadyportContact::Resolve(World,Lens,Lens+Way*20000,FCollisionQueryParams(SCENE_QUERY_STAT(LowShotTest),false,Runner),Sight,Kind,Address);
                }
                const auto Broken=Car->BrokenPanes;
                bSeen=Sight.GetActor()==Car;
                const FVector Right=FRotationMatrix(View).GetUnitAxis(EAxis::Y);
                const FVector Seen=Sight.bBlockingHit ? FVector(Sight.ImpactPoint) : Lens+Way*20000;
                FHitResult Body;
                ShadyportContact::Resolve(World,Lens+Right*FVector::DotProduct(Eye-Lens,Right),Seen,
                    FCollisionQueryParams(SCENE_QUERY_STAT(LowShotTest),false,Runner),Body,Kind,Address);
                bSide=Body.GetActor()==Car;
                const int32 Before=Runner->Ammo();
                Runner->ResolveAttempt(View,1,Aim,1);
                bFired=Runner->Ammo()<Before;
                return !Car->Pits.IsEmpty() || Car->BrokenPanes!=Broken;
            };

            for (int32 Model=0;Model<=AShadyportCar::LastGarageCar;++Model)
            {
                if (!Car->SelectFleetCar(Model)) { bPassed=false; continue; }
                int32 Clear=0,Beside=0,Stolen=0,On=0,Lost=0,Tucked=0;
                for (const double Gap:{170.,220.,300.})
                for (const float Aim:{0.f,1.f})
                for (const double Yaw:{60.,75.,90.,105.,120.})
                for (double Pitch=-24;Pitch<=30;Pitch+=1)
                {
                    Runner->SetActorLocation(FVector(Garage.X,Garage.Y-Gap,Ground+Half));
                    bool bSeen=false,bSide=false,bFired=false;
                    const bool bHit=Shoot(FRotator(Pitch,Yaw,0),Aim,bSeen,bSide,bFired);
                    if (!bFired) { ++Tucked; continue; }
                    if (bSeen) { ++On; Lost+=!bHit; }
                    else { ++Clear; Beside+=bSide; Stolen+=bHit; }
                }
                const bool bOk=Clear>0 && Beside>0 && On>0 && !Stolen && !Lost;
                bPassed&=bOk;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOWSHOT_MODEL %s low=%d model=%d clear=%d beside=%d stolen=%d on=%d lost=%d tucked=%d"),
                    bOk ? TEXT("PASS") : TEXT("FAIL"),int(bLow),Model,Clear,Beside,Stolen,On,Lost,Tucked);
            }

            // Scenery still covers the body, even with the reticle clear.
            Car->SelectFleetCar(0);
            const FVector Post(Garage.X,Garage.Y-300,Ground);
            Runner->SetActorLocation(Post+FVector(0,0,Half));
            const auto Block=[&](const FVector& Centre,const FVector& Extent)
            {
                auto* Holder=World->SpawnActor<AActor>();
                auto* Box=NewObject<UBoxComponent>(Holder);
                Holder->SetRootComponent(Box);
                Box->InitBoxExtent(Extent);
                Box->SetWorldLocation(Centre);
                Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                Box->SetCollisionResponseToAllChannels(ECR_Ignore);
                Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
                Box->RegisterComponent();
                return Holder;
            };
            const FRotator Down(bLow ? -7 : -12,90,0);
            bool bSeen=false,bSide=false,bFired=false;
            const bool bOpen=Shoot(Down,0,bSeen,bSide,bFired) && bSeen;
            // A corner in front of the body, beside the line of the lens.
            auto* Corner=Block(Post+FVector(0,80,150),FVector(45,5,150));
            const bool bCorner=!Shoot(Down,0,bSeen,bSide,bFired) && bSeen && bFired;
            Corner->Destroy();
            bool bCeiling=true;
            if (bLow)
            {
                // A low wall under the reticle lets the shot over. A slab above the head keeps the path
                // at the eyes, and the same wall then takes it.
                auto* Low=Block(Post+FVector(0,80,54),FVector(45,5,54));
                const bool bOver=Shoot(Down,0,bSeen,bSide,bFired) && bSeen;
                auto* Slab=Block(Post+FVector(0,0,115),FVector(40,40,3));
                bCeiling=bOver && !Shoot(Down,0,bSeen,bSide,bFired) && bSeen && bFired;
                Slab->Destroy();
                Low->Destroy();
            }
            bPassed&=bOpen && bCorner && bCeiling;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOWSHOT_COVER %s low=%d open=%d corner=%d ceiling=%d"),
                bOpen && bCorner && bCeiling ? TEXT("PASS") : TEXT("FAIL"),int(bLow),int(bOpen),int(bCorner),int(bCeiling));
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
