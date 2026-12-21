#include "ShadyportWalkthrough.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportStreet.h"
#include "ShadyportBodyMesh.h"
#include "AnimationRuntime.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace ShadyportWalkthrough
{
    void TickLocomotion(AShadyportCharacter& Runner,APlayerController& PC,const AShadyportGameState& GS)
    {
        UWorld* World=Runner.GetWorld();
        const double Now=World->GetTimeSeconds();
        static const bool bPoseTest=FApp::CanEverRender() || FParse::Param(FCommandLine::Get(),TEXT("ShadyportMotionCheck"));
        static int32 Step=0;
        static bool bDone=false;
        static double Changed=Now;
        static FVector Entry;
        static bool bFloor=false, bSawCrouch=false;
        const bool bClientMoves=FParse::Param(FCommandLine::Get(),TEXT("ShadyportClientLocomotion"));
        const auto NetMode=World->GetNetMode();
        const FVector Start(-14200,-11500,3598);
        if (bDone) return;
        const auto Finish=[&](bool bPass)
        {
            bDone=true;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s locomotion step=%d age=%.2f pos=%s speed=%.1f crouch=%d height=%.1f"),
                bPass ? TEXT("PASS") : TEXT("FAIL"),Step,Now-Changed,*Runner.GetActorLocation().ToCompactString(),
                Runner.GetVelocity().Size2D(),Runner.bIsCrouched,
                Runner.GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight());
        };
        const auto Key=[&](FKey K,bool bDown)
        {
            if (PC.IsInputKeyDown(K)!=bDown)
                PC.InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                    K,bDown ? IE_Pressed : IE_Released,bDown ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
        };
        const auto Photo=[](const TCHAR* Name)
        {
            if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportCapture")))
                {
                    FString Folder;
                    if (!FParse::Value(FCommandLine::Get(),TEXT("LocomotionShots="),Folder))
                        Folder=FPaths::ProjectSavedDir();
                    FScreenshotRequest::RequestScreenshot(Folder/Name,false,false);
                }
        };
        const auto Next=[&](){ ++Step; Changed=Now; };
        const auto PlaceBox=[&](FVector Centre,FVector Extent)
        {
            auto* Fixture=World->SpawnActor<AActor>();
            auto* Box=NewObject<UBoxComponent>(Fixture);
            Fixture->SetRootComponent(Box);
            Box->SetBoxExtent(Extent);
            Box->SetCollisionProfileName(TEXT("BlockAll"));
            // The floor exists locally on both peers. A movable base would require a replicated NetGUID.
            Box->SetWorldLocation(Centre);
            Box->SetMobility(EComponentMobility::Static);
            Box->RegisterComponent();
            if (FApp::CanEverRender())
            {
                auto* Surface=NewObject<UStaticMeshComponent>(Fixture);
                Surface->SetupAttachment(Box);
                Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Surface->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
                Surface->SetRelativeScale3D(Extent/50.);
                Surface->RegisterComponent();
            }
            return Box;
        };
        if (NetMode==(bClientMoves ? NM_ListenServer : NM_Client))
        {
            if (NetMode==NM_Client && !bFloor)
            {
                PlaceBox(Start-FVector(0,0,118),FVector(2600,1600,20));
                bFloor=true;
            }
            for (TActorIterator<AShadyportCharacter> It(World);It;++It)
            {
                if (*It==&Runner || It->IsBot()) continue;
                if (bClientMoves && !bFloor && It->GetController())
                {
                    PlaceBox(Start-FVector(0,0,118),FVector(2600,1600,20));
                    bFloor=true;
                    It->StartLife(Start,FRotator::ZeroRotator);
                }
                bSawCrouch|=It->bIsCrouched;
                if (bSawCrouch && !It->bIsCrouched) return Finish(true);
            }
            if (Now-Changed>45.) Finish(false);
            return;
        }
        if (GS.Elapsed()<0 || (NetMode==NM_ListenServer && GS.PlayerArray.Num()<2)) return;

        const double Age=Now-Changed;
        const FVector Position=Runner.GetActorLocation();
        const double Speed=Runner.GetVelocity().Size2D();
        const float Height=Runner.GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
        if (Step && Age>5.) return Finish(false);
        switch (Step)
        {
        case 0:
        {
            if (!bFloor)
            {
                PlaceBox(Start-FVector(0,0,118),FVector(2600,1600,20));
                bFloor=true;
            }
            if (bClientMoves && FVector::DistSquared(Position,Start)>FMath::Square(70.))
            {
                if (Age>25.) Finish(false);
                return;
            }
            if (!bClientMoves)
            {
                Runner.StartLife(Start,FRotator::ZeroRotator);
                if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportFreeHandsTest"))) Runner.bHolstered=true;
                if (NetMode==NM_ListenServer)
                    for (TActorIterator<AShadyportCharacter> It(World);It;++It)
                        if (*It!=&Runner && !It->IsBot() && It->GetController())
                            It->StartLife(Start+FVector(0,450,0),FRotator::ZeroRotator);
            }
            PC.SetControlRotation(FRotator::ZeroRotator);
            return Next();
        }
        case 1:
            if (!Runner.GetCharacterMovement()->IsMovingOnGround() || Age<.25) return;
            Photo(TEXT("Locomotion-01-Standing.png"));
            Key(EKeys::A,true);
            Key(EKeys::LeftShift,true);
            return Next();
        case 2:
            if (Speed<600.) return;
            Entry=Position;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOCOMOTION entry=%d body=%.1f view=%.1f travel=%.1f"),
                Step,Runner.GetActorRotation().Yaw,PC.GetControlRotation().Yaw,Runner.GetVelocity().Rotation().Yaw);
            Key(EKeys::LeftControl,true);
            return Next();
        case 3:
            if (Age<.38) return;
            if (!Runner.bIsCrouched || Speed>ShadyportLocomotion::CrouchSpeed+5.) return Finish(false);
            Key(EKeys::A,false);
            return Next();
        case 4:
            if (Speed>1.) return;
            Entry=Position;
            return Next();
        case 5:
            if (Speed>1. || FVector::Dist2D(Position,Entry)>1.) return Finish(false);
            if (Age<.55) return;
            if (!Runner.bIsCrouched || !FMath::IsNearlyEqual(Height,ShadyportLocomotion::CrouchHalfHeight,.5f)) return Finish(false);
            Key(EKeys::LeftShift,false);
            return Next();
        case 6:
            Key(EKeys::LeftControl,false);
            if (Age>.35)
            {
                if (Runner.bIsCrouched || Height<=90.) return Finish(false);
                if (NetMode!=NM_Standalone || !bPoseTest) return Finish(true);
                Key(EKeys::LeftControl,true);
                Step=16;
                Changed=Now;
                return;
            }
            return;
        case 16:
            if (Speed>1. || FVector::Dist2D(Position,Entry)>1.) return Finish(false);
            if (!Runner.bIsCrouched || Age<.35) return;
            Key(EKeys::S,true);
            return Next();
        case 17:
        case 18:
        {
            // In mesh-relative motion the raised foot must travel with the runner.
            static FVector PreviousFoot[2];
            static int32 Swings=0,Aligned=0;
            static double MinWidth=1000.;
            const FVector Feet[]={Runner.GetMesh()->GetSocketLocation(TEXT("foot_l"))-Position,
                Runner.GetMesh()->GetSocketLocation(TEXT("foot_r"))-Position};
            if (!Runner.bIsCrouched) return Finish(false);
            if (Age>.35 && Speed>200.)
            {
                MinWidth=FMath::Min(MinWidth,FVector::DotProduct(Feet[1]-Feet[0],Runner.GetActorRightVector()));
                for (int I=0;I<2;++I)
                    if (Feet[I].Z>Feet[1-I].Z+4.)
                    {
                        ++Swings;
                        if (FVector::DotProduct(Feet[I]-PreviousFoot[I],Runner.GetVelocity())>0.) ++Aligned;
                    }
            }
            for (int I=0;I<2;++I) PreviousFoot[I]=Feet[I];
            if (Age<1.1) return;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOCOMOTION crouch=%d aligned=%d/%d min_width=%.2f"),Step,Aligned,Swings,MinWidth);
            if (Swings<5 || Aligned<.85*Swings || MinWidth<10.) return Finish(false);
            Swings=Aligned=0;
            MinWidth=1000.;
            Key(Step==17 ? EKeys::S : EKeys::D,false);
            if (Step==17) Key(EKeys::D,true);
            else Key(EKeys::LeftControl,false);
            return Next();
        }
        case 19:
            if (Age<.35 || Runner.bIsCrouched) return;
            Key(EKeys::W,true);
            return Next();
        case 20:
            if (Age<.8) return;
            if (CastChecked<UShadyportBodyMesh>(Runner.GetMesh())->Motion.Clip()!=Gesture11::Run) return Finish(false);
            Key(EKeys::SpaceBar,true);
            return Next();
        case 21:
            if (Age<.25) return;
            Key(EKeys::SpaceBar,false);
            if (!Runner.GetCharacterMovement()->IsFalling() ||
                CastChecked<UShadyportBodyMesh>(Runner.GetMesh())->Motion.Clip()!=Gesture11::RunningJump) return Finish(false);
            Photo(TEXT("Locomotion-18-Jump.png"));
            return Next();
        case 22:
            if (!Runner.GetCharacterMovement()->IsMovingOnGround()) return;
            // GASP keeps the running jump for 1.6 seconds after touchdown.
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOCOMOTION landed clip=%d"),CastChecked<UShadyportBodyMesh>(Runner.GetMesh())->Motion.Clip());
            return Next();
        case 23:
            if (Age<1.65) return;
            if (CastChecked<UShadyportBodyMesh>(Runner.GetMesh())->Motion.Clip()!=Gesture11::Run) return Finish(false);
            Key(EKeys::W,false);
            Key(EKeys::S,true);
            return Next();
        case 24:
            if (Age<.85) return;
            Key(EKeys::S,false);
            // Outside the sights the body turns to its path, so a reversal ends running forwards.
            return Finish(CastChecked<UShadyportBodyMesh>(Runner.GetMesh())->Motion.Clip()==Gesture11::Run);
        }
    }
}
#endif
