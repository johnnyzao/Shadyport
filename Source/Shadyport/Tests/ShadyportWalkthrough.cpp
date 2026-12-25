#include "ShadyportWalkthrough.h"
#include "ShadyportPoleTest.h"
#include "Components/BoxComponent.h"
#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportStreetPostTest.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"
#include "GameFramework/HUD.h"
#include "ShadyportShipyard.h"
#include "ShadyportConnection.h"
#include "ShadyportRunnerAppearance.h"
#include "ShadyportSettings.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimationAsset.h"
#include "Audio.h"
#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "ShadyportCar.h"
#include "ShadyportImpactRules.h"
#include "ShadyportBlock.h"
#include "ShadyportAdminMenu.h"
#include "ShadyportContact.h"
#include "ShadyportShoulderCover.h"
#include "ShadyportPerspective.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "RHIStats.h"
#include "DynamicRHI.h"

// Only enabled by -ShadyportWalkthrough, one local player per test process.
// Each process checks the state it observes through its own local controller.
struct FShadyportScopeTest
{
    static FVector Lens(const AShadyportCharacter& Runner,const FVector& Eye,float Zoom,float Side)
    {
        return Runner.ShoulderCamera(Eye,FRotator::ZeroRotator,Zoom,Side);
    }
    static FVector Barrel(const AShadyportCharacter& Runner) { return Runner.MuzzlePoint(); }
};

namespace ShadyportWalkthrough
{
    void TickFleetNet(AShadyportCharacter& Runner);

    static void TickShoulder(AShadyportCharacter& Runner,APlayerController& PC,const AShadyportGameState& GS)
    {
        UWorld* World=Runner.GetWorld();
        if (GS.Elapsed()<0) return;
        const double Now=World->GetTimeSeconds();
        const FVector Start(-14200,-11500,3598);
        static int32 Step=0;
        static double Changed=Now;
        static UBoxComponent* Panel=nullptr;
        static AShadyportCar* Car=nullptr;
        static FRotator BeforeExit;
        static float EntrySensitivity=0.f;
        static int32 AmmoBefore=0;
        static FRotator Firing;
        static bool bDone=false;
        if (bDone) return;
        const auto Key=[&](FKey K,bool bDown)
        {
            PC.InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                K,bDown ? IE_Pressed : IE_Released,bDown ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
        };
        const auto Next=[&](){ ++Step; Changed=Now; };
        const auto Finish=[&](bool bPass)
        {
            bDone=true;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s shoulder step=%d age=%.3f"),bPass ? TEXT("PASS") : TEXT("FAIL"),Step,Now-Changed);
        };
        if (Now-Changed>4.) return Finish(false);
        FMinimalViewInfo View;
        Runner.CalcCamera(0,View);
        if (Step==107) EntrySensitivity=Runner.Sensitivity;
        if (EntrySensitivity>0.f && Runner.Sensitivity!=EntrySensitivity)
        {
            UE_LOG(LogTemp,Error,TEXT("Car sensitivity changed from %f to %f"),EntrySensitivity,Runner.Sensitivity);
            return Finish(false);
        }
        static const FName EyeName(TEXT("Eyes"));
        const auto* Eyes=FindObjectFast<UCameraComponent>(&Runner,EyeName);
        if (!Eyes) return Finish(false);
        const FVector Eye=Eyes->GetComponentLocation();
        const double Distance=FVector::Dist(View.Location,Eye);
        // The hip boom is about 205 cm from the eye (2b, 17 Dec 2026). Aiming over the shoulder brings it to about 110 cm.
        constexpr double ThirdNear=180.,AimFar=130.,AimNear=60.;
        const auto AimsOverShoulder=[&](){ return Runner.Aim>.98f && Distance<AimFar && Distance>AimNear && View.FOV<Runner.BaseFov-5.f; };
        // Positive over the right shoulder, negative over the left.
        const double Lateral=FVector::DotProduct(View.Location-Eye,FRotationMatrix(View.Rotation).GetUnitAxis(EAxis::Y));
        const double Age=Now-Changed;
        const auto Report=[&](const TCHAR* State)
        {
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PERSPECTIVE %s elapsed_ms=%.0f offset=%.1f"),State,Age*1000.,Distance);
        };
        // The world point under the reticle must survive aiming in and out.
        static FVector Held;
        const auto Aimed=[&]()
        {
            FHitResult Hit;
            const FVector End=View.Location+View.Rotation.Vector()*4500.;
            return World->LineTraceSingleByChannel(Hit,View.Location,End,ECC_Visibility,
                FCollisionQueryParams(SCENE_QUERY_STAT(PerspectiveHeld),false,&Runner)) ? FVector(Hit.ImpactPoint) : End;
        };
        const auto KeepsPoint=[&](const TCHAR* State)
        {
            const double Drift=FVector::Dist(Aimed(),Held);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PERSPECTIVE %s held_drift=%.2f"),State,Drift);
            return Drift<6.;
        };
        // Third person holds the weapon in the hand under the lens: right shoulder right hand, left shoulder left hand,
        // with the barrel still along the view.
        const auto Holds=[&](const TCHAR* State,bool bLeft)
        {
            static const FName ModelName(TEXT("ShipyardRemote"));
            const auto* Model=FindObjectFast<UStaticMeshComponent>(&Runner,ModelName);
            if (!Model) return false;
            const FVector Right=FRotationMatrix(View.Rotation).GetUnitAxis(EAxis::Y);
            const FVector At=Model->GetComponentLocation();
            const double Side=FVector::DotProduct(At-Eye,Right);
            const double Facing=FVector::DotProduct(Model->GetForwardVector().GetSafeNormal2D(),View.Rotation.Vector().GetSafeNormal2D());
            const double ToLeft=FVector::Dist(At,Runner.GetMesh()->GetSocketLocation(TEXT("hand_l")));
            const double ToRight=FVector::Dist(At,Runner.GetMesh()->GetSocketLocation(TEXT("hand_r")));
            const double FromLens=FVector::DotProduct(At-View.Location,Right);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PERSPECTIVE %s hold_side=%.1f facing=%.3f to_left=%.1f to_right=%.1f from_lens=%.1f"),
                State,Side,Facing,ToLeft,ToRight,FromLens);
            return (bLeft ? Side<-5. && ToLeft<ToRight : Side>5. && ToRight<ToLeft) && Facing>.9;
        };
        const auto PlaceBox=[&](FVector Centre,FVector Extent)
        {
            auto* Fixture=World->SpawnActor<AActor>();
            auto* Box=NewObject<UBoxComponent>(Fixture);
            Fixture->SetRootComponent(Box);
            Box->SetBoxExtent(Extent);
            Box->SetCollisionProfileName(TEXT("BlockAll"));
            Box->RegisterComponent();
            Box->SetWorldLocation(Centre);
            return Box;
        };
        static int32 BootModel=AShadyportCar::FirstGarageCar;
        static TWeakObjectPtr<ACameraActor> RearLens;
        const bool AllBoots=FParse::Param(FCommandLine::Get(),TEXT("FleetBootCheck"));
        static double StandingZ=0.;
        if (FParse::Param(FCommandLine::Get(),TEXT("ShoulderRoom")))
        {
            // Back up to the inside of the terrace entrance, looking at the kitchen.
            if (Step==0)
            {
                const FRotator Facing(0,-90,0);
                Runner.StartLife(FShadyportBlock::Origin+FVector(-10050,-930,100),Facing);
                PC.SetControlRotation(Facing);
                return Next();
            }
            PC.SetControlRotation(FRotator(0,-90,0));
            if (Age<.8) return;
            if (Step==5) return Finish(true);
            const double Behind=FVector::DotProduct(Eye-View.Location,View.Rotation.Vector());
            static int32 CapturedStep=0;
            if (CapturedStep!=Step)
            {
                CapturedStep=Step;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PERSPECTIVE room step=%d depth=%.1f lateral=%.1f aim=%.2f eye=%s yaw=%.1f"),Step,Behind,Lateral,Runner.Aim,*Eye.ToString(),View.Rotation.Yaw);
                if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportCapture")))
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Room%d.png"),Step),true,false);
                return;
            }
            if (Age<1.) return;
            if (Runner.GetMesh()->bOwnerNoSee || Behind<10. || (Step>=3 && Behind>65.) ||
                (Step==4 && Runner.Aim<.95f)) return Finish(false);
            if (Step<3)
                Runner.SetActorLocation(FShadyportBlock::Origin+FVector(-10050,Step==1 ? -790. : -720.,100));
            else if (Step==3) Key(EKeys::RightMouseButton,true);
            else Key(EKeys::RightMouseButton,false);
            return Next();
        }
        switch (Step)
        {
        case 0:
        {
            ShadyportKeys::Set(EShadyportAction::Flight,EKeys::L); // Exercise the shoulder key independently in the admin TestZone.
            // A clear runway above the map makes the centre-ray and wall
            // checks independent of parked cars and changing city geometry.
            PlaceBox(Start-FVector(0,0,118),FVector(30000,900,20));
            Runner.StartLife(Start,FRotator::ZeroRotator);
            PC.SetControlRotation(FRotator::ZeroRotator);
            if (AllBoots || FParse::Param(FCommandLine::Get(),TEXT("ShadyportCarCamera")) ||
                FParse::Param(FCommandLine::Get(),TEXT("ShadyportLookBack")))
            {
                Step=107;
                Changed=Now;
                return;
            }
            Panel=PlaceBox(Start+FVector(1000,0,45),FVector(10,110,130));
            return Next();
        }
        case 1:
            if (Age<.20) return;
            if (Distance<ThirdNear || Runner.GetMesh()->bOwnerNoSee) return Finish(false);
            for (float Side : {-1.f,1.f})
            for (float Zoom : {0.f,1.f})
            {
                const FVector Lens=FShadyportScopeTest::Lens(Runner,Eye,Zoom,Side);
                auto* RearWall=PlaceBox(Eye-FVector(65,0,0),FVector(10,150,150));
                for (double Back : {65.,85.,105.,125.,145.,165.,185.,205.,225.})
                {
                    RearWall->SetWorldLocation(Eye-FVector(Back,0,0));
                    const FVector Tight=FShadyportScopeTest::Lens(Runner,Eye,Zoom,Side);
                    const double Depth=Eye.X-Tight.X;
                    if (Depth<40. || Depth>Back-21. || FMath::Abs(Tight.Y-Lens.Y)>.5 || FMath::Abs(Tight.Z-Lens.Z)>.5)
                        return Finish(false);
                }
                RearWall->GetOwner()->Destroy();
                // Rotate past a close rear wall into a side wall. A blocked
                // shoulder must not put the lens or centre ray inside the head.
                auto* Corner=PlaceBox(Eye-FVector(50,0,0),FVector(10,300,300));
                FVector Previous=FVector::ZeroVector;
                for (int32 Angle=0; Angle<=180; ++Angle)
                {
                    const FRotator Look(0.,Side*Angle*.5,0.);
                    FRotator Rotation;
                    const FVector Camera=ShadyportPerspective::Place(*World,&Runner,Eye,Look,Zoom,Rotation,0.f,Side);
                    const FVector Local=Look.UnrotateVector(Camera-Eye);
                    const double StepSize=Angle ? FVector::Dist(Camera,Previous) : 0.;
                    if (!Rotation.Equals(Look) || Local.Y*Side<-.1 || Camera.X<Eye.X-26.1 ||
                        (Local.X>-55. && FVector2D(Local.Y,Local.Z).Size()<20.) || StepSize>5.)
                    {
                        UE_LOG(LogTemp,Error,TEXT("SHADYPORT_PERSPECTIVE wall side=%.0f zoom=%.0f yaw=%.1f local=%s step=%.2f"),
                            Side,Zoom,Look.Yaw,*Local.ToString(),StepSize);
                        return Finish(false);
                    }
                    Previous=Camera;
                }
                // Strafe by millimetres as the shoulder ray grazes a wall.
                // The old outer/inner choice amplified this into a visible jump.
                double PeakTravel=0.;
                for (double Angle : {85.,87.,89.,90.})
                {
                    const FRotator Look(0.,Side*Angle,0.);
                    FRotator Rotation;
                    for (int32 Sample=0; Sample<=192; ++Sample)
                    {
                        const double Gap=70.+.25*(96-FMath::Abs(Sample-96));
                        const FVector MovingEye=Eye+FVector(Gap-40.,0.,0.);
                        const FVector Camera=ShadyportPerspective::Place(*World,&Runner,MovingEye,Look,Zoom,Rotation,0.f,Side);
                        if (Sample)
                        {
                            PeakTravel=FMath::Max(PeakTravel,FVector::Dist(Camera,Previous));
                            if (FVector::Dist(Camera,Previous)>1.5)
                                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PERSPECTIVE jump angle=%.1f gap=%.2f before=%s after=%s"),
                                    Angle,Gap,*(Previous-Eye).ToString(),*(Camera-Eye).ToString());
                        }
                        if (!Rotation.Equals(Look) || Camera.X<Eye.X-26.1) return Finish(false);
                        Previous=Camera;
                    }
                }
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PERSPECTIVE grazing side=%.0f zoom=%.0f peak_cm=%.3f"),Side,Zoom,PeakTravel);
                if (PeakTravel>1.5) return Finish(false);
                Corner->GetOwner()->Destroy();
                // Strafe past either end of a finite rear wall and immediately
                // reverse, including the point where the diagonal first clears.
                for (double Exit : {-1.,1.})
                {
                    auto* EndWall=PlaceBox(Eye-FVector(50.,Exit*200.,0.),FVector(10.,200.,150.));
                    double Peak=0.;
                    for (int32 Sample=0; Sample<=520; ++Sample)
                    {
                        const double Along=170.-FMath::Abs(Sample-260);
                        const FVector MovingEye=Eye+FVector(0.,Exit*Along,0.);
                        const FVector Camera=FShadyportScopeTest::Lens(Runner,MovingEye,Zoom,Side);
                        const FVector Relative=Camera-MovingEye;
                        if (Sample) Peak=FMath::Max(Peak,FVector::Dist(Relative,Previous));
                        if (Peak>5. || FMath::Abs(Relative.Y-(Lens.Y-Eye.Y))>.5 ||
                            FMath::Abs(Relative.Z-(Lens.Z-Eye.Z))>.5 ||
                            (Sample==260 && !Relative.Equals(Lens-Eye,.1)) ||
                            ((Sample==0 || Sample==520) && -Relative.X>26.))
                        {
                            UE_LOG(LogTemp,Error,TEXT("SHADYPORT_PERSPECTIVE end side=%.0f zoom=%.0f exit=%.0f along=%.1f peak=%.2f offset=%s"),
                                Side,Zoom,Exit,Along,Peak,*Relative.ToString());
                            return Finish(false);
                        }
                        Previous=Relative;
                    }
                    EndWall->GetOwner()->Destroy();
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PERSPECTIVE end side=%.0f zoom=%.0f exit=%.0f peak=%.2f"),Side,Zoom,Exit,Peak);
                }
                // Offset jamb behind the player, clear of the diagonal eye-to-lens path.
                auto* Jamb=PlaceBox(FVector(Eye.X-25.,Lens.Y,Lens.Z),FVector(4,8,90));
                const FVector Inside=FShadyportScopeTest::Lens(Runner,Eye,Zoom,Side);
                const bool Clear=!World->LineTraceTestByChannel(Inside, FVector(Eye.X,Inside.Y,Inside.Z),
                    ECC_Camera,FCollisionQueryParams(SCENE_QUERY_STAT(ShoulderJamb),false,&Runner));
                Jamb->GetOwner()->Destroy();
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PERSPECTIVE jamb side=%.0f zoom=%.0f clear=%d"),Side,Zoom,Clear);
                if (!Clear || (Inside.Y-Eye.Y)*Side<=0. || Inside.Equals(Lens) || !FShadyportScopeTest::Lens(Runner,Eye,Zoom,Side).Equals(Lens)) return Finish(false);
                if (Zoom==0.f)
                {
                    // The middle beam of the TestZone terrace flat is 17 cm below the 300 cm ceiling.
                    const FVector RoomEye=FShadyportBlock::Origin+FVector(-10200.-62.*Side,-1100.,160.);
                    const FRotator Down(-35.,-90.,0.);
                    FRotator Rotation;
                    const FVector RoomLens=ShadyportPerspective::Place(*World,&Runner,RoomEye,Down,0.f,Rotation,0.f,Side,false);
                    const double Gap=FShadyportBlock::Origin.Z+283.-RoomLens.Z;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PERSPECTIVE terrace side=%.0f gap=%.1f"),Side,Gap);
                    if (Gap<12. || !Rotation.Equals(Down) || (RoomLens.X-RoomEye.X)*Side<30.) return Finish(false);
                }
                const FVector Target=Lens+FVector(1100,0,0);
                FCollisionQueryParams Query(SCENE_QUERY_STAT(ShoulderEdge),false,&Runner);
                Query.AddIgnoredActor(Panel->GetOwner());
                auto* Edge=PlaceBox(Eye+FVector(65,-45*Side,0),FVector(5,52,110));
                FHitResult Centre;
                const bool Reproduced=World->LineTraceSingleByChannel(Centre,Eye,Target,ECC_Visibility,Query)
                    && Centre.GetComponent()==Edge && !World->LineTraceTestByChannel(Lens,Target,ECC_Visibility,Query);
                const FVector From=ShadyportShoulderCover::Gun(Eye,Lens,FVector::RightVector);
                const bool Open=Reproduced && ShadyportShoulderCover::Lane(*World,Eye,From,Target,Centre,Query);
                Edge->SetWorldLocation(Eye+FVector(65,-4*Side,0));
                const bool Closed=World->LineTraceSingleByChannel(Centre,Eye,Target,ECC_Visibility,Query)
                    && Centre.GetComponent()==Edge && !ShadyportShoulderCover::Lane(*World,Eye,From,Target,Centre,Query);
                Edge->GetOwner()->Destroy();
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_EDGE side=%.0f zoom=%.0f baseline=%d open=%d closed=%d"),Side,Zoom,Reproduced,Open,Closed);
                if (!Open || !Closed) return Finish(false);
            }
            StandingZ=View.Location.Z;
            Runner.Crouch();
            Step=201;
            Changed=Now;
            return;
        case 201:
            if (!Runner.bIsCrouched || Age<.5) return;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PERSPECTIVE crouch_delta_cm=%.3f"),View.Location.Z-StandingZ);
            if (FMath::Abs(View.Location.Z-StandingZ+21.)>1.) return Finish(false);
            Runner.UnCrouch();
            return Next();
        case 202:
            if (Runner.bIsCrouched || Age<.5) return;
            if (FMath::Abs(View.Location.Z-StandingZ)>1.) return Finish(false);
            Step=2;
            Changed=Now;
            // A collision surface just behind the eye pulls the lens in instead of crossing it.
            Panel->SetWorldLocation(Eye-FVector(65,0,0));
            return;
        case 2:
            if (Age<.3) return;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PERSPECTIVE wall offset=%.1f"),Distance);
            if (Runner.GetMesh()->bOwnerNoSee || Eye.X-View.Location.X<40. || Eye.X-View.Location.X>45.) return Finish(false);
            Step=4;
            Changed=Now;
            [[fallthrough]];
        case 4:
            Report(TEXT("wall"));
            Panel->SetWorldLocation(Eye+FVector(250,0,0));
            // Hip fire preserves the camera apart from the weapon recoil.
            Firing=PC.GetControlRotation();
            AmmoBefore=Runner.Ammo();
            Key(EKeys::LeftMouseButton,true);
            return Next();
        case 5:
        {
            // This short automatic burst has no recovery while held.
            auto Expected=Firing;
            ShadyportFps::FVerticalRecoil Recoil;
            const int32 Design=Runner.DesignIndex();
            const double Interval=ShadyportFps::Patterns[Design].Interval;
            for (int32 Shot=0;Shot<AmmoBefore-Runner.Ammo();++Shot)
                Expected.Pitch+=Recoil.Fire(Shot*Interval,Design,false,false,Expected.Pitch,Interval);
            if (!View.Rotation.Equals(Expected,.01) || !PC.GetControlRotation().Equals(Expected,.01)) return Finish(false);
        }
            if (Age<.25) return;
            // Aim and release with a wall just ahead: releasing must not swing the view onto it.
            Panel->SetWorldLocation(Eye+FVector(120,0,0));
            if (Runner.Ammo()>=AmmoBefore || Distance<ThirdNear || Runner.Aim>.01f ||
                !FMath::IsNearlyEqual(View.FOV,Runner.BaseFov,.3f)) return Finish(false);
            Report(TEXT("fire-third-no-zoom"));
            Key(EKeys::LeftMouseButton,false);
            Key(EKeys::RightMouseButton,true);
            return Next();
        case 6:
            if (Age<.35) return;
            if (!AimsOverShoulder()) return Finish(false);
            Report(TEXT("aim-held-shoulder"));
            Firing=PC.GetControlRotation();
            Key(EKeys::RightMouseButton,false);
            return Next();
        case 7:
        {
            if (Age<.4) return;
            if (Distance<ThirdNear || Runner.Aim>.01f || !FMath::IsNearlyEqual(View.FOV,Runner.BaseFov,.3f)) return Finish(false);
            const double Swing=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(
                FVector::DotProduct(Firing.Vector(),PC.GetControlRotation().Vector()),-1.,1.)));
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PERSPECTIVE near-wall-release swing_deg=%.2f"),Swing);
            if (Swing>4.) return Finish(false);
            Report(TEXT("aim-release-third"));
            // A wall along the right shoulder must not flip the lens to the left automatically.
            Panel->SetBoxExtent(FVector(200,10,130));
            Panel->SetWorldLocation(Eye+FVector(-100,60,0));
            Step=100;
            Changed=Now;
            return;
        }
        case 100:
            if (Age<.6) return;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PERSPECTIVE shoulder-wall lateral=%.1f"),Lateral);
            if (Lateral<-1. || !Holds(TEXT("hold-right-wall"),false)) return Finish(false);
            Report(TEXT("shoulder-stays-right"));
            Panel->DestroyComponent();
            Step=101;
            Changed=Now;
            return;
        case 101:
            if (Age<.4) return;
            if (Lateral<40 || !Holds(TEXT("hold-right"),false)) return Finish(false);
            Report(TEXT("shoulder-clear-right"));
            Key(EKeys::N,true);
            Step=102;
            Changed=Now;
            return;
        case 102:
            Key(EKeys::N,false);
            if (Age<.4) return;
            if (Lateral>-40 || !Holds(TEXT("hold-left"),true)) return Finish(false);
            Report(TEXT("shoulder-key-left"));
            // From the left shoulder: aim in and back out, keeping the point under the reticle.
            // A panel ahead gives the reticle a real point, as in the right-shoulder checks.
            Panel=PlaceBox(Eye+View.Rotation.Vector()*1000,FVector(10,300,250));
            Step=106;
            Changed=Now;
            return;
        case 106:
            if (Age<.1) return;
            Held=Aimed();
            Key(EKeys::RightMouseButton,true);
            Step=104;
            Changed=Now;
            return;
        case 104:
            if (Age<.35) return;
            if (!AimsOverShoulder() || Lateral>-30 || !KeepsPoint(TEXT("left-aim-keeps-point"))) return Finish(false);
            Report(TEXT("left-aim-shoulder"));
            Key(EKeys::RightMouseButton,false);
            Step=105;
            Changed=Now;
            return;
        case 105:
            if (Age<.4) return;
            if (Lateral>-40 || !KeepsPoint(TEXT("left-third-keeps-point"))) return Finish(false);
            Report(TEXT("left-aim-release"));
            Panel->DestroyComponent();
            Key(EKeys::N,true);
            Step=103;
            Changed=Now;
            return;
        case 103:
            Key(EKeys::N,false);
            if (Age<.4) return;
            if (Lateral<40 || !Holds(TEXT("hold-right-again"),false)) return Finish(false);
            Report(TEXT("shoulder-key-right"));
            [[fallthrough]];
        case 107:
            if (Age<.4) return;
            // Start the moving camera check on the clear TestZone road at driving height.
            if (int32 RoadModel=0; !AllBoots && !FParse::Param(FCommandLine::Get(),TEXT("ShadyportLookBack")) &&
                !FParse::Value(FCommandLine::Get(),TEXT("CameraModel="),RoadModel))
            {
                const FVector Road=FShadyportBlock::Origin+FVector(-6000,8175,0);
                Runner.SetActorLocation(Road+FVector(0,-220,105),false,nullptr,ETeleportType::TeleportPhysics);
            }
            Car=World->SpawnActor<AShadyportCar>(Runner.GetActorLocation()+FVector(0,220,-32),FRotator::ZeroRotator);
            if (!Car) return Finish(false);
            Car->bEast=Runner.East();
            if (AllBoots)
            {
                if (!Car->SelectFleetCar(BootModel)) return Finish(false);
                Car->Driver=&Runner;
                Runner.Ride=Car;
                Runner.RideSeat=0;
                if (!RearLens.IsValid()) RearLens=World->SpawnActor<ACameraActor>();
                if (!RearLens.IsValid()) return Finish(false);
                RearLens->GetCameraComponent()->bConstrainAspectRatio=false;
                RearLens->GetCameraComponent()->SetFieldOfView(54);
                PC.SetViewTarget(RearLens.Get());
                if (auto* HUD=PC.GetHUD()) HUD->bShowHUD=false;
                Step=310;
                Changed=Now;
                return;
            }
            if (int32 CameraModel=0; FParse::Value(FCommandLine::Get(),TEXT("CameraModel="),CameraModel))
            {
                // Spawn at the same pivot height as a Bay garage delivery.
                Car->SetActorLocation(Start+FVector(0,220,73-98));
                if (!Car->SelectFleetCar(CameraModel)) return Finish(false);
            }
            if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportLookBack")))
            {
                Car->Driver=&Runner;
                Runner.Ride=Car;
                Runner.RideSeat=0;
                Step=300;
                Changed=Now;
                return;
            }
            if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportCarCamera")))
            {
                // Isolate the orbit from on-foot aim and the equipped weapon.
                Car->Driver=&Runner;
                Runner.Ride=Car;
                Runner.RideSeat=0;
                Step=9;
                Changed=Now;
                return;
            }
            Key(EKeys::RightMouseButton,true);
            Step=8;
            Changed=Now;
            return;
        case 310:
        case 311:
        case 312:
        case 313:
        case 314:
        {
            if (Runner.Ride!=Car || !RearLens.IsValid()) return Finish(false);
            const bool Impact=FParse::Param(FCommandLine::Get(),TEXT("FleetImpactCheck"));
            if (Impact) Car->Crumple=Step==310 ? 0u : Step==311 ? 45u : Step==312 ? 100u : 0u;
            const FVector Aim=Impact ? Car->GetActorLocation()+Car->GetActorForwardVector()*155+FVector(0,0,20) : Car->Boot()+FVector(0,0,BootModel==AShadyportCar::IronhornVariant ? 50 : BootModel==AShadyportCar::ProxityVariant ? 18 : -10);
            const double Scale=BootModel==AShadyportCar::IronhornVariant ? 1.48 : BootModel==AShadyportCar::ProxityVariant ? 1.45 : 1.;
            const FVector EyeRear=Aim+(Impact ? Car->GetActorRotation().RotateVector(FVector(300,135,BootModel==AShadyportCar::IronhornVariant ? 270 : 185)) : FVector(-356,144,82)*Scale);
            RearLens->SetActorLocationAndRotation(EyeRear,(Aim-EyeRear).Rotation());
            if (PC.GetViewTarget()!=RearLens.Get()) PC.SetViewTarget(RearLens.Get());
            if (Age<(Step==310 ? .65 : Step==311 ? .47 : Step==312 ? .82 : Step==313 ? .22 : .88)) return;
            if (Step<=312 || (Impact && Step==313))
            {
                const FString File=FString::Printf(TEXT("%s%d-%d.png"),Impact ? TEXT("front") : TEXT("rear"),BootModel,Step-310);
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectDir()/(Impact ? TEXT("output/impact-motor") : TEXT("output/fleet-boots"))/File,false,false);
            }
            if (Step==310 || Step==312)
            {
                if (Step==312 && (!Car->bOpen || Car->OpenAngle<67.99f)) return Finish(false);
                Key(ShadyportKeys::Get(EShadyportAction::Use),true);
                return Next();
            }
            if (Step==311 || Step==313)
            {
                Key(ShadyportKeys::Get(EShadyportAction::Use),false);
                if (Car->bOpen!=(Step==311)) return Finish(false);
                return Next();
            }
            if (Car->bOpen || Car->OpenAngle>.01f) return Finish(false);
            UE_LOG(LogTemp,Display,TEXT("FLEET_BOOT PASS %s"),Car->FleetName());
            do ++BootModel; while (BootModel<=AShadyportCar::LastGarageCar && !AShadyportCar::IsFourWheeled(BootModel));
            if (BootModel>AShadyportCar::LastGarageCar) return Finish(true);
            Runner.Ride=nullptr;
            Car->Driver=nullptr;
            Car->Destroy();
            Step=107;
            Changed=Now;
            return;
        }
        case 300:
            // Seating resets the orbit on the next character tick.
            if (Age<.25) return;
            Runner.CarLook={67,5,true};
            return Next();
        case 301:
        case 302:
        case 303:
            if (Age<.2) return;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOOKBACK step=%d yaw=%.1f car=%.1f"),Step,View.Rotation.Yaw,Car->GetActorRotation().Yaw);
            if (Runner.Ride!=Car) return Finish(false);
            if (Step==302)
            {
                if (FVector::DotProduct(View.Rotation.Vector(),Car->GetActorForwardVector())>-.9) return Finish(false);
            }
            else if (!View.Rotation.Equals(FRotator(-8,67,0),.1)) return Finish(false);
            if (Step==303)
            {
                Key(ShadyportKeys::Get(EShadyportAction::Use),true);
                return Next();
            }
            Key(ShadyportKeys::Get(EShadyportAction::LookBack),Step==301);
            return Next();
        case 304:
        case 305:
        case 306:
            if (Age<.2) return;
            Key(ShadyportKeys::Get(EShadyportAction::Use),Step==305);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TRUNK step=%d open=%d"),Step,int(Car->bOpen));
            if (Step==304 && !Car->bOpen) return Finish(false);
            if (Step==306) return Finish(!Car->bOpen);
            return Next();
        case 8:
        {
            if (Distance>ThirdNear || Distance<1) return;
            // Entry now requires the car body under the reticle, even with a separate car key.
            bool Boot=false;
            if (AShadyportCar::UnderCrosshair(Runner,Boot)!=Car || Boot)
            {
                PC.SetControlRotation((Car->GetActorLocation()-View.Location).Rotation());
                return;
            }
            Key(EKeys::F,true);
            return Next();
        }
        case 9:
            Key(EKeys::F,false);
            if (Runner.Ride!=Car || Car->Driver!=&Runner || Distance<400) return Finish(false);
            {
                static FRotator Initial, HeldCamera;
                static bool Sent=false, Moved=false;
                if (!Sent)
                {
                    Initial=View.Rotation;
                    Sent=true;
                    for (const FKey& Axis : {EKeys::MouseX,EKeys::MouseY})
                        PC.InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,
                            FInputDeviceId::CreateFromInternalId(0),Axis,Axis==EKeys::MouseX ? 9000.f : 80.f,World->GetDeltaSeconds(),1,FPlatformTime::Cycles64()));
                    return;
                }
                if (!Moved)
                {
                    if (FMath::Abs(FRotator::NormalizeAxis(View.Rotation.Yaw-Initial.Yaw))<.1 ||
                        FMath::Abs(View.Rotation.Pitch-Initial.Pitch)<.1) return;
                    HeldCamera=View.Rotation;
                    Moved=true;
                    Report(TEXT("driver_mouse"));
                }
                if (!View.Rotation.Equals(HeldCamera,.01)) return Finish(false);
                if (Age<1.65) return;
                Report(TEXT("driver_parked_holds"));
            }
            Report(TEXT("driver"));
            BeforeExit=View.Rotation;
            Key(EKeys::RightMouseButton,false);
            Key(EKeys::W,true);
            return Next();
        case 10:
            if (!View.Rotation.Equals(BeforeExit,.01)) return Finish(false);
            if (Age<2.2 || Car->Speed<450.) return;
            Report(TEXT("driver_moving_holds"));
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PERSPECTIVE held=%s speed=%.1f sensitivity=%f"),*View.Rotation.ToString(),Car->Speed,Runner.Sensitivity);
            PC.InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,
                FInputDeviceId::CreateFromInternalId(0),EKeys::MouseX,700.f,World->GetDeltaSeconds(),1,FPlatformTime::Cycles64()));
            Step=110;
            Changed=Now;
            return;
        case 110:
            if (Age<.2) return;
            if (View.Rotation.Equals(BeforeExit,5.)) return Finish(false);
            BeforeExit=View.Rotation;
            Step=111;
            Changed=Now;
            return;
        case 111:
            if (!View.Rotation.Equals(BeforeExit,.01)) return Finish(false);
            if (Age<.8) return;
            Report(TEXT("driver_mouse_wins"));
            Key(EKeys::W,false);
            Car->Speed=600.f; // Below 30 km/h leaving is free.
            Step=10;
            Changed=Now;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PERSPECTIVE exit_view=%s car_yaw=%.1f"),*BeforeExit.ToString(),Car->GetActorRotation().Yaw);
            if (FMath::Abs(FRotator::NormalizeAxis(BeforeExit.Yaw-Car->GetActorRotation().Yaw))<5.) return Finish(false);
            Key(EKeys::F,true);
            return Next();
        case 11:
            // Leaving a car takes a held key (CarHoldSeconds); keep the view the rider had on the last riding frame.
            if (Runner.Ride && Age<AShadyportCharacter::CarHoldSeconds+.4) { BeforeExit=View.Rotation; return; }
            Key(EKeys::F,false);
            Key(EKeys::W,false);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PERSPECTIVE moving-exit ride=%d offset=%.1f view=%s yaw=%.2f"),
                Runner.Ride!=nullptr,Distance,*View.Rotation.ToString(),Runner.GetActorRotation().Yaw);
            if (Runner.Ride || Distance<ThirdNear-50) return Finish(false);
            if (!View.Rotation.Equals(BeforeExit,.1) ||
                FMath::Abs(FRotator::NormalizeAxis(Runner.GetActorRotation().Yaw-BeforeExit.Yaw))>.1) return Finish(false);
            Report(TEXT("moving-exit-third"));
            return Next();
        case 12:
            if (Age<.2) return;
            Car->Speed=0;
            // Passenger checks require a vehicle with a passenger seat.
            if (Car->IsMotorcycle() && !Car->SelectFleetCar(AShadyportCar::DefaultCar)) return Finish(false);
            Car->SetActorLocation(Runner.GetActorLocation()+FVector(0,220,-32),false,nullptr,ETeleportType::TeleportPhysics);
            {
                FActorSpawnParameters Params;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                auto* Driver=World->SpawnActor<AShadyportCharacter>(
                    Car->GetActorLocation(),Car->GetActorRotation(),Params);
                if (!Driver) return Finish(false);
                Driver->Ride=Car;
                Car->Driver=Driver;
            }
            Key(EKeys::F,true);
            return Next();
        case 13:
            Key(EKeys::F,false);
            if (Runner.Ride!=Car || Car->Driver==&Runner || Distance<400) return Finish(false);
            PC.InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,
                FInputDeviceId::CreateFromInternalId(0),EKeys::MouseX,-700.f,World->GetDeltaSeconds(),1,FPlatformTime::Cycles64()));
            Report(TEXT("passenger"));
            return Next();
        case 14:
            BeforeExit=View.Rotation;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PERSPECTIVE exit_view=%s car_yaw=%.1f"),*BeforeExit.ToString(),Car->GetActorRotation().Yaw);
            Key(EKeys::F,true);
            return Next();
        case 15:
            // Leaving a car takes a held key (CarHoldSeconds); keep the view the rider had on the last riding frame.
            if (Runner.Ride && Age<AShadyportCharacter::CarHoldSeconds+.4) { BeforeExit=View.Rotation; return; }
            Key(EKeys::F,false);
            if (Runner.Ride || Distance<ThirdNear-50) return Finish(false);
            if (!View.Rotation.Equals(BeforeExit,.1)) return Finish(false);
            Report(TEXT("passenger-exit-third"));
            Runner.PerspectiveOptions.bAimToggle=true;
            return Next();
        case 16:
            if (Age<.3) return;
            Key(EKeys::RightMouseButton,true);
            return Next();
        case 17:
            if (Age<.35) return;
            if (!AimsOverShoulder()) return Finish(false);
            Key(EKeys::RightMouseButton,false);
            return Next();
        case 18:
            if (Age<.25) return;
            if (!AimsOverShoulder()) return Finish(false);
            Report(TEXT("toggle-keeps-aim"));
            Key(EKeys::RightMouseButton,true);
            return Next();
        case 19:
            Key(EKeys::RightMouseButton,false);
            if (Age<.4) return;
            if (Distance<ThirdNear || Runner.Aim>.01f || !FMath::IsNearlyEqual(View.FOV,Runner.BaseFov,.3f)) return Finish(false);
            Report(TEXT("toggle-second-press-third"));
            return Finish(true);
        }
    }

    void TickBalcony(AShadyportCharacter& Runner);
    void BuildBalconyPlatform(UWorld& World);

    static const FVector TestZoneRoad=FShadyportBlock::Origin+FVector(0,8175,0);
    static AShadyportCar* PutTestCar(UWorld& World,const FVector& Location)
    {
        auto* Car=World.SpawnActor<AShadyportCar>(Location,FRotator::ZeroRotator);
        if (Car)
        {
            Car->SetGarageHome(Location);
            Car->Park();
        }
        return Car;
    }

    static bool EquipTestZoneWeapon(AShadyportCharacter& Runner,int32 Design)
    {
        auto* Controller=Cast<AShadyportPlayerController>(Runner.GetController());
        if (!Controller || !Controller->EquipTestZoneItem(Runner,Design)) return false;
        if (!Runner.Reserve()) Controller->GrantFieldAmmo(ShadyportFieldGrid::AmmoOf(Design)-ShadyportFieldGrid::AmmoBase);
        return true;
    }

    // Study only: photographs the live third-person framing next to candidate shoulder rigs, firing from the hip
    // and while aiming with the right button. The game camera itself is never changed.
    static void TickCameraStudy(AShadyportCharacter& Runner,APlayerController& PC,const AShadyportGameState& GS)
    {
        struct FRig { const TCHAR* Name; FVector Hip, Aimed; float HipFov, AimFov; };
        // Back, side and height of the lens in cm, from the eye with the shoulder height already applied.
        static const FRig Rigs[]={
            {TEXT("0-Current"),{195,62,12},{90,64,4},0,0},
            {TEXT("1-Near"),{165,62,10},{85,52,4},92,82},
            {TEXT("2-Square"),{195,62,12},{90,56,4},92,86},
            {TEXT("3-Side"),{195,74,12},{95,70,4},92,86},
            {TEXT("4-Street"),{210,66,18},{110,60,8},94,88},
            {TEXT("5-High"),{200,64,26},{100,58,14},92,86},
        };
        constexpr int32 RigCount=UE_ARRAY_COUNT(Rigs);
        UWorld* World=Runner.GetWorld();
        static int32 Step=-1;
        static double Changed=0;
        static bool bDone=false;
        static TWeakObjectPtr<ACameraActor> Lens;
        if (bDone || GS.Elapsed()<500) return;
        const double Now=World->GetTimeSeconds();
        const auto Key=[&](FKey K,bool bDown)
        {
            if (PC.IsInputKeyDown(K)==bDown) return;
            PC.InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                K,bDown ? IE_Pressed : IE_Released,bDown ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
        };
        const auto Finish=[&](bool bPass)
        {
            bDone=true;
            Key(EKeys::LeftMouseButton,false);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s camera_study step=%d"),bPass ? TEXT("PASS") : TEXT("FAIL"),Step);
        };
        if (Step<0)
        {
            // Let the arrival banner clear before the first photo.
            if (Now<9. || !EquipTestZoneWeapon(Runner,0)) return;
            const FRotator Ahead(0,Runner.GetActorRotation().Yaw,0);
            PutTestCar(*World,Runner.GetActorLocation()+Ahead.Vector()*1400+Ahead.RotateVector(FVector(0,-150,-60)));
            PC.SetControlRotation(FRotator(-2,Ahead.Yaw,0));
            Lens=World->SpawnActor<ACameraActor>();
            if (!Lens.IsValid()) return Finish(false);
            Lens->GetCameraComponent()->bConstrainAspectRatio=false;
            PC.SetViewTarget(Lens.Get());
            Step=0;
            Changed=Now;
            return;
        }
        if (Now-Changed>12.) return Finish(false);
        if (Step==2*RigCount) return Finish(true);
        const bool bAim=Step>=RigCount;
        const FRig& Rig=Rigs[Step%RigCount];
        Key(EKeys::RightMouseButton,bAim);

        // Follow the live lens: the rig only swaps the boom and the lens angle.
        FMinimalViewInfo View;
        Runner.CalcCamera(0,View);
        static const FName EyeName(TEXT("Eyes"));
        const auto* Eyes=FindObjectFast<UCameraComponent>(&Runner,EyeName);
        if (!Eyes) return Finish(false);
        const FVector Eye=Eyes->GetComponentLocation();
        const FRotator Look=PC.GetControlRotation();
        const float A=Runner.Aim;
        const auto Boom=[&](const FRig& R){ const FVector B=FMath::Lerp(R.Hip,R.Aimed,A); return FVector(-B.X,B.Y,B.Z); };
        const FVector Height=View.Location-Eye-Look.RotateVector(Boom(Rigs[0]));
        FVector Location=View.Location;
        float Fov=View.FOV;
        if (Step%RigCount)
        {
            const FVector Wanted=Eye+Look.RotateVector(Boom(Rig))+FVector(0,0,Height.Z);
            FHitResult Hit;
            Location=World->SweepSingleByChannel(Hit,Eye,Wanted,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(12.f),
                FCollisionQueryParams(SCENE_QUERY_STAT(CameraStudy),false,&Runner)) ? Hit.Location : Wanted;
            Fov=FMath::Lerp(Rig.HipFov,Rig.AimFov,A);
        }
        Lens->SetActorLocationAndRotation(Location,Look);
        Lens->GetCameraComponent()->SetFieldOfView(Fov);

        const double Age=Now-Changed;
        if (Runner.Ammo()<8)
        {
            // Reload between photos and wait for a full magazine, so every frame shows a live shot.
            Key(EKeys::LeftMouseButton,false);
            if (Age>0) { Key(EKeys::R,true); Key(EKeys::R,false); Changed=Now+3.; }
            return;
        }
        if (Age>.45) Key(EKeys::LeftMouseButton,true);
        if (Age>.9)
        {
            const FString Name=FString::Printf(TEXT("%s-%s.png"),Rig.Name,bAim ? TEXT("Aim") : TEXT("Hip"));
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,true,false);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CAMERA_STUDY %s aim=%.2f fov=%.1f boom=%s"),*Name,A,Fov,*(Location-Eye).ToCompactString());
            Key(EKeys::LeftMouseButton,false);
            ++Step;
            Changed=Now;
        }
    }

    void Tick(AShadyportCharacter& Runner)
    {
        UWorld* World = Runner.GetWorld();
        auto* PC = Cast<APlayerController>(Runner.GetController());
        const auto* GS = World->GetGameState<AShadyportGameState>();
        const auto* PS = Runner.GetPlayerState<AShadyportPlayerState>();
        if (!GS || !PC || !PS || !World->GetGameViewport()) return;
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportNoclipTest")))
        {
            static bool Done=false;
            if (Done || World->GetTimeSeconds()<3. || !GS->Block || !GS->Block->bReady) return;
            Done=true;
            auto& Owner=*CastChecked<AShadyportPlayerController>(PC);
            const auto Tap=[&](FKey Key)
            {
                for (auto Event:{IE_Pressed,IE_Released})
                    PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key,Event,Event==IE_Pressed ? 1.f : 0.f));
            };
            const auto Origin=Runner.GetActorLocation();
            const auto Responses=Runner.GetCapsuleComponent()->GetCollisionResponseToChannels();
            auto* Wall=NewObject<UBoxComponent>(World->SpawnActor<AActor>());
            Wall->GetOwner()->SetRootComponent(Wall);
            Wall->SetBoxExtent(FVector(15,100,150));
            Wall->SetCollisionProfileName(TEXT("BlockAll"));
            Wall->RegisterComponent();
            const FVector Centre=Origin+FVector(125,0,0);
            Wall->SetWorldLocation(Centre);
            const auto Sens=Runner.Sensitivity;
            const auto Sound=Runner.bConfirmSound;
            for (auto Key:{EKeys::F2,EKeys::F3,EKeys::F5,EKeys::F6,EKeys::F7,EKeys::F8,EKeys::P,EKeys::Equals}) Tap(Key);
            const bool Clean=!GS->Block->Shop.Open() && !GS->Block->bPaused && Runner.Sensitivity==Sens &&
                Sound==Runner.bConfirmSound && Runner.GetActorLocation().Equals(Origin,1.);
            Tap(EKeys::N);
            FHitResult Hit;
            Runner.SetActorLocation(Origin+FVector(250,0,0),true,&Hit);
            const bool Cross=Runner.GetCharacterMovement()->IsFlying() && !Hit.bBlockingHit && Runner.GetActorLocation().X>Centre.X;
            Runner.SetActorLocation(Centre,true);
            Tap(EKeys::N);
            const bool Exit=!Runner.GetCharacterMovement()->IsFlying() && Runner.GetActorLocation().Equals(Origin,1.) &&
                Runner.GetCapsuleComponent()->GetCollisionResponseToChannels()==Responses;
            Runner.SetActorLocation(Origin+FVector(250,0,0),true,&Hit);
            const bool Blocked=Hit.bBlockingHit;
            Wall->GetOwner()->Destroy();
            Runner.SetActorLocation(Origin);
            auto& Panel=Owner.AdminMenu();
            const auto Run=[&](int32 Action)
            {
                Tap(EKeys::K);
                if (!Panel.bOpen) return false;
                Panel.Tab=FShadyportAdminMenu::Testing;
                Panel.Filter();
                Panel.Row=Panel.Visible.IndexOfByPredicate([&](int32 Id){return Panel.Items[Id].Kind==FShadyportAdminMenu::TestAction && Panel.Items[Id].Index==Action;});
                if (Panel.Row==INDEX_NONE) return false;
                Tap(EKeys::Enter);
                return !Panel.bOpen;
            };
            auto* Car=World->SpawnActor<AShadyportCar>(Origin+FVector(0,600,200),FRotator::ZeroRotator);
            if (Car) Panel.Spawned.Add(Car);
            const bool Clear=Run(4) && Car && !IsValid(Car);
            const bool Reset=Run(3);
            UE_LOG(LogTemp,Display,TEXT("NOCLIP_TEST clean=%d cross=%d exit=%d blocked=%d clear=%d reset=%d"),Clean,Cross,Exit,Blocked,Clear,Reset);
            FPlatformMisc::RequestExit(false);
            return;
        }
        // These scripts press F for the car and E for the trunk as separate keys.
        // Shadyport.TestCarKey covers the default, where E does both.
        static bool bSplitCarKey=false;
        if (!bSplitCarKey && !FParse::Param(FCommandLine::Get(),TEXT("ShadyportKeys")) &&
            !FParse::Param(FCommandLine::Get(),TEXT("ShadyportSettings")))
            ShadyportKeys::Set(EShadyportAction::Car,EKeys::F);
        bSplitCarKey=true;
        FString Inspection;
        if (World->GetNetMode()==NM_Standalone && FParse::Value(FCommandLine::Get(),TEXT("LamboInspect="),Inspection))
        {
            static TWeakObjectPtr<AShadyportCar> Subject;
            static TWeakObjectPtr<ACameraActor> Camera;
            static int32 Frame=0;
            if (World->GetTimeSeconds()<2.) return;
            if (!Frame)
            {
                // In the cities the car stands beside the arrival point.
                Subject=PutTestCar(*World,World->GetMapName().Contains(TEXT("TestZone")) ? TestZoneRoad+FVector(2094,0,73) : Runner.GetActorLocation()+FVector(700,0,0));
                Camera=World->SpawnActor<ACameraActor>();
                int32 Model=AShadyportCar::LamboVariant;
                FParse::Value(FCommandLine::Get(),TEXT("InspectCar="),Model);
                if (!Subject.IsValid() || !Camera.IsValid() || !Subject->SelectFleetCar(Model))
                {
                    UE_LOG(LogTemp,Error,TEXT("LAMBO_INSPECT failed to load"));
                    FPlatformMisc::RequestExit(false);
                    return;
                }
                Camera->GetCameraComponent()->bConstrainAspectRatio=false;
                Camera->GetCameraComponent()->SetFieldOfView(49.f);
                PC->SetViewTarget(Camera.Get());
                if (auto* HUD=PC->GetHUD()) HUD->bShowHUD=false;
                TInlineComponentArray<UStaticMeshComponent*> Pieces(Subject.Get());
                FString Coat;
                if (FParse::Value(FCommandLine::Get(),TEXT("LamboPaint="),Coat))
                    if (auto* Paint=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Art/Palette/M_%s.M_%s"),*Coat,*Coat)))
                        for (auto* Piece:Pieces)
                            if (Piece->GetMaterialIndex(TEXT("paint"))!=INDEX_NONE) Piece->SetMaterialByName(TEXT("paint"),Paint);
                int32 CoatIndex=0;
                if (FParse::Value(FCommandLine::Get(),TEXT("CarCoat="),CoatIndex)) Subject->SetCoat(CoatIndex);
                if (FParse::Param(FCommandLine::Get(),TEXT("LamboWorn")))
                {
                    // Every window broken and the tyres of one side shot until they give way.
                    Subject->BrokenPanes=255;
                    for (auto* Piece:Pieces)
                        if (Subject->TyreIndex(Piece)!=INDEX_NONE && Piece->GetRelativeLocation().Y<0)
                            for (int32 Shot=0;Shot<40;++Shot) Subject->HitTyre(Piece);
                    UE_LOG(LogTemp,Display,TEXT("LAMBO_WORN panes=%d tyres=%08x"),Subject->BrokenPanes,Subject->TyreHits);
                }
            }
            // Cost of a row of parked cars from a fixed camera.
            int32 Row=0;
            if (FParse::Value(FCommandLine::Get(),TEXT("LamboRow="),Row))
            {
                static TArray<double> Draws,Gpu;
                const FVector Home=Subject->GetActorLocation();
                if (!Frame)
                    for (int32 I=1;I<Row;++I)
                        if (auto* Extra=PutTestCar(*World,Home+FVector((I/2)*560,(I%2)*330,0))) Extra->SelectFleetCar(Subject->FleetIndex());
                const FVector Eye=Home+FVector(-620,-900,420),Aim=Home+FVector(700,165,0);
                Camera->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
                if (Frame>=240)
                {
                    Draws.Add(GNumDrawCallsRHI[0]);
                    Gpu.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
                }
                if (Frame==300) FScreenshotRequest::RequestScreenshot(FPaths::ProjectDir()/TEXT("output")/FPaths::GetCleanFilename(Inspection)/TEXT("angle0.png"),false,false);
                if (++Frame<1140) return;
                Draws.Sort();
                Gpu.Sort();
                UE_LOG(LogTemp,Display,TEXT("LAMBO_ROW cars=%d draws=%.0f gpu_median=%.3f gpu_p95=%.3f"),Row,Draws[Draws.Num()/2],Gpu[Gpu.Num()/2],Gpu[Gpu.Num()*95/100]);
                FPlatformMisc::RequestExit(false);
                return;
            }
            const bool Close=FParse::Param(FCommandLine::Get(),TEXT("FleetCloseUp"));
            const bool PanelStudy=FParse::Param(FCommandLine::Get(),TEXT("LamboPanels"));
            const bool Cabin=FParse::Param(FCommandLine::Get(),TEXT("LamboCabin"));
            const bool Tyres=FParse::Param(FCommandLine::Get(),TEXT("LamboTyres"));
            const FVector TyreEyes[]={{217,-211,7},{217,211,7},{-206,-237,-15},{-206,237,-15}};
            // Fixture coordinates include the body (-59) and fleet mesh (-14) offsets.
            const FVector CabinEyes[]={{-35,-103,4},{-26,101,6},{-3,-129,-3},{-342,-244,98}};
            const FVector CabinTargets[]={{40,-14,-4},{37,-22,-5},{-34,0,-8},{-145,0,50}};
            const FVector Angles[]={{465,-433,172},{0,-625,82},{-491,-405,158},{-491,-405,158}};
            // Match the player's view over the bonnet. Keep all four panels intact here.
            // Include the rear intakes, mirror mounts and upper glass seams on both sides.
            const FVector DetailEyes[]={{247,-44,132},{367,-76,47},{-381,-68,52},{12,-279,52},
                {-214,-212,144},{47,-176,124},{-214,212,144},{47,176,124},
                {-174,89,116},{-174,-89,116}};
            const FVector DetailTargets[]={{155,0,-1},{192,0,-24},{-196,0,-23},{0,-82,-15},
                {-122,-33,20},{67,-60,19},{-122,33,20},{67,60,19},
                {-101,51,84},{-101,-51,84}};
            static_assert(UE_ARRAY_COUNT(DetailEyes)==UE_ARRAY_COUNT(DetailTargets));
            const int32 View=Frame/24;
            if (View>=(Close ? UE_ARRAY_COUNT(DetailEyes) : UE_ARRAY_COUNT(Angles)))
            {
                UE_LOG(LogTemp,Display,TEXT("LAMBO_INSPECT complete"));
                FPlatformMisc::RequestExit(false);
                return;
            }
            if (Tyres)
            {
                Subject->SetActorTickEnabled(false);
                TInlineComponentArray<UStaticMeshComponent*> Pieces(Subject.Get());
                for (auto* Piece:Pieces)
                {
                    const FVector P=Piece->GetRelativeLocation();
                    if (FMath::Abs(FMath::Abs(P.Y)-82.)<1. && FMath::Abs(P.X-114.)<1.)
                        Piece->SetRelativeRotation(FRotator(0,View==0 ? -32 : 32,0));
                }
            }
            else if (PanelStudy || Cabin)
            {
                // Static fit inspection at the gameplay hinge limits. LamboCheck
                // separately drives the live entry, steering and latch cycles.
                Subject->SetActorTickEnabled(false);
                TInlineComponentArray<UStaticMeshComponent*> Pieces(Subject.Get());
                for (auto* Piece:Pieces)
                {
                    const FVector P=Piece->GetRelativeLocation();
                    if (P.Equals(FVector(72,-91,55),1.)) Piece->SetRelativeRotation(FRotator(-56,12,0));
                    if (P.Equals(FVector(72,91,55),1.)) Piece->SetRelativeRotation(FRotator(-56,-12,0));
                    if (P.Equals(FVector(133,0,65),1.)) Piece->SetRelativeRotation(FRotator(40,0,0));
                }
                Subject->UpdateHood(0,false,1.f);
            }
            else if (!Close && Frame==72) Subject->Crumple=35u<<8;
            const FVector Aim=Subject->GetActorLocation()+(Tyres ? FVector(View<2 ? 114 : -139,View%2 ? 82 : -82,-37) : Cabin ? CabinTargets[View] : Close ? DetailTargets[View] : FVector(0,0,-15));
            const FVector Eye=Tyres ? Subject->GetActorLocation()+TyreEyes[View] : Cabin ? Subject->GetActorLocation()+CabinEyes[View] : Close ? Subject->GetActorLocation()+DetailEyes[View] :
                Aim+(PanelStudy && View==3 ? FVector(-491,405,158) : Angles[View]);
            Camera->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
            if (Frame%24==20)
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectDir()/TEXT("output")/FPaths::GetCleanFilename(Inspection)/FString::Printf(TEXT("angle%d.png"),View),false,false);
            ++Frame;
            return;
        }
        if (World->GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("LamboCheck")))
        {
            static TWeakObjectPtr<AShadyportCar> Car;
            static double Start=-1;
            static int32 Phase=0;
            static const FVector Spot=TestZoneRoad+FVector(2094,0,73);
            const double Now=World->GetTimeSeconds();
            if (Now<2.) return;
            if (Start<0)
            {
                Start=Now;
                Car=PutTestCar(*World,Spot);
                if (!Car.IsValid() || !Car->SelectFleetCar(7))
                {
                    UE_LOG(LogTemp,Error,TEXT("LAMBO_CHECK FAIL spawn"));
                    FPlatformMisc::RequestExit(false);
                    return;
                }
                Runner.StartLife(Spot+FVector(0,-195,28),FRotator(0,90,0));
                PC->SetControlRotation(FRotator(-10,90,0));
            }
            if (!Car.IsValid()) return;
            const double T=Now-Start;
            // Check the components actually rendered, independently of the input values.
            static bool Door=false,Hood=false,Boot=false,Steer=false,LuggageWrong=false;
            static uint8 Rolling=0;
            TInlineComponentArray<UStaticMeshComponent*> Pieces(Car.Get());
            for (const auto* Piece:Pieces)
            {
                if (!Piece->IsVisible() || !Piece->GetStaticMesh()) continue;
                const FVector Pivot=Piece->GetRelativeLocation();
                const FRotator Rotation=Piece->GetRelativeRotation();
                if (Pivot.Equals(FVector(72,-91,55),1.)) Door|=Rotation.Pitch<-20.;
                if (Pivot.Equals(FVector(133,0,65),1.)) Hood|=Rotation.Pitch>30.;
                if (Pivot.Equals(FVector(-83,0,83),1.)) Boot|=Rotation.Pitch<-30.;
                if (FMath::Abs(FMath::Abs(Pivot.Y)-82.)>1. || T<3.6) continue;
                const bool Front=Pivot.X>0;
                if (FMath::Abs(Rotation.Pitch)>10.) Rolling|=1<<((Front ? 0 : 2)+(Pivot.Y>0 ? 1 : 0));
                if (Front && FMath::Abs(FRotator::NormalizeAxis(Rotation.Yaw))>3. && FMath::Abs(Rotation.Yaw)<60.) Steer=true;
            }
            if (Phase==0 && T>1.)
            {
                // The luggage is in the nose: reachable there and not from the engine side.
                const FVector Before=Runner.GetActorLocation();
                Runner.SetActorLocation(Spot+FVector(300,0,28));
                const bool Nose=AShadyportPlayerController::FieldNearbyBoot(Runner)==Car.Get();
                Runner.SetActorLocation(Spot+FVector(-300,0,28));
                const bool Tail=AShadyportPlayerController::FieldNearbyBoot(Runner)==Car.Get();
                Runner.SetActorLocation(Before);
                UE_LOG(LogTemp,Display,TEXT("LAMBO_LUGGAGE nose=%d tail=%d"),int(Nose),int(Tail));
                if (!Nose || Tail) LuggageWrong=true;
                Runner.ServerUseCar(FRotator::ZeroRotator);
                Car->bOpen=true;
                Car->UpdateHood(0,true);
                ++Phase;
            }
            if (Phase==1 && T>2.5)
            {
                FString Folder;
                if (FParse::Value(FCommandLine::Get(),TEXT("LamboShots="),Folder))
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectDir()/TEXT("output")/FPaths::GetCleanFilename(Folder)/TEXT("open.png"),false,false);
                UE_LOG(LogTemp,Display,TEXT("LAMBO_CHECK mounted=%d boot=%.1f"),int32(Runner.Ride==Car.Get()),Car->OpenAngle);
                if (Car->OpenAngle<65 || Runner.Ride!=Car.Get()) Phase=4;
                else ++Phase;
                Car->bOpen=false;
                Car->UpdateHood(0,true);
            }
            if (Phase==2 && T>3.6)
            {
                Runner.ServerDrive(1,T>4.5 ? 1 : 0,false,0);
                if (T>5.3) ++Phase;
            }
            if (Phase>=3)
            {
                const double Travel=FVector::Dist2D(Spot,Car->GetActorLocation());
                UE_LOG(LogTemp,Display,TEXT("LAMBO_PARTS door=%d hood=%d boot=%d rolling=%d steering=%d"),int(Door),int(Hood),int(Boot),int(Rolling),int(Steer));
                if (LuggageWrong || !Door || !Hood || !Boot || Rolling!=15 || !Steer) Phase=4;
                UE_LOG(LogTemp,Display,TEXT("LAMBO_CHECK %s distance=%.1f rack=%.2f"),Phase==3 && Travel>250 && FMath::Abs(Car->Rack)>.05 ? TEXT("PASS") : TEXT("FAIL"),Travel,Car->Rack);
                FPlatformMisc::RequestExit(false);
            }
            return;
        }
        if (World->GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("ShadyportBootPreview")))
        {
            static TWeakObjectPtr<AShadyportCar> Demo;
            static TWeakObjectPtr<ACameraActor> Lens;
            static double NextToggle=0;
            const double Clock=World->GetTimeSeconds();
            if (Clock<2.5) return;
            if (!Demo.IsValid() || !Lens.IsValid())
            {
                Demo=PutTestCar(*World,TestZoneRoad+FVector(2321,0,73));
                Lens=World->SpawnActor<ACameraActor>();
                if (!Demo.IsValid() || !Lens.IsValid()) return;
                Lens->GetCameraComponent()->bConstrainAspectRatio=false;
                Lens->GetCameraComponent()->SetFieldOfView(53.f);
                NextToggle=Clock+1.5;
                UE_LOG(LogTemp,Display,TEXT("BOOT_PREVIEW ready"));
            }
            const FVector Aim=Demo->GetActorLocation()+FVector(-130,0,38);
            const FVector Eye=Aim+FVector(-310,215,104);
            Lens->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
            if (PC->GetViewTarget()!=Lens.Get()) PC->SetViewTarget(Lens.Get());
            if (auto* HUD=PC->GetHUD()) HUD->bShowHUD=false;
            if (Clock>=NextToggle)
            {
                Demo->bOpen=!Demo->bOpen;
                NextToggle=Clock+2.35;
                UE_LOG(LogTemp,Display,TEXT("BOOT_PREVIEW open=%d angle=%.1f"),int32(Demo->bOpen),Demo->OpenAngle);
            }
            return;
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportShoulderTest")))
            return TickShoulder(Runner,*PC,*GS);
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportFleetNet"))) return TickFleetNet(Runner);
        const bool bSettingsTest=FParse::Param(FCommandLine::Get(),TEXT("ShadyportSettings"));
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportCameraStudy")))
            return TickCameraStudy(Runner,*PC,*GS);
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportLocomotionTest")))
            return TickLocomotion(Runner,*PC,*GS);

        static int32 Step = 0;
        static double Start = World->GetTimeSeconds();
        static double Changed = Start;
        static bool bCaptured = false;
        static bool bFinished = false;
        if (bFinished) return;
        const double Now = World->GetTimeSeconds();
        const FVector P = Runner.GetActorLocation();
        const auto Finish = [&](bool bOk)
        {
            bFinished = true;
            UE_LOG(LogTemp, Display, TEXT("SHADYPORT_TEST %s step=%d pos=%s players=%d"),
                bOk ? TEXT("PASS") : TEXT("FAIL"), Step, *P.ToString(),
                GS->PlayerArray.Num());
        };
        const TCHAR* Args=FCommandLine::Get();
        const bool Street=FParse::Param(Args,TEXT("StreetPost")) && FParse::Param(Args,TEXT("PoleChase"));
        if (Street && !World->GetMapName().EndsWith(FParse::Param(Args,TEXT("MarinaPost")) ? TEXT("Marina") : TEXT("PortoGaia"))) return Finish(false);
        const bool bTestZoneTest=bSettingsTest || (!Street && FParse::Param(Args,TEXT("ShadyportCoast"))) ||
            FParse::Param(Args,TEXT("ShadyportDrift")) ||
            FParse::Param(Args,TEXT("ShadyportDuel")) || FParse::Param(Args,TEXT("ShadyportPass")) ||
            FParse::Param(Args,TEXT("ShadyportBalcony")) ||
            (World->GetNetMode()==NM_Standalone && FParse::Param(Args,TEXT("ShadyportViewTest")));
        if (bTestZoneTest && !World->GetMapName().EndsWith(TEXT("TestZone"))) return Finish(false);
        if (Now - Start > 155) { Finish(false); return; }
        // Begin watching occupancy as soon as the client has a player state.
        // The entire acceleration phase can finish during the normal two-second warm-up.
        const bool bCoast=FParse::Param(FCommandLine::Get(),TEXT("ShadyportCoast"));
        if (Now - Start < 2 && !(bCoast && World->GetNetMode()==NM_Client)) return;
        const bool bObserver = World->GetNetMode()==NM_ListenServer;
        if (bCoast && FParse::Param(Args,TEXT("PoleChase")))
        {
            const bool Client=World->GetNetMode()==NM_Client;
            const bool First=FParse::Param(Args,TEXT("PostFirst"));
            static FTransform Lamp=FTransform::Identity;
            static bool Located=false;
            if (Street && !Located)
            {
                int32 X=0,Y=0;
                if (!FParse::Value(Args,TEXT("PostX="),X) || !FParse::Value(Args,TEXT("PostY="),Y) ||
                    !ShadyportPoleTest::FindStreetPost(*World,FVector(X,Y,0),Lamp)) return Finish(false);
                Located=true;
            }
            int32 Angle=24;
            FParse::Value(Args,TEXT("PostAngle="),Angle);
            static const TArray<int32> Cars=[](){
                TArray<int32> Ids;
                for (int32 Id:AShadyportCar::GarageCars)
                    if (AShadyportCar::IsFourWheeled(Id)) Ids.Add(Id);
                return Ids;
            }();
            static int32 Trial=0;
            static bool AllPassed=true;
            static double MovingAt=-1.,Go=0.,LeadInput=0.,RearInput=0.;
            static bool Stopped=false;
            int32 Shift=0,LeadKmh=40,RearKmh=70,Approach=0;
            const bool Matrix=Street && FParse::Value(Args,TEXT("PitFleet="),Shift);
            if (Matrix && !Cars.IsValidIndex(Shift)) return Finish(false);
            FParse::Value(Args,TEXT("LeadKmh="),LeadKmh);
            FParse::Value(Args,TEXT("RearKmh="),RearKmh);
            FParse::Value(Args,TEXT("PitAngle="),Approach);
            const int32 Leader=Matrix ? Cars[Trial] : 11;
            const int32 Pursuer=Matrix ? Cars[(Trial+Shift)%Cars.Num()] : 17;
            FString Folder;
            if (Street)
            {
                FString Log;
                if (!FParse::Value(Args,TEXT("abslog="),Log)) return Finish(false);
                FPaths::NormalizeFilename(Log);
                Folder=FPaths::GetPath(Log);
                if (!FPaths::GetCleanFilename(Folder).StartsWith(TEXT("play-"))) return Finish(false);
            }
            const FString Ready=Folder/FString::Printf(TEXT("seated-%d.ready"),Trial);
            const FString Done=Folder/FString::Printf(TEXT("stopped-%d.ready"),Trial);
            const FRotator Heading(0,Street ? Lamp.Rotator().Yaw-Angle : 0.,0);
            const FRotator Pursuit=Heading-FRotator(0,Approach,0);
            const FVector ASize=AShadyportCar::FleetExtent(Leader),BSize=AShadyportCar::FleetExtent(Pursuer);
            const double Radians=FMath::DegreesToRadians(double(Approach));
            const double Span=Matrix ? ASize.X+BSize.X*FMath::Cos(Radians)+BSize.Y*FMath::Sin(Radians) : 451.;
            const FVector At=Street ? Lamp.GetLocation()-Heading.Vector()*(ASize.X+27.+(First ? 25. : 135.))+FVector(0,0,61) :
                TestZoneRoad+FVector(-1700,0,73);
            const FVector Behind=At+Heading.RotateVector(FVector(-Span-(First ? 260. : 10.),85.+BSize.X*FMath::Sin(Radians),0.));
            static TWeakObjectPtr<AShadyportCar> Lead,Rear;
            static FVector LeadStop,RearStop;
            if (Step==0)
            {
                if (Client)
                {
                    if (!Runner.Ride || Runner.Ride->FleetIndex()!=Pursuer || Runner.Ride->Driver!=&Runner) return;
                    Rear=Runner.Ride;
                    for (TActorIterator<AShadyportCar> It(World);It;++It)
                        if (It->FleetIndex()==Leader && It->Driver && It->Driver!=&Runner) Lead=*It;
                    if (!Lead.IsValid()) return;
                    if (Matrix && !FFileHelper::SaveStringToFile(TEXT("ok"),*Ready)) return Finish(false);
                }
                else
                {
                    if (!bObserver || GS->Elapsed()<200) return;
                    AShadyportCharacter* Peer=nullptr;
                    for (TActorIterator<AShadyportCharacter> It(World);It;++It)
                        if (*It!=&Runner && !It->IsBot() && It->GetController()) { Peer=*It; break; }
                    if (!Peer) return;
                    Lead=PutTestCar(*World,At);
                    Rear=PutTestCar(*World,Behind);
                    if (!Lead.IsValid() || !Rear.IsValid() || !Lead->SelectFleetCar(Leader) || !Rear->SelectFleetCar(Pursuer))
                        return Finish(false);
                    Lead->SetActorLocationAndRotation(At,Heading);
                    Rear->SetActorLocationAndRotation(Behind,Pursuit);
                    if (!Trial)
                    {
                        Runner.StartLife(At+Heading.RotateVector(FVector(0,Street ? 180 : -180,25)),Heading);
                        Peer->StartLife(Behind+Pursuit.RotateVector(FVector(0,180,25)),Pursuit);
                    }
                    if (Matrix)
                    {
                        Runner.Ride=Lead.Get();
                        Peer->Ride=Rear.Get();
                        Runner.RideSeat=Peer->RideSeat=0;
                        Lead->TakeWheel(&Runner);
                        Rear->TakeWheel(Peer);
                        Runner.ForceNetUpdate();
                        Peer->ForceNetUpdate();
                    }
                    else { Runner.UseCar(); Peer->UseCar(); }
                    if (Lead->Driver!=&Runner || Rear->Driver!=Peer) return Finish(false);
                    ShadyportPoleTest::Track(Lead.Get(),Rear.Get());
                }
                if (!Street)
                {
                    auto* Pole=World->SpawnActor<AActor>();
                    auto* Box=NewObject<UBoxComponent>(Pole);
                    Pole->SetRootComponent(Box);
                    Box->ComponentTags.Add(TEXT("ChasePost"));
                    Box->InitBoxExtent(FVector(10,10,150));
                    Box->SetCollisionProfileName(TEXT("BlockAll"));
                    Box->SetWorldLocation(At+FVector(223.+(First ? 25. : 135.),0,70));
                    Box->RegisterComponent();
                }
                Changed=Now;
                Step=1;
                return;
            }
            if (!Lead.IsValid() || !Rear.IsValid() || Now-Changed>15.) return Finish(false);
            if (Step==1 && !Client && Now-Changed>(Matrix ? 2. : 4.) && (!Matrix || FPaths::FileExists(Ready)))
            {
                // Start on the last approach. From here on only the drivers operate the cars.
                Lead->Speed=Matrix ? LeadKmh/.036f : (First ? 1250 : 950);
                Rear->Speed=Matrix ? RearKmh/.036f : 2050;
                Step=2;
            }
            auto Key=[&](EShadyportAction Action,bool Down)
            {
                PC->InputKey(FInputKeyEventArgs::CreateSimulated(ShadyportKeys::Get(Action),
                    Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
            };
            if (Step<3)
            {
                // A valid PIT need not cost the heavier car a whole point of health.
                if (MovingAt<0.)
                {
                    if ((Rear->GetActorLocation()-Behind).Dot(Heading.Vector())<20.) return;
                    MovingAt=Now;
                }
                if (Now-MovingAt<.45) return;
                Key(EShadyportAction::Backward,true);
                Key(EShadyportAction::Forward,true);
                Changed=Now;
                Step=3;
            }
            const double T=Now-Changed;
            if (Step==3 && T>3.)
            {
                LeadStop=Lead->GetActorLocation();
                RearStop=Rear->GetActorLocation();
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK chase stop lead=%s rear=%s v=%.1f/%.1f post=%d bumper=%d pit=%d"),
                    *LeadStop.ToString(),*RearStop.ToString(),Lead->Speed,Rear->Speed,
                    ShadyportPoleTest::Post,ShadyportPoleTest::Bumper,ShadyportPoleTest::Pit);
                Stopped=FMath::Abs(Lead->Speed)<=10 && FMath::Abs(Rear->Speed)<=10;
                Step=4;
            }
            // Both processes use the same local platform clock. Only synchronise key presses.
            const double Clock=FPlatformTime::Seconds();
            if (Street && Step==4 && !Go)
            {
                const FString File=Folder/FString::Printf(TEXT("reverse-%d.time"),Trial);
                if (Client)
                {
                    FString Stamp;
                    if (!FPaths::FileExists(File) || !FFileHelper::LoadFileToString(Stamp,*File)) return;
                    Go=FCString::Atod(*Stamp);
                    if (Go<=0.) return;
                }
                else
                {
                    Go=Clock+1.5;
                    if (!FFileHelper::SaveStringToFile(FString::Printf(TEXT("%.6f"),Go),*File)) return Finish(false);
                }
            }
            if (Step==4 && (Street ? Clock>=Go : T>(Client ? 3.2 : 5.2)))
            {
                Key(EShadyportAction::Forward,false);
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK chase reverse key=%.6f"),Clock);
                Step=5;
            }
            if (Street && !Client && Step>=4)
            {
                if (!LeadInput && Lead->Gas<0 && !Lead->Brake) LeadInput=Clock;
                if (!RearInput && Rear->Gas<0 && !Rear->Brake) RearInput=Clock;
            }
            if (Step==5 && (Street ? Clock-Go>1.45 : T>(Client ? 4.65 : 6.25)))
            {
                Key(EShadyportAction::Forward,true);
                Step=6;
            }
            if (Street ? !Go || Clock-Go<4.5 : T<9.) return;
            if (Matrix && !Client && !FPaths::FileExists(Done)) return;
            if (Street && !Client)
            {
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK chase input lead=%.6f rear=%.6f"),LeadInput,RearInput);
                if (!LeadInput || !RearInput || FMath::Abs(LeadInput-RearInput)>.7) AllPassed=false;
            }
            const FVector A=Lead->GetActorLocation(),B=Rear->GetActorLocation();
            const double DA=(LeadStop-A).Dot(Lead->GetActorForwardVector());
            const double DB=(RearStop-B).Dot(Rear->GetActorForwardVector());
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK chase end lead=%s rear=%s reverse=%.1f/%.1f hp=%d/%d"),
                *A.ToString(),*B.ToString(),DA,DB,Lead->Integrity,Rear->Integrity);
            const bool Order=ShadyportPoleTest::Post && ShadyportPoleTest::Bumper &&
                (!Street || ShadyportPoleTest::Pit>ShadyportPoleTest::Bumper) &&
                (First ? ShadyportPoleTest::Post<ShadyportPoleTest::Bumper :
                 ShadyportPoleTest::Pit && ShadyportPoleTest::Pit<ShadyportPoleTest::Post);
            const bool Released=Stopped && Lead->Driver && Rear->Driver && Lead->Running() && Rear->Running() &&
                DA>100. && DB>100. && FMath::Abs(Lead->Speed)<10 && FMath::Abs(Rear->Speed)<10;
            AllPassed&=(Client || Order) && Released;
            if (!Matrix) return Finish(AllPassed);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK fleetPit=%d/%d kmh=%d/%d road=%d approach=%d stopped=%d released=%d order=%d"),
                Leader,Pursuer,LeadKmh,RearKmh,Angle,Approach,Stopped,Released,Order);
            Key(EShadyportAction::Forward,false);
            Key(EShadyportAction::Backward,false);
            if (Client && !FFileHelper::SaveStringToFile(TEXT("ok"),*Done)) return Finish(false);
            if (++Trial==Cars.Num()) return Finish(AllPassed);
            if (!Client)
            {
                ShadyportPoleTest::Track(nullptr,nullptr);
                for (auto* Vehicle:{Lead.Get(),Rear.Get()})
                {
                    if (Vehicle->Driver) Vehicle->Driver->Ride=nullptr;
                    Vehicle->Driver=nullptr;
                    Vehicle->Destroy();
                }
            }
            Lead.Reset();
            Rear.Reset();
            Go=LeadInput=RearInput=0.;
            MovingAt=-1.;
            Changed=Now;
            Step=0;
            return;
        }
        int32 RoadModel=0;
        if (FParse::Value(Args,TEXT("RoadInput="),RoadModel))
        {
            static TWeakObjectPtr<AShadyportCar> Car;
            const bool Client=World->GetNetMode()==NM_Client;
            if (Step==0 && !Client)
            {
                if (GS->Elapsed()<200) return;
                AShadyportCharacter* Pilot=&Runner;
                if (bObserver)
                {
                    Pilot=nullptr;
                    for (TActorIterator<AShadyportCharacter> It(World);It;++It)
                        if (*It!=&Runner && !It->IsBot() && It->GetController()) { Pilot=*It; break; }
                    if (!Pilot) return;
                }
                const FVector StartAt=TestZoneRoad+FVector(-1700,0,73);
                Car=PutTestCar(*World,StartAt);
                if (!Car.IsValid() || !Car->SelectFleetCar(RoadModel)) return Finish(false);
                Pilot->StartLife(StartAt+FVector(0,-180,25),FRotator::ZeroRotator);
                Pilot->UseCar();
                if (Car->Driver!=Pilot) return Finish(false);
                Step=1;
                Changed=Now;
            }
            if (Client && Step==0 && Runner.Ride && Runner.Ride->FleetIndex()==RoadModel && Runner.Ride->Driver==&Runner)
            {
                Car=Runner.Ride;
                Step=1;
                Changed=Now;
            }
            if (!Car.IsValid()) return;
            if (Now-Changed>15.) return Finish(false);
            if (FParse::Param(Args,TEXT("RoadLatency")))
            {
                // Both peers run on the same machine and share the platform clock.
                const double Clock=FPlatformTime::Seconds();
                const double V=Car->Speed;
                const double Yaw=Car->GetActorRotation().Yaw;
                static double Peak=0,Motion=0,Turn=0,Decel=0,Press=0;
                auto Mark=[&](const TCHAR* Event)
                {
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK road=%d event=%s t=%.6f v=%.1f x=%.1f y=%.1f yaw=%.2f"),
                        RoadModel,Event,Clock,V,Car->GetActorLocation().X,Car->GetActorLocation().Y,Yaw);
                };
                static bool Moved=false,Steered=false,Slowed=false,Stopped=false;
                static double LocalPeak=0,MaxCorrection=0,TotalCorrection=0;
                static uint32 Ack=0;
                static int32 Samples=0,Replay=0;
                if (Client && Car->HasPrediction())
                {
                    const double Speed=Car->DriverSpeed();
                    const FVector Point=Car->DriverPosition();
                    const double Heading=Car->CameraHeading();
                    auto Local=[&](const TCHAR* Event)
                    {
                        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK local=%s t=%.6f v=%.1f x=%.1f y=%.1f yaw=%.2f"),
                            Event,Clock,Speed,Point.X,Point.Y,Heading);
                    };
                    if (Ack!=Car->LastRoadAck())
                    {
                        Ack=Car->LastRoadAck();
                        ++Samples;
                        Replay=FMath::Max(Replay,Car->ReplayCount()-1);
                        TotalCorrection+=Car->LastCorrection();
                        MaxCorrection=FMath::Max(MaxCorrection,double(Car->LastCorrection()));
                    }
                    LocalPeak=Step==5 ? FMath::Max(LocalPeak,Speed) : Speed;
                    if (!Moved && Speed>10) { Moved=true; Local(TEXT("motion")); }
                    if (!Steered && Speed>100 && FMath::Abs(Heading)>.5) { Steered=true; Local(TEXT("turn")); }
                    if (!Slowed && Step==5 && Speed<LocalPeak-20) { Slowed=true; Local(TEXT("decel")); }
                    if (!Stopped && Slowed && Speed<10) { Stopped=true; Local(TEXT("stop")); }
                }
                // A shift or corner can shed speed before either peer sees the brake.
                const bool Braking=bObserver ? Car->Gas<0 : Step==5;
                Peak=Braking ? FMath::Max(Peak,V) : V;
                if (!Motion && V>10) { Motion=Clock; Mark(TEXT("motion")); }
                if (!Turn && V>100 && FMath::Abs(Yaw)>.5) { Turn=Clock; Mark(TEXT("turn")); }
                if (!Decel && Braking && Peak>600 && V<Peak-20) { Decel=Clock; Mark(TEXT("decel")); }
                if (Decel && V<10)
                {
                    Mark(TEXT("stop"));
                    if (Client)
                        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK acks=%d replay=%d meanCm=%.2f maxCm=%.2f finalCm=%.2f"),
                            Samples,Replay,TotalCorrection/FMath::Max(1,Samples),MaxCorrection,
                            FVector::Dist2D(Car->DriverPosition(),Car->GetActorLocation()));
                    return Finish(Turn && V>=-1 && (bObserver || Step==5) &&
                        (!Client || (Moved && Steered && Slowed && Samples>1)));
                }
                if (bObserver) return;
                auto Send=[&](EShadyportAction Action,bool Down,const TCHAR* Event)
                {
                    Mark(Event);
                    PC->InputKey(FInputKeyEventArgs::CreateSimulated(ShadyportKeys::Get(Action),
                        Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
                    ++Step;
                };
                if (Step==1 && Now-Changed>1.) Send(EShadyportAction::Forward,true,TEXT("gas"));
                else if (Step==2 && V>650) { Press=Clock; Send(EShadyportAction::Right,true,TEXT("right")); }
                else if (Step==3 && Clock-Press>.25) Send(EShadyportAction::Right,false,TEXT("release"));
                else if (Step==4 && Clock-Press>.95) Send(EShadyportAction::Backward,true,TEXT("brake"));
                return;
            }
            if (bObserver)
            {
                if (Step==1 && Car->Speed>700) Step=2;
                if (Step==2 && Car->Speed<100) Finish(true);
                return;
            }
            auto Key=[&](EShadyportAction Action,bool Down)
            {
                PC->InputKey(FInputKeyEventArgs::CreateSimulated(ShadyportKeys::Get(Action),
                    Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
            };
            if (Step==1 && Now-Changed>1.)
            {
                Key(EShadyportAction::Forward,true);
                Step=2;
            }
            else if (Step==2 && Car->Speed>850)
            {
                Key(EShadyportAction::Backward,true);
                Step=3;
            }
            else if (Step==3 && Car->Speed<100)
            {
                Key(EShadyportAction::Backward,false);
                Key(EShadyportAction::Forward,false);
                Finish(Car->Speed>=0);
            }
            return;
        }
        if (bSettingsTest)
        {
            using namespace ShadyportSettings;
            auto* Controller=CastChecked<AShadyportPlayerController>(PC);
            static FVector Centre;
            static int32 Ammo=0,Elapsed=0;
            const auto Key=[&](FKey K,EInputEvent Event) {
                PC->InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,
                    FInputDeviceId::CreateFromInternalId(0),K,Event,Event==IE_Released ? 0.f : 1.f,false,FPlatformTime::Cycles64()));
            };
            const auto Tap=[&](FKey K){ Key(K,IE_Pressed); Key(K,IE_Released); };
            const auto Advance=[&](){ Changed=Now; ++Step; };
            const auto Photo=[&](const TCHAR* Name){
                if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportCapture")))
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,true,false);
            };
            if (Step && Now-Changed>4) return Finish(false);
            switch (Step)
            {
            case 0:
                if (GS->Elapsed()<500 || !EquipTestZoneWeapon(Runner,0)) break;
                Photo(TEXT("HUD.png"));
                if (!Runner.AdjustMatchSetting(EShadyportSetting::AdsSensitivity,-1) || Runner.LookScale()!=1.f)
                    return Finish(false);
                Key(EKeys::RightMouseButton,IE_Pressed);
                Advance();
                break;
            case 1:
                if (Runner.GetCharacterMovement()->MaxWalkSpeed!=ShadyportFps::Pace(2)) break;
                if (!FMath::IsNearlyEqual(Runner.LookScale(),.95f,.001f) ||
                    !Runner.AdjustMatchSetting(EShadyportSetting::AdsSensitivity,1)) return Finish(false);
                Centre=P;
                Ammo=Runner.Ammo();
                Elapsed=GS->Elapsed();
                Tap(EKeys::Escape);
                if (!Controller->SettingsOpen() || PC->IsInputKeyDown(EKeys::RightMouseButton)) return Finish(false);
                Key(EKeys::W,IE_Pressed);
                Key(EKeys::LeftMouseButton,IE_Pressed);
                Tap(EKeys::F2);
                // General toggles, then camera, mouse and audio in their own tabs.
                Tap(EKeys::Enter);
                Tap(EKeys::Down); Tap(EKeys::Enter);
                Tap(EKeys::Down); Tap(EKeys::Enter);
                Tap(EKeys::Tab); Tap(EKeys::PageUp); // Video > HUD and camera (no field of view row: everyone plays at 94°)
                Tap(EKeys::Down); Tap(EKeys::Enter);
                if (Runner.PerspectiveOptions.ShoulderMode!=EShoulderMode::Left) return Finish(false);
                Tap(EKeys::Right);
                if (Runner.PerspectiveOptions.ShoulderMode!=EShoulderMode::Right) return Finish(false);
                Tap(EKeys::Left);
                Tap(EKeys::Tab); Tap(EKeys::Right);
                Tap(EKeys::Down); Tap(EKeys::Left); // ADS
                Tap(EKeys::Down); Tap(EKeys::Right); // Scope
                Tap(EKeys::Tab);
                for (int32 I=0;I<4;++I) Tap(EKeys::Left);
                Advance();
                break;
            case 2:
            {
                if (Now-Changed<.75) break;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SETTINGS dist=%.2f ammo=%d aim=%.3f fov=%.2f sens=%.8f confirm=%d volume=%d time=%d w=%d mouse=%d"),
                    FVector::Dist2D(Centre,P),Runner.Ammo()-Ammo,Runner.Aim,Runner.BaseFov,Runner.Sensitivity,
                    int32(Runner.bConfirmSound),Runner.MasterVolume,GS->Elapsed()-Elapsed,int32(PC->IsInputKeyDown(EKeys::W)),int32(PC->IsInputKeyDown(EKeys::LeftMouseButton)));
                if (FVector::Dist2D(Centre,P)>10 || Runner.Ammo()!=Ammo || Runner.Aim>.05f ||
                    Runner.BaseFov!=FixedFov || !FMath::IsNearlyEqual(Runner.Sensitivity,.13f,.00001f) ||
                    Runner.bConfirmSound || Runner.bAutoReload || Runner.MasterVolume!=80 || Runner.PerspectiveOptions.ShoulderMode!=EShoulderMode::Left ||
                    !Runner.PerspectiveOptions.bAimToggle || GS->Elapsed()<Elapsed+500 ||
                    PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::LeftMouseButton))
                    return Finish(false);
                FConfigFile Saved;
                // UE 5.9 uses a branch name for GGameUserSettingsIni. Reopen the real file
                // to verify persistence independently of the in-memory GConfig cache.
                const FString Filename=FConfigCacheIni::GetDestIniFilename(TEXT("GameUserSettings"),nullptr,*FPaths::GeneratedConfigDir());
                Saved.Read(Filename);
                bool bConfirmation=true,bToggle=false,bAutoReloadSaved=true;
                float SavedSensitivity=0,SavedScope=0,SavedAds=0;
                int32 SavedVolume=0,SavedMode=INDEX_NONE;
                if (!Saved.GetFloat(Section,TEXT("AdsSensitivity"),SavedAds) || !FMath::IsNearlyEqual(SavedAds,.95f,.001f) ||
                    Runner.LookScale()!=1.f) return Finish(false);
                if (!Saved.GetFloat(Section,TEXT("ScopeSensitivity"),SavedScope) || !FMath::IsNearlyEqual(SavedScope,1.05f,.001f))
                    return Finish(false);
                if (!Saved.GetFloat(Section,Sensitivity,SavedSensitivity) || !FMath::IsNearlyEqual(SavedSensitivity,.13f,.00001f) ||
                    !Saved.GetBool(Section,Confirmation,bConfirmation) || bConfirmation ||
                    !Saved.GetInt(Section,Volume,SavedVolume) || SavedVolume!=80 ||
                    !Saved.GetInt(Section,ShoulderKey,SavedMode) || SavedMode!=int32(EShoulderMode::Left) ||
                    !Saved.GetBool(Section,AimToggle,bToggle) || !bToggle ||
                    !Saved.GetBool(Section,AutoReload,bAutoReloadSaved) || bAutoReloadSaved)
                    return Finish(false);
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SETTINGS input bloqueado, relógio ativo e preferências gravadas"));
                Photo(TEXT("Settings.png"));
                Advance();
                break;
            }
            case 3:
            {
                if (Now-Changed<.4) break;
                Tap(EKeys::Tab);
                if (!Controller->ControlsOpen()) return Finish(false);
                for (int32 I=0;I<int32(EShadyportAction::Shoulder);++I) Tap(EKeys::Down);
                if (Controller->Keys().Action()!=EShadyportAction::Shoulder) return Finish(false);
                Tap(EKeys::Enter);
                Tap(EKeys::Gamepad_FaceButton_Bottom);
                if (!Controller->Keys().bWarning || !Controller->CapturingKey()) return Finish(false);
                Tap(EKeys::O);
                if (Controller->CapturingKey() || ShadyportKeys::Get(EShadyportAction::Shoulder)!=EKeys::O) return Finish(false);
                while (Controller->Keys().Row>int32(EShadyportAction::Slow)) Tap(EKeys::Up);
                Tap(EKeys::Enter);
                Tap(EKeys::ThumbMouseButton2);
                // A key that used to be fixed takes part in the normal swap.
                while (Controller->Keys().Row<int32(EShadyportAction::Reload)) Tap(EKeys::Down);
                Tap(EKeys::Enter);
                Tap(EKeys::M);
                if (!Controller->Keys().bConfirm || ShadyportKeys::Get(EShadyportAction::Map)!=EKeys::M)
                    return Finish(false);
                Tap(EKeys::Enter);
                if (Controller->CapturingKey()) return Finish(false);
                FPerspectiveOptions SavedPerspective;
                SavedPerspective.Load();
                ShadyportKeys::Load();
                if (ShadyportKeys::Get(EShadyportAction::Slow)!=EKeys::ThumbMouseButton2 || ShadyportKeys::Get(EShadyportAction::Crouch)!=EKeys::LeftControl ||
                    ShadyportKeys::Get(EShadyportAction::Reload)!=EKeys::M || ShadyportKeys::Get(EShadyportAction::Map)!=EKeys::R) return Finish(false);
                if (SavedPerspective.ShoulderMode!=EShoulderMode::Left ||
                    !SavedPerspective.bAimToggle || ShadyportKeys::Get(EShadyportAction::Shoulder)!=EKeys::O)
                    return Finish(false);
                Photo(TEXT("Controls.png"));
                Advance();
                break;
            }
            case 4:
                if (Now-Changed<.4) break;
                // From the key list, Esc returns straight to the match.
                Tap(EKeys::Escape);
                if (Controller->SettingsOpen()) return Finish(false);
                Key(EKeys::W,IE_Repeat);
                Key(EKeys::LeftMouseButton,IE_Repeat);
                Advance();
                break;
            case 5:
                if (Now-Changed<.35) break;
                if (FVector::Dist2D(Centre,P)>10 || Runner.Ammo()!=Ammo) return Finish(false);
                Key(EKeys::W,IE_Released);
                Key(EKeys::RightMouseButton,IE_Released);
                Key(EKeys::LeftMouseButton,IE_Released);
                Key(EKeys::W,IE_Pressed);
                Key(EKeys::LeftMouseButton,IE_Pressed);
                Advance();
                break;
            case 6:
                if (FVector::Dist2D(Centre,P)<40 || Runner.Ammo()==Ammo) break;
                Key(EKeys::W,IE_Released);
                Key(EKeys::LeftMouseButton,IE_Released);
                Tap(EKeys::Escape);
                if (!Controller->SettingsOpen() || !Controller->ControlsOpen() || Controller->Keys().Row!=0)
                    return Finish(false);
                Tap(EKeys::Escape);
                return Finish(!Controller->SettingsOpen());
            }
            return;
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportContacts")))
        {
            // Seed position and cargo. Exercise play input for the drive and the final hits.
            const bool Replica=World->GetNetMode()==NM_Client;
            static TWeakObjectPtr<AShadyportCar> Car;
            static int32 Before=0;
            static bool Fast=false;
            static double Reached=-1;
            const uint8 Samples[]={ShadyportContact::Glass,ShadyportContact::Wood,ShadyportContact::Metal,ShadyportContact::Stone};
            auto Key=[&](FKey K,bool Down)
            {
                PC->InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                    K,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
            };
            auto Next=[&](){Changed=Now; ++Step;};
            auto Photo=[&](const FString& File)
            {
                if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportCapture")))
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/File,false,false);
            };
            // The local test runner gives both processes a private log folder.
            // Synchronise fixture changes only. State, impacts and motion still
            // have to reach and pass all assertions on the observing client.
            auto PeerReady=[&](int32 Stage)
            {
                if (!Replica && !bObserver) return true;
                FString WalkthroughLogPath;
                if (!FParse::Value(FCommandLine::Get(),TEXT("abslog="),WalkthroughLogPath)) return false;
                FPaths::NormalizeFilename(WalkthroughLogPath);
                const FString Folder=FPaths::GetPath(WalkthroughLogPath);
                if (!FPaths::GetCleanFilename(Folder).StartsWith(TEXT("play-"))) return false;
                const FString Ack=Folder/FString::Printf(TEXT("observed-%d.ready"),Stage);
                if (Replica) return FFileHelper::SaveStringToFile(TEXT("ok"),*Ack);
                return FPaths::FileExists(Ack);
            };
            TActorIterator<AShadyportContactFX> ItFX(World);
            auto* FX=ItFX ? *ItFX : nullptr;
            // The editor may still be validating platforms while the listen server is already live.
            if (Now-Changed>(Step==0 && bObserver ? 110. : 30.) || (!bObserver && !FX))
                return Finish(false);
            if (Step==0)
            {
                if (GS->Elapsed()<200 || !PeerReady(0)) return;
                if (bObserver)
                {
                    if (GS->PlayerArray.Num()<GS->BotCount+2) return;
                    AShadyportCharacter* Watcher=nullptr;
                    for (TActorIterator<AShadyportCharacter> It(World);It;++It)
                        if (*It!=&Runner && !It->IsBot() && It->GetController()) { Watcher=*It; break; }
                    if (!Watcher) return;
                    Watcher->StartLife({-13650,-11900,105},FRotator::ZeroRotator);
                }
                if (!Replica)
                {
                    FHitResult Window;
                    if (!World->LineTraceSingleByChannel(Window,{-9200,-10220,177},{-8600,-10220,177},
                        ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(GlassTest),false,&Runner))) return Finish(false);
                    uint8 Kind=ShadyportContact::Surface(Window);
                    ShadyportContact::Dress(World,Window,Kind);
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK facade kind=%d x=%.1f"),Kind,Window.ImpactPoint.X);
                    if (Kind!=ShadyportContact::Glass || FMath::Abs(Window.ImpactPoint.X+8742.75)>1) return Finish(false);
                    // The new Foz facade has a centre mullion on this same
                    // window. Its previous point is now blank wall.
                    for (int32 Y:{-10250,-10510})
                    {
                        FHitResult Face;
                        uint64 Anchor=0;
                        ShadyportContact::Resolve(World,{-9200,double(Y),177},{-8600,double(Y),177},
                            FCollisionQueryParams(SCENE_QUERY_STAT(TrimTest),false,&Runner),Face,Kind,Anchor);
                        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK trim y=%d kind=%d x=%.1f"),Y,Kind,Face.ImpactPoint.X);
                        if (!Face.bBlockingHit || Kind!=(Y==-10250 ? ShadyportContact::Wood : ShadyportContact::Stone)) return Finish(false);
                    }
                    Runner.StartLife({-12800,-11900,105},FRotator::ZeroRotator);
                }
                Next();
                return;
            }
            if (Step<=4)
            {
                const double X=-12400.-270.*(Step-1);
                const FVector Target(X,-12343,163);
                if (!Replica)
                {
                    PC->SetControlRotation((Target-P-FVector(0,0,68)).Rotation());
                    if (Now-Changed<(Step==1 ? 2.8 : .68)) { Before=Runner.Ammo(); return; }
                    if (Runner.Ammo()==Before) { Key(EKeys::LeftMouseButton,true); return; }
                    Key(EKeys::LeftMouseButton,false);
                }
                if (FX)
                {
                    if (Replica && FX->MarkCount()<Step) return;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK surface step=%d kind=%d point=%s marks=%d"),Step,
                        FX->LastKind,*FX->LastPoint.ToString(),FX->MarkCount());
                    // The game's authored pattern can land off centre. Probe the actual face at
                    // both points and compare the replicated coordinates in Walkthrough.ps1.
                    FHitResult CentreFace,MarkedFace;
                    const FVector AlongY(0,12,0);
                    const auto OnPanel=[&](FVector Point,FHitResult& Face)
                    {
                        return World->LineTraceSingleByChannel(Face,Point+AlongY,Point-AlongY,ECC_Visibility);
                    };
                    if (FX->MarkCount()!=Step || FX->LastKind!=Samples[Step-1] ||
                        FVector::Distance(FX->LastPoint,Target)>270./4 ||
                        !OnPanel(Target,CentreFace) || !OnPanel(FX->LastPoint,MarkedFace) ||
                        CentreFace.GetComponent()!=MarkedFace.GetComponent() ||
                        FVector::Distance(MarkedFace.ImpactPoint,FX->LastPoint)>.2) return Finish(false);
                    Photo(FString::Printf(TEXT("Surface%d.png"),Step));
                }
                if (!PeerReady(Step)) return;
                Next();
                return;
            }
            if (Step==5)
            {
                if (Now-Changed<.55) return;
                for (TActorIterator<AShadyportCar> It(World);It;++It)
                    if (It->bEast==(Replica ? !Runner.East() : Runner.East())) { Car=*It; break; }
                if (!Car.IsValid()) return;
                if (!Replica)
                {
                    Car->SetActorLocationAndRotation({-12700,-11500,73},FRotator(0,180,0));
                    Car->ResetMotion();
                    Car->ForceNetUpdate();
                    Runner.StartLife({-12400,-11500,105},FRotator(0,180,0));
                }
                Next();
                return;
            }
            if (!Car.IsValid()) return Finish(false);
            if (Step==6)
            {
                if (!Replica && !Car->Driver && Now-Changed>.45) Key(EKeys::F,true);
                if (!Car->Driver || !PeerReady(6)) return;
                if (!Replica) { Key(EKeys::F,false); Key(EKeys::W,true); }
                Next();
                return;
            }
            static int32 RevisionAtLoad=0;
            if (Step==8)
            {
                if (!Replica)
                {
                    auto* State=World->GetGameState<AShadyportGameState>();
                    State->bLocked=false;
                    State->Cargo=Car.Get();
                    State->ForceNetUpdate();
                }
                if (GS->Cargo!=Car.Get() || !Car->Driver || !PeerReady(8)) return;
                RevisionAtLoad=GS->Revision;
                Next();
                return;
            }
            static uint32 WallDent=0;
            if (Step==9)
            {
                if (!Replica && Now-Changed>1.3 && Car->Running())
                {
                    WallDent=Car->Crumple;
                    const FTransform Pose=Car->GetActorTransform();
                    FHitResult Panel;
                    uint8 Kind=0;
                    uint64 PitAddress=0;
                    if (!Car->PanelContact(Pose.TransformPosition({-320,0,-12}),Pose.GetLocation(),Panel,PitAddress,Kind))
                        return Finish(false);
                    for (int32 N=0;N<ShadyportDriving::CriticalLimit-4;++N) Car->RegisterPulse(PitAddress);
                    if (Car->Crumple!=WallDent || Car->CriticalCount()!=ShadyportDriving::CriticalLimit-4) return Finish(false);
                }
                if (Car->Running() || Car->Driver || GS->Cargo || GS->Revision<=RevisionAtLoad) return;
                if (!PeerReady(9) || Car->Pits.Num()!=ShadyportDriving::CriticalLimit-4) return;
                WallDent=Car->Crumple;
                const double Dist=FVector::Dist2D(GS->Bag,Car->GetActorLocation());
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK disabled hp=%d bag=%.1f mesh=%d"),Car->Integrity,Dist,int(Car->HasDentMesh()));
                if (!Car->Integrity || Car->bBurnt || Dist<150 || Dist>400 || (!Replica && Runner.Ride)) return Finish(false);
                if (!Replica)
                {
                    Runner.StartLife({-14200,-11500,105},FRotator(0,180,0));
                    Before=Runner.Ammo();
                }
                Next();
                return;
            }
            if (Step==10)
            {
                if (!Car->bBurnt)
                {
                    if (!Replica)
                    {
                        PC->SetControlRotation((Car->GetActorLocation()-P-FVector(0,0,95)).Rotation());
                        if (Now-Changed>1.35) Key(EKeys::LeftMouseButton,true);
                    }
                    return;
                }
                if (!Replica) Key(EKeys::LeftMouseButton,false);
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK wreck hp=0 shots=%d crumple=%08x"),Replica ? -1 : Before-Runner.Ammo(),Car->Crumple);
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK pits=%d anchor=%016llx"),Car->Pits.Num(),Car->Pits.IsEmpty() ? 0ull : Car->Pits.Last());
                if (Car->Integrity || Car->Pits.Num()!=ShadyportDriving::CriticalLimit || Car->Crumple!=WallDent ||
                    Car->Driver || (!Replica && Before-Runner.Ammo()!=4)) return Finish(false);
                Next();
                return;
            }
            if (Step==11)
            {
                if (Now-Changed<1)
                {
                    if (Car->Integrity || Car->Driver || FMath::Abs(Car->Speed)>1) return Finish(false);
                    if (Now-Changed>.25 && !bCaptured) { Photo(TEXT("Wreck.png")); bCaptured=true; }
                    return;
                }
                if (Car->Integrity!=100 || Car->bBurnt || Car->Crumple || !Car->Pits.IsEmpty() || Car->HasDentMesh() || FVector::Dist(Car->Home(),Car->GetActorLocation())>2) return;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK repaired hp=%d delay=%.2f"),Car->Integrity,Now-Changed);
                // Only the server owns the 20 s timer. A rendering client can
                // lose local simulation time under load. It must still observe
                // both states and the fully repaired car back at its garage.
                if ((!Replica && (Now-Changed<19 || Now-Changed>21)) ||
                    Car->Driver || !Car->Running()) return Finish(false);
                Next();
                return;
            }
            // Repeat in a match with the other team's parked GT. The second
            // player must see the same two damaged panels and lateral travel.
            static TWeakObjectPtr<AShadyportCar> SecondGT;
            if (Step==12)
            {
                if (Now-Changed<.65 || !PeerReady(12)) return;
                for (TActorIterator<AShadyportCar> It(World);It;++It)
                    if (It->bEast!=Car->bEast) { SecondGT=*It; break; }
                if (!SecondGT.IsValid()) return Finish(false);
                if (!Replica)
                {
                    Car->SetActorLocationAndRotation({-12700,-11500,73},FRotator(0,180,0));
                    SecondGT->SetActorLocationAndRotation({-14350,-11555,73},FRotator(0,90,0));
                    for (auto* GT:{Car.Get(),SecondGT.Get()}) { GT->ResetMotion(); GT->ForceNetUpdate(); }
                    Runner.StartLife({-12400,-11500,105},FRotator(0,180,0));
                }
                Next();
                return;
            }
            if (Step==13)
            {
                if (!Replica && Now-Changed>.5) Key(EKeys::F,true);
                if (!Car->Driver) return;
                if (!Replica) { Key(EKeys::F,false); Key(EKeys::W,true); }
                Next();
                return;
            }
            if (Step==14)
            {
                if (!SecondGT.IsValid()) return Finish(false);
                if (Car->Integrity==100 || SecondGT->Integrity==100) return;
                if (!Replica) Key(EKeys::W,false);
                Next();
                return;
            }
            if (Step==15)
            {
                if (Now-Changed<.55) return;
                if (!SecondGT.IsValid()) return Finish(false);
                const double Travel=-14350.-SecondGT->GetActorLocation().X;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK pair hp=%d/%d dents=%08x/%08x folds=%012llx/%012llx travel=%.1f"),Car->Integrity,
                    SecondGT->Integrity,Car->Crumple,SecondGT->Crumple,Car->SideFolds,SecondGT->SideFolds,Travel);
                return Finish(Car->Running() && !Car->bBurnt && !SecondGT->bBurnt && Car->Integrity==SecondGT->Integrity && Travel>60 &&
                    (Car->Crumple&255u) && !Car->SideFolds && (SecondGT->Crumple&0xffff0000u) && SecondGT->SideFolds &&
                    (!FApp::CanEverRender() || (Car->HasDentMesh() && SecondGT->HasDentMesh())));
            }
            const double X=Car->GetActorLocation().X;
            Fast|=Car->Speed>1300;
            if (X < -14830) return Finish(false);
            if (X>-14780 || !Fast) return;
            if (Reached<0) { Reached=Now; Photo(TEXT("Garage.png")); }
            if (Now-Reached<.8) return;
            if (!Replica) Key(EKeys::W,false);
            if (FX && (FMath::Abs(FX->LastPoint.X+15050.)>3 || FX->LastKind!=ShadyportContact::Metal)) return Finish(false);
            if (Now-Reached<3.6) return;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK garage x=%.2f speed=%.1f marks=%d"),X,Car->Speed,FX ? FX->MarkCount() : -1);
            if (FMath::Abs(Car->Speed)>=1 || Car->Integrity==100 || !Car->Running() ||
                (FX && (FX->MarkCount() || FX->ChipCount()))) return Finish(false);
            Next();
            return;
        }
        if (bCoast)
        {
            // The host drives at authoritative speed. The client only watches replicated actors.
            const bool bReplica=World->GetNetMode()==NM_Client;
            static TWeakObjectPtr<AShadyportCar> TestCar;
            static TWeakObjectPtr<AShadyportCharacter> RemoteDriver;
            static FVector CoastStart, CoastHeading, FootStart;
            static double LastDistance=0, StoppedAt=0;
            static float LastSpeed=0;
            const auto Key=[&](FKey K,bool Down){
                PC->InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,
                    FInputDeviceId::CreateFromInternalId(0),K,Down ? IE_Pressed : IE_Released,
                    Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
            };
            const auto Next=[&](){Changed=Now; ++Step;};
            const auto Fail=[&](const TCHAR* Reason){
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK Coast %s %s speed=%.1f distance=%.1f"),
                    bReplica ? TEXT("observer") : TEXT("driver"),Reason,TestCar.IsValid() ? TestCar->Speed : 0.f,LastDistance);
                Finish(false);
            };
            if (Now-Changed>15) return Fail(TEXT("timeout"));
            if (bReplica && Step==0)
            {
                for (TActorIterator<AShadyportCar> It(World);It;++It)
                    if (It->Driver && It->Driver!=&Runner && It->Driver->Ride==*It)
                    {
                        TestCar=*It;
                        RemoteDriver=It->Driver.Get();
                        Step=3;
                        Changed=Now;
                        break;
                    }
                return;
            }
            if (Step==0)
            {
                if (GS->Elapsed()<200 || (bObserver && GS->PlayerArray.Num()<GS->BotCount+2)) return;
                AShadyportCharacter* Observer=nullptr;
                if (bObserver)
                {
                    for (TActorIterator<AShadyportCharacter> It(World);It;++It)
                        if (*It!=&Runner && !It->IsBot() && It->GetController()) { Observer=*It; break; }
                    if (!Observer) return;
                }
                const FVector StartOnRoad=TestZoneRoad+FVector(2094,0,73);
                TestCar=PutTestCar(*World,StartOnRoad);
                if (!TestCar.IsValid()) return Fail(TEXT("missing test car"));
                Runner.StartLife(StartOnRoad+FVector(-300,0,32),FRotator::ZeroRotator);
                if (Observer) Observer->StartLife(TestZoneRoad+FVector(800,0,105),FRotator::ZeroRotator);
                if (!bObserver)
                {
                    auto* User=CastChecked<AShadyportPlayerController>(Runner.GetController());
                    for (int Seat : {0,1,2})
                    for (float Kmh : {0.f,20.f,30.f,50.f,100.f})
                    {
                        TestCar->Park();
                        TestCar->Speed=float(Kmh/.036);
                        TestCar->Driver=Seat==0 ? &Runner : nullptr;
                        Runner.Ride=TestCar.Get();
                        Runner.RideSeat=Seat;
                        Runner.CarLook={67,5,true};
                        Runner.HP=100;
                        // Leaving is possible at any speed and costs health above 30 km/h.
                        const int32 Loss=ShadyportImpact::Exit(TestCar->ExitSpeedCmSec());
                        Runner.UseCar();
                        if (Runner.Ride || Runner.HP!=100-Loss || (Loss>0)!=(Kmh>30))
                            return Fail(TEXT("exit or health"));
                        if ((Runner.GetActorLocation().Y>StartOnRoad.Y)!=(Seat>0) ||
                            !User->GetControlRotation().Equals(FRotator(-8,67,0),.1) ||
                            !Runner.GetActorRotation().Equals(FRotator(0,67,0),.1))
                            return Fail(TEXT("exit side or view"));
                    }
                    TestCar->Park();
                    Runner.Ride=nullptr;
                    Runner.RideSeat=0;
                    Runner.CarLook={};
                    TestCar->Driver=nullptr;
                    TestCar->ResetMotion();
                    Runner.StartLife(StartOnRoad+FVector(-300,0,32),FRotator::ZeroRotator);
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK Coast 15 seat/speed exits passed"));
                }
                Next();
                return;
            }
            AShadyportCar* Car=TestCar.Get();
            AShadyportCharacter* Driver=bReplica ? RemoteDriver.Get() : &Runner;
            if (!Car || !Driver) return Fail(TEXT("missing car or driver"));
            if (Step==1 && Now-Changed>(bObserver ? 2.5 : .5))
            {
                // Start seated so the exit test is independent of nearby parked cars.
                Driver->Ride=Car;
                Driver->RideSeat=0;
                Car->Driver=Driver;
                Driver->ForceNetUpdate();
                Car->ForceNetUpdate();
                Next();
            }
            else if (Step==2 && Driver->Ride==Car && Car->Driver==Driver)
            {
                Key(EKeys::F,false);
                Key(EKeys::W,true);
                Next();
            }
            else if (Step==3 && !bReplica && Car->Speed>=1250)
            {
                if (Car->Speed>1400 || FMath::Abs(Car->Slip)>2 || Car->Driver!=Driver || Driver->Ride!=Car)
                    return Fail(TEXT("invalid straight-line exit speed or occupancy"));
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK Coast F pressed at %.1f cm/s"),Car->Speed);
                Key(EKeys::W,false);
                Key(EKeys::F,true);
                Next();
            }
            else if (Step==4 && !bReplica && Now-Changed>.10)
            {
                if (Driver->Ride!=Car || Car->Driver!=Driver || Driver->HP!=100)
                    return Fail(TEXT("a short press left the car"));
                Key(EKeys::F,false);
                Step=8;
            }
            else if (Step==8)
            {
                Car->Speed=833.3333f;
                Key(EKeys::F,true);
                Step=7;
            }
            // Leaving takes CarHoldSeconds: hold 30 km/h through the hold so the exit happens at that speed.
            else if (Step==7 && !bReplica && Car->Driver==Driver) Car->Speed=833.3333f;
            else if ((Step==7 || (bReplica && Step==3)) && Driver->OnFootNow() && !Car->Driver)
            {
                if (Car->Speed<(bReplica ? 400.f : 700.f) || Car->Speed>834 || FMath::Abs(Car->Slip)>2)
                    return Fail(TEXT("car failed to roll immediately after exit"));
                if (!bReplica) Key(EKeys::F,false);
                // Leaving at 30 km/h costs nothing. Check health immediately.
                if (!bReplica)
                {
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK Coast exit HP=%d"),Driver->HP);
                    if (Driver->HP != 100) return Fail(TEXT("exit changed health"));
                }
                CoastStart=Car->GetActorLocation();
                CoastHeading=Car->GetActorForwardVector();
                FootStart=Driver->GetActorLocation();
                LastSpeed=Car->Speed;
                Step=5;
                Changed=Now;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK Coast %s on foot, unoccupied speed=%.1f"),
                    bReplica ? TEXT("observer") : TEXT("driver"),LastSpeed);
            }
            else if (Step==5 || Step==6)
            {
                const FVector Offset=Car->GetActorLocation()-CoastStart;
                const double Distance=FVector::DotProduct(Offset,CoastHeading);
                const float Tolerance=bReplica ? 2.f : .1f;
                if (!Driver->OnFootNow() || Car->Driver || Car->Speed<0 || Car->Speed>LastSpeed+Tolerance ||
                    Distance<LastDistance-Tolerance || FMath::Abs(FVector::CrossProduct(CoastHeading,Offset).Z)>35)
                    return Fail(TEXT("coast lost forward deceleration or unoccupied state"));
                LastDistance=Distance;
                LastSpeed=Car->Speed;
                if (Step==5 && Car->Speed==0)
                {
                    if (Distance<(bReplica ? 180 : 300) || Now-Changed<(bReplica ? .4 : .7))
                        return Fail(TEXT("car stopped too early"));
                    StoppedAt=Distance;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK Coast %s stopped after %.1f cm in %.2fs"),
                        bReplica ? TEXT("observer") : TEXT("driver"),Distance,Now-Changed);
                    Next();
                }
                else if (Step==6)
                {
                    if (Car->Speed!=0 || FMath::Abs(Distance-StoppedAt)>2) return Fail(TEXT("car moved after stopping"));
                    if (Now-Changed<.35) return;
                    if (!bReplica && !PC->IsInputKeyDown(EKeys::W)) Key(EKeys::W,true);
                    if (FVector::DotProduct(Driver->GetActorLocation()-FootStart,CoastHeading)>85)
                    {
                        if (!bReplica) Key(EKeys::W,false);
                        Finish(true);
                    }
                }
            }
            return;
        }
        if (World->GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("FleetMotorTest")))
        {
            static TWeakObjectPtr<AShadyportCar> Subject;
            static int32 Model=FParse::Param(Args,TEXT("BikeMotorsOnly")) ? 8 : AShadyportCar::FirstGarageCar;
            static int32 Stage=0;
            static double Since=0.;
            if (GS->Elapsed()<200) return;
            if (!Subject.IsValid())
            {
                const FVector Point=TestZoneRoad+FVector(2094,0,73);
                Subject=PutTestCar(*World,Point);
                if (!Subject.IsValid()) return Finish(false);
                if (Model && !Subject->SelectFleetCar(Model)) return Finish(false);
                Runner.StartLife(Point+FVector(-300,0,32),FRotator::ZeroRotator);
                Since=Now;
                return;
            }
            auto* Vehicle=Subject.Get();
            const double Age=Now-Since;
            const bool CaptureMotor=FParse::Param(Args,TEXT("FleetMixTest"));
            const bool Echo=CaptureMotor && FParse::Param(Args,TEXT("FleetEchoTest"));
            if (Echo && Stage<3)
                World->GetFirstPlayerController()->SetAudioListenerOverride(nullptr,
                    Vehicle->GetActorLocation()+FVector(400,0,100),FRotator::ZeroRotator);
            if (Age>(CaptureMotor ? 13. : 7.))
            {
                UE_LOG(LogTemp,Error,TEXT("Fleet motor timeout model=%d stage=%d"),Model,Stage);
                return Finish(false);
            }
            if (Stage==0 && Age>.35)
            {
                Vehicle->Driver=&Runner;
                Runner.Ride=Vehicle;
                Runner.RideSeat=0;
                Stage=1;
                Since=Now;
                return;
            }
            TInlineComponentArray<UAudioComponent*> Voices(Vehicle);
            auto Playing=[&](const TCHAR* Suffix)
            {
                const FString Expected=FString(Vehicle->FleetName()).Replace(TEXT(" "),TEXT("_"))+Suffix;
                for (auto* Voice : Voices)
                    if (Voice->GetSound() && Voice->GetSound()->GetName()==Expected && Voice->IsPlaying()) return true;
                return false;
            };
            if (Stage==1 && Playing(TEXT("_Start"))) Stage=2;
            if (Stage==2 && !Playing(TEXT("_Start")) && Playing(TEXT("_Idle")))
            {
                if (CaptureMotor)
                {
                    auto Device=World->GetAudioDevice();
                    if (!Device.IsValid()) return Finish(false);
                    Device->StartRecording(nullptr,12.f);
                }
                Stage=3;
                Since=Now;
                return;
            }
            if (Stage==3)
            {
                Vehicle->Gas=1.f;
                Vehicle->InputTime=World->TimeSeconds;
                if (CaptureMotor)
                {
                    // Same speed sweep for repeatable before/after mixes, using the live voices.
                    const float Ratio=FMath::Clamp(float(Age<7. ? (Age-.5)/6.5 : 1.-(Age-7.)/3.),0.f,1.f);
                    Vehicle->Gas=Age>.5 && Age<7. ? 1.f : 0.f;
                    Vehicle->Speed=Ratio*Vehicle->DriveTune().ForwardSpeed;
                    Vehicle->SetActorLocation(TestZoneRoad+FVector(2094,0,73));
                    if (Echo)
                    {
                        Vehicle->Gas=1.f;
                        Vehicle->Speed=.65f*Vehicle->DriveTune().ForwardSpeed;
                        const FVector Ear=Vehicle->GetActorLocation()+FVector(-400,(Age-4.5)*3750,100);
                        World->GetFirstPlayerController()->SetAudioListenerOverride(nullptr,Ear,FRotator::ZeroRotator);
                        // Headless runs have no viewport to forward the override to the mixer.
                        auto Mixer=World->GetAudioDevice();
                        if (Mixer.IsValid()) Mixer->SetListener(World,0,FTransform(Ear),World->GetDeltaSeconds());
                    }
                    if (Age<10.4) return;
                    if (Echo) World->GetFirstPlayerController()->ClearAudioListenerOverride();
                    auto Device=World->GetAudioDevice();
                    if (!Device.IsValid()) return Finish(false);
                    float Channels=0,Hz=0;
                    const auto& Samples=Device->StopRecording(nullptr,Channels,Hz);
                    UE_LOG(LogTemp,Display,TEXT("Fleet capture %d samples %.0f channels %.0f Hz"),Samples.Num(),Channels,Hz);
                    if (Channels<1 || Hz<1 || Samples.Num()<Channels*Hz*5) return Finish(false);
                    TArray<int16> PcmData;
                    PcmData.Reserve(Samples.Num());
                    for (float Sample : Samples) PcmData.Add(int16(FMath::Clamp(Sample,-1.f,1.f)*32767.f));
                    TArray<uint8> WavData;
                    SerializeWaveFile(WavData,reinterpret_cast<const uint8*>(PcmData.GetData()),PcmData.Num()*2,int32(Channels),int32(Hz));
                    FString RunDirectory;
                    FParse::Value(Args,TEXT("FleetAudioRun="),RunDirectory);
                    const FString File=FPaths::ProjectDir()/TEXT("output")/FPaths::MakeValidFileName(RunDirectory)/(Echo ? FString::Printf(TEXT("FleetEcho_%d.wav"),Model) : FString::Printf(TEXT("FleetMix_%d.wav"),Model));
                    if (!FFileHelper::SaveArrayToFile(WavData,*File)) return Finish(false);
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK recorded %s %.2fs"),Vehicle->FleetName(),Samples.Num()/Channels/Hz);
                }
                else if (FParse::Param(Args,TEXT("FleetGearTest")))
                {
                    // Hold either side of the first shift and measure the actual mixer component.
                    static float BeforeShift=0.f;
                    static bool HeardShift=false;
                    if (Age<.5) HeardShift=false;
                    HeardShift|=Playing(TEXT("_Shift"));
                    const float Limit=FShadyportMotorGears::Profile(Model).Limits[0];
                    Vehicle->Speed=Vehicle->DriveTune().ForwardSpeed*Limit*(Age<.8 ? .87f : 1.09f);
                    float CurrentPitch=0.f;
                    for (auto* Voice : Voices)
                        if (Voice->IsPlaying() && Voice->GetSound() && Voice->GetSound()->GetName().EndsWith(TEXT("_Torque")))
                            CurrentPitch=Voice->PitchMultiplier;
                    if (Age<.8) BeforeShift=CurrentPitch;
                    if (Age<1.38) return;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK GEAR_1_2 %s pitch=%.3f->%.3f"),Vehicle->FleetName(),BeforeShift,CurrentPitch);
                    if (!HeardShift || !Playing(TEXT("_Bass")) || !Playing(TEXT("_Exhaust")) ||
                        !Playing(TEXT("_Intake"))) return Finish(false);
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK V4 %s Bass Exhaust Intake Shift"),Vehicle->FleetName());
                    if (BeforeShift<.9f || CurrentPitch<.48f || CurrentPitch>BeforeShift-.075f) return Finish(false);
                }
                if (!CaptureMotor && !Playing(TEXT("_Torque"))) return;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK FLEET_MOTOR PASS %d %s Start Idle Torque"),Model,Vehicle->FleetName());
                Runner.Ride=nullptr;
                if (Echo) Vehicle->Speed=0.f; // The pass ends at cruise speed. Stop before changing model.
                Vehicle->ReleaseDriver(false);
                Vehicle->ResetMotion();
                Stage=4;
                Since=Now;
            }
            else if (Stage==4 && Age>.25)
            {
                if (Playing(TEXT("_Torque")) || Playing(TEXT("_Idle")) || Playing(TEXT("_Start")) ||
                    Playing(TEXT("_Bass")) || Playing(TEXT("_Exhaust")) || Playing(TEXT("_Intake")) ||
                    Playing(TEXT("_Shift"))) return Finish(false);
                if (++Model>AShadyportCar::LastGarageCar) return Finish(true);
                if (FParse::Param(Args,TEXT("FleetGearTest")))
                    Vehicle->SetActorLocation(TestZoneRoad+FVector(2094,0,73));
                if (!Vehicle->SelectFleetCar(Model)) return Finish(false);
                Stage=0;
                Since=Now;
            }
            return;
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportDrift")))
        {
            const auto Key=[&](FKey K,bool Pressed){
                PC->InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,
                    FInputDeviceId::CreateFromInternalId(0),K,Pressed ? IE_Pressed : IE_Released,Pressed ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
            };
            const auto Next=[&](){Changed=Now; ++Step;};
            auto* Car=Runner.Ride.Get();
            static TWeakObjectPtr<AShadyportCar> SlidingCar;
            static FVector ExitPoint,ExitPath;
            static FRotator DriftView;
            const bool ExitTest=FParse::Param(FCommandLine::Get(),TEXT("ShadyportDriftExit"));
            const bool CornerTest=!ExitTest && FParse::Param(FCommandLine::Get(),TEXT("CornerSlip"));
            const bool BendExit=CornerTest && FParse::Param(FCommandLine::Get(),TEXT("BendExit"));
            int32 CurveModel=0;
            const bool MeasureCurve=!ExitTest && !CornerTest &&
                FParse::Value(FCommandLine::Get(),TEXT("CurveModel="),CurveModel);
            const bool Drop=MeasureCurve && FParse::Param(FCommandLine::Get(),TEXT("CurveDrop"));
            const bool PoweredSlide=MeasureCurve && FParse::Param(FCommandLine::Get(),TEXT("CurveDrift"));
            const bool StageDriver=CornerTest || MeasureCurve;
            static float InitialYaw=0,PeakSlip=0;
            if (Now-Changed>15 || (Step>1 && Step!=6 && !Car)) return Finish(false);
            if (Step==6)
            {
                if (!SlidingCar.IsValid()) return Finish(false);
                if (Car) return;
                FMinimalViewInfo FootView;
                Runner.CalcCamera(0,FootView);
                if (!FootView.Rotation.Equals(DriftView,.1) ||
                    FMath::Abs(FRotator::NormalizeAxis(Runner.GetActorRotation().Yaw-DriftView.Yaw))>.1)
                    return Finish(false);
                if (SlidingCar->Speed!=0) return;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK drift_view before=%s after=%s"),
                    *DriftView.ToString(),*FootView.Rotation.ToString());
                const FVector Travel=SlidingCar->GetActorLocation()-ExitPoint;
                const double Alignment=Travel.GetSafeNormal2D().Dot(ExitPath);
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK drift_exit distance=%.1f alignment=%.3f elapsed=%.2f"),
                    Travel.Size2D(),Alignment,Now-Changed);
                return Finish(Travel.Size2D()>80. && Travel.Size2D()<650. && Alignment>.96 && Now-Changed<1.);
            }
            if (!Step && GS->Elapsed()>200)
            {
                const FVector StartOnRoad=TestZoneRoad+FVector(2094,0,73);
                auto* Parked=PutTestCar(*World,StartOnRoad);
                if (!Parked) return Finish(false);
                if (StageDriver)
                {
                    if (!Parked->SelectFleetCar(CornerTest ? (BendExit ? AShadyportCar::SternVariant : AShadyportCar::LamboVariant) : CurveModel)) return Finish(false);
                    Parked->SetOwner(PC);
                }
                Runner.StartLife(StartOnRoad+(StageDriver ? FVector(0,-220,25) : FVector(-300,0,32)),FRotator::ZeroRotator);
                PC->SetControlRotation(FRotator::ZeroRotator);
                Next();
            }
            else if (Step==1 && Car)
            {
                Key(EKeys::F,false); Key(EKeys::W,true); Next();
            }
            else if (Step==1 && StageDriver && Now-Changed>.35) Runner.ServerUseCar(FRotator::ZeroRotator);
            else if (Step==1 && Now-Changed>.35 && !PC->IsInputKeyDown(EKeys::F)) Key(EKeys::F,true);
            else if (Step==2 && Car->Speed>(ExitTest ? 1650.f : 1350.f))
            {
                if (ExitTest)
                    PC->InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,
                        FInputDeviceId::CreateFromInternalId(0),EKeys::MouseX,10000.f,World->GetDeltaSeconds(),1,FPlatformTime::Cycles64()));
                if (CornerTest)
                {
                    if (Car->FleetIndex()!=(BendExit ? AShadyportCar::SternVariant : AShadyportCar::LamboVariant)) return Finish(false);
                    Car->Speed=(BendExit ? 100.f : 125.f)/.036f;
                }
                if (MeasureCurve)
                {
                    if (Car->FleetIndex()!=CurveModel) return Finish(false);
                    Car->Speed=95.f/.036f;
                    InitialYaw=Car->GetActorRotation().Yaw;
                    PeakSlip=0;
                    if (Drop) Key(EKeys::W,false);
                }
                Key(EKeys::A,true);
                if (Drop || PoweredSlide || !StageDriver) Key(EKeys::SpaceBar,true);
                Next();
            }
            else if (Step==3 && MeasureCurve)
            {
                PeakSlip=FMath::Max(PeakSlip,FMath::Abs(Car->Slip));
                if (CurveModel==AShadyportCar::SternVariant && !Drop && !PoweredSlide && Now-Changed>1./3. && !PC->IsInputKeyDown(EKeys::D))
                {
                    Key(EKeys::A,false);
                    Key(EKeys::D,true);
                }
                if (Now-Changed<1.) return;
                const float Path=FMath::Abs(FRotator::NormalizeAxis(Car->GetActorRotation().Yaw+Car->Slip-InitialYaw));
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK curve model=%d drop=%d drift=%d peak=%.1f path=%.1f kmh=%.1f"),
                    CurveModel,int32(Drop),int32(PoweredSlide),PeakSlip,Path,Car->Speed*.036f);
                if (Drop) return Finish(PeakSlip>25 && PeakSlip<42 && Car->Speed>=0);
                if (PoweredSlide) return Finish(PeakSlip>27 && PeakSlip<42 && Car->Speed*.036f>65);
                if (CurveModel==AShadyportCar::SternVariant) return Finish(PeakSlip<16 && Path>1);
                if (CurveModel==AShadyportCar::LamboVariant) return Finish(Path>34);
                return Finish(CurveModel==AShadyportCar::AurochVariant && Path>25 && Path<36);
            }
            else if (Step==3 && ExitTest && Car->Slip>36)
            {
                FMinimalViewInfo DriverView;
                Runner.CalcCamera(0,DriverView);
                DriftView=DriverView.Rotation;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK drift_look view=%.1f car=%.1f slip=%.1f"),
                    DriftView.Yaw,Car->GetActorRotation().Yaw,Car->Slip);
                Car->Speed=820.f; // Preserve slip but stay below the voluntary exit cap.
                SlidingCar=Car;
                ExitPoint=Car->GetActorLocation();
                ExitPath=FRotator(0,Car->GetActorRotation().Yaw+Car->Slip,0).Vector();
                Runner.UseCar(); // Exit before the next physics step changes the slip angle.
                Key(EKeys::A,false); Key(EKeys::SpaceBar,false); Key(EKeys::W,false);
                Changed=Now; Step=6;
            }
            else if (Step==3 && !ExitTest && (BendExit ? Now-Changed>=1.5 : Car->Slip>21))
            {
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK drift angle=%.1f speed=%.1f"),Car->Slip,Car->Speed);
                if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportCapture")))
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Drift.png"),false,false);
                Key(EKeys::A,false); Key(EKeys::SpaceBar,false); Next();
            }
            else if (Step==4 && CornerTest && Now-Changed>.65 && Now-Changed<1.2)
            {
                if (!PC->IsInputKeyDown(EKeys::D))
                {
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK before_counter slip=%.1f"),Car->Slip);
                    if (BendExit)
                    {
                        if (FMath::Abs(Car->Slip)>3.f) return Finish(false);
                        Step=7; // The Stern at 100 km/h should settle without D.
                        return;
                    }
                    if (Car->Slip<15.f) return Finish(false);
                    Key(EKeys::D,true);
                }
                else if (Car->Slip<6.f)
                {
                    Key(EKeys::D,false);
                    Step=7;
                }
            }
            else if ((Step==4 || Step==7) && Now-Changed>1.2)
            {
                if (CornerTest && Step!=7) return Finish(false);
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK recovery angle=%.1f speed=%.1f"),Car->Slip,Car->Speed);
                if (FMath::Abs(Car->Slip)>2 || Car->Speed<950) return Finish(false);
                Key(EKeys::W,false); Key(EKeys::SpaceBar,true);
                Changed=Now; Step=5;
            }
            else if (Step==5 && Car->Speed==0) { Key(EKeys::SpaceBar,false); Finish(Car->Slip==0); }
            return;
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportViewTest")))
        {
            auto Key=[&](FKey K,bool Down) {
                if (PC->IsInputKeyDown(K)!=Down)
                    PC->InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,
                        FInputDeviceId::CreateFromInternalId(0),K,Down ? IE_Pressed : IE_Released,
                        Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
            };
            auto Photo=[&](const TCHAR* Name) {
                if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportCapture")))
                    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_VIEW %s aim=%.3f"),Name,Runner.Aim);
                Changed=Now;
                ++Step;
            };
            if (World->GetNetMode()!=NM_Standalone)
            {
                // The client requests each design. The host mirrors only what the server
                // accepted. The client then inspects the actual remote mesh and socket.
                AShadyportCharacter* Other=nullptr;
                for (TActorIterator<AShadyportCharacter> It(World);It;++It)
                    if (*It!=&Runner && !It->IsBot()) Other=*It;
                if (!Other) return;
                if (bObserver && Step==0)
                {
                    Runner.StartLife(FVector(910,0,300),FRotator::ZeroRotator);
                    Other->StartLife(FVector(500,0,300),FRotator::ZeroRotator);
                    // A refill-on-swap bug is invisible when both slots start full.
                    Runner.Charge=Other->Charge=13;
                    Runner.SpareCharge=Other->SpareCharge=4;
                    ++Step;
                    Changed=Now;
                    return;
                }
                if (Step==0)
                {
                    if (FVector::Dist2D(P,Other->GetActorLocation())>650.) return;
                    if (FApp::CanEverRender())
                    {
                        auto* Camera=World->SpawnActor<ACameraActor>();
                        const auto Target=Other->GetActorLocation()+FVector(30,0,40);
                        const auto From=Target+FVector(75,-141,21);
                        Camera->SetActorLocationAndRotation(From,(Target-From).Rotation());
                        Camera->GetCameraComponent()->SetFieldOfView(50);
                        Camera->GetCameraComponent()->bConstrainAspectRatio=false;
                        PC->SetViewTarget(Camera);
                    }
                    ++Step;
                    Changed=Now;
                    return;
                }
                // The listen host can see the newly connected pawn before the
                // rendering client has finished its initial shader setup.
                if (Now-Changed>((bObserver && Step<=2) ? 55. : 15.))
                {
                    UE_LOG(LogTemp,Error,TEXT("SHADYPORT_VIEW timeout step=%d local=%d remote=%d"),
                        Step,Runner.DesignIndex()+1,Other->DesignIndex()+1);
                    return Finish(false);
                }
                const bool Motion=FParse::Param(FCommandLine::Get(),TEXT("ShadyportRemoteMotion"));
                // World time on a new rendering client still includes samples taken
                // during the level load. Let it settle before requesting the second
                // design. The host already waits for that request at step two.
                if (Motion && !bObserver && Step==2 && Now-Start<22.)
                {
                    Changed=Now;
                    return;
                }
                if (Motion && Step>Shipyard::Count)
                {
                    // The replicated end of the final swap gives both processes a common clock.
                    auto* Actor=bObserver ? &Runner : Other;
                    if (!Actor->bCompact)
                    {
                        if (bObserver && Now-Changed>1.) Key(EKeys::Two,true);
                        return;
                    }
                    const double SinceEquip=Actor->Clock()-Actor->EquipUntil;
                    // Give the idle pose its own window, separate from the walk.
                    const double T=SinceEquip-.65;
                    if (bObserver)
                    {
                        Key(EKeys::Two,false);
                        Key(EKeys::W,T>=.25 && T<1.6);
                        Key(EKeys::LeftShift,T>=.88 && T<1.6);
                        Key(EKeys::RightMouseButton,T>=2.2 && T<3.3);
                        Key(EKeys::LeftMouseButton,T>=2.85 && Runner.SpareCharge==4);
                        Key(EKeys::R,T>=3.9 && T<4.2);
                        static bool bSawAim=false,bSawReload=false;
                        if (Runner.Aim>.95) bSawAim=true;
                        if (Runner.SpareCharge==3 && Runner.ReloadUntil>Runner.Clock()) bSawReload=true;
                        if (T>6.5) Finish(bSawAim && bSawReload && Runner.Aim<.01 && Runner.Charge==13 &&
                            Runner.SpareCharge==Runner.Capacity() && Other->Charge==13 && Other->SpareCharge==4);
                        return;
                    }
                    auto* Camera=Cast<ACameraActor>(PC->GetViewTarget());
                    if (!Camera) return Finish(false);
                    Camera->SetActorLocation(Actor->GetMesh()->GetComponentLocation()+FVector(105,-141,151));
                    const bool Audio=FParse::Param(FCommandLine::Get(),TEXT("AudioMixer"));
                    static bool Recording=false;
                    static double MixStart=0;
                    if (Audio && !Recording && T>1.9)
                    {
                        auto Device=World->GetAudioDevice();
                        if (!Device.IsValid()) return Finish(false);
                        Device->StartRecording(nullptr,5.f);
                        MixStart=FPlatformTime::Seconds();
                        Recording=true;
                    }
                    static int32 Events=0;
                    static double LastEvent=-10;
                    if (Actor->RemoteAt>LastEvent)
                    {
                        LastEvent=Actor->RemoteAt;
                        ++Events;
                        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_VIEW event=%.3f source=%s mixElapsed=%.4f"),T,*Actor->GetName(),
                            Recording ? FPlatformTime::Seconds()-MixStart : -1.);
                    }
                    struct FSample { double At; const TCHAR* Name; const TCHAR* Clip; };
                    static const FSample Samples[]={
                        {-.19,TEXT("Equip"),TEXT("Equip")},{.12,TEXT("Ready"),TEXT("Idle")},
                        {.62,TEXT("Walk"),TEXT("Jog")},{1.29,TEXT("Run"),TEXT("Jog")},
                        {2.08,TEXT("Stop"),TEXT("Idle")},{2.55,TEXT("Aim"),TEXT("Idle")},
                        {2.96,TEXT("Action"),TEXT("Idle")},{3.68,TEXT("Exit"),TEXT("Idle")},
                        // Reload samples use fractions of the replicated cycle. Other times are relative to equip.
                        {.18,TEXT("Start"),TEXT("Reload")},{.50,TEXT("Middle"),TEXT("Reload")},
                        {.80,TEXT("End"),TEXT("Reload")},{5.32,TEXT("Return"),TEXT("Idle")}};
                    const int32 I=Step-Shipyard::Count-1;
                    if (I<UE_ARRAY_COUNT(Samples))
                    {
                        const auto& Sample=Samples[I];
                        if (I>=8 && I<=10)
                        {
                            if (!Actor->ReloadUntil && I==8 && T<4.8) return;
                            const double Fraction=1.-(Actor->ReloadUntil-Actor->Clock())/ShadyportFps::Compact.ReloadSeconds;
                            if (Fraction<Sample.At) return;
                            if (Fraction>Sample.At+.19) return Finish(false);
                            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_VIEW reload=%s progress=%.3f"),Sample.Name,Fraction);
                        }
                        else if (I==6 ? Events==0 : (I<2 ? SinceEquip : T)<Sample.At) return;
                        auto* Node=Actor->GetMesh()->GetSingleNodeInstance();
                        const FString Clip=Node ? GetNameSafe(Node->GetCurrentAsset()) : FString();
                        const double Speed=Actor->GetVelocity().Size2D();
                        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_VIEW t=%.3f speed=%.1f clip=%s frameSec=%.3f"),SinceEquip,Speed,*Clip,Node ? Node->GetCurrentTime() : 0.f);
                        if (!Clip.Contains(Sample.Clip) || (I==2 && (Speed<100 || Speed>560)) ||
                            (I==3 && Speed<=560) || (I>=8 && I<=10 && Actor->ReloadUntil<=Actor->Clock())) return Finish(false);
                        Photo(*FString::Printf(TEXT("Motion-%02d-%s.png"),I,Sample.Name));
                        return;
                    }
                    if (T<5.7) return;
                    if (Recording)
                    {
                        auto Device=World->GetAudioDevice();
                        if (!Device.IsValid()) return Finish(false);
                        float Channels=0,Rate=0,Peak=0;
                        const auto& Mix=Device->StopRecording(nullptr,Channels,Rate);
                        TArray<int16> PCM;
                        PCM.Reserve(Mix.Num());
                        for (float V:Mix) { Peak=FMath::Max(Peak,FMath::Abs(V)); PCM.Add(int16(FMath::Clamp(V,-1.f,1.f)*32767)); }
                        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_VIEW mix peak=%.4f samples=%d channels=%.0f rate=%.0f"),Peak,Mix.Num(),Channels,Rate);
                        if (Peak<.001f || Peak>=1 || Rate<=0 || Channels<1 || Mix.Num()<3*Rate*Channels) return Finish(false);
                        TArray<uint8> Wave;
                        SerializeWaveFile(Wave,reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*2,int32(Channels),int32(Rate));
                        if (!FFileHelper::SaveArrayToFile(Wave,*(FPaths::ProjectSavedDir()/TEXT("RemoteMix.wav")))) return Finish(false);
                    }
                    return Finish((!Audio || Recording) && Events==1 && !Actor->ReloadUntil && Runner.Charge==13 && Runner.SpareCharge==4);
                }
                static bool Sent=false;
                const int32 Index=Step-1;
                if (!Sent)
                {
                    if (Now-Changed<.55 || (bObserver && Other->DesignIndex()!=Index)) return;
                    if (Index==2) Runner.SelectDesign(2);
                    else Key(ShadyportKeys::Get(ShadyportKeys::Slot(Index)),true);
                    Sent=true;
                    Changed=Now;
                    return;
                }
                if (Index!=2) Key(ShadyportKeys::Get(ShadyportKeys::Slot(Index)),false);
                if (Now-Changed<.80) return;
                if (Runner.DesignIndex()!=Index || Other->DesignIndex()!=Index) return;
                // Charges are owner-only. Only the server can inspect both players.
                if (Runner.Charge!=13 || Runner.SpareCharge!=4 ||
                    (bObserver && (Other->Charge!=13 || Other->SpareCharge!=4)))
                {
                    UE_LOG(LogTemp,Error,TEXT("SHADYPORT_VIEW unexpected stock local=%d,%d server_peer=%d,%d"),
                        Runner.Charge,Runner.SpareCharge,Other->Charge,Other->SpareCharge);
                    return Finish(false);
                }
                const bool Equipped=FParse::Param(FCommandLine::Get(),TEXT("ShadyportEquippedTest"));
                if (Equipped)
                {
                    const int32 LocalLimit=ShadyportFps::Magazine(Runner.DesignIndex()); // Accessories do not enlarge it.
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_VIEW kit=%d peer=%d capacity=%d"),int32(Runner.ActiveKit()),
                        int32(Other->ActiveKit()),Runner.Capacity());
                    if (Runner.ActiveKit()!=(bObserver ? 63 : 42) || Other->ActiveKit()!=(bObserver ? 42 : 63) ||
                        Runner.Capacity()!=LocalLimit) return Finish(false);
                }
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_VIEW model=%d main=%d compact=%d remote=%d"),
                    Index+1,Runner.Charge,Runner.SpareCharge,Other->DesignIndex()+1);
                if (!bObserver && FApp::CanEverRender())
                {
                    TInlineComponentArray<UStaticMeshComponent*> Pieces(Other);
                    const auto* Remote=Pieces.FindByPredicate([](UStaticMeshComponent* Item){
                        return Item->GetFName()==TEXT("ShipyardRemote");
                    });
                    if (!Remote || !(*Remote)->GetStaticMesh() || (*Remote)->GetAttachParent()!=Other->GetMesh() ||
                        (*Remote)->GetAttachSocketName()!=TEXT("HandGrip_R") ||
                        !(*Remote)->GetStaticMesh()->GetPathName().StartsWith(Shipyard::Designs[Index].MeshPath()))
                        return Finish(false);
                    if (Equipped)
                    {
                        int32 VisibleParts=0;
                        for (USceneComponent* Child:(*Remote)->GetAttachChildren())
                            if (auto* Part=Cast<UStaticMeshComponent>(Child); Part && Part->GetStaticMesh() &&
                                Part->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Game/Shadyport/Shipyard/Accessories/")) &&
                                Part->IsVisible() && Part->GetCollisionEnabled()==ECollisionEnabled::NoCollision) ++VisibleParts;
                        if (VisibleParts!=3) return Finish(false);
                    }
                }
                Sent=false;
                const auto Name=FString::Printf(TEXT("Remote-%d.png"),Index+1);
                Photo(*Name);
                if (!Motion && Step>Shipyard::Count) Finish(true);
                return;
            }
            if (Now-Changed>10) { Finish(false); return; }
            switch (Step)
            {
            case 0:
                if (GS->Elapsed()<200 || !EquipTestZoneWeapon(Runner,1) || !EquipTestZoneWeapon(Runner,0)) break;
                Changed=Now; ++Step; break;
            case 1:
                if (Runner.Clock()<Runner.EquipUntil) break;
                if (Runner.Ammo()==Runner.Capacity()) { Key(EKeys::LeftMouseButton,true); break; }
                Key(EKeys::LeftMouseButton,false);
                Photo(TEXT("Trail.png")); break;
            case 2:
                if (Now-Changed<.35) break;
                Key(EKeys::RightMouseButton,true);
                Changed=Now; ++Step; break;
            case 3:
                if (Now-Changed>.65 && Runner.Aim>.995f) Photo(TEXT("MK4AView.png"));
                break;
            case 4:
                Key(EKeys::D,true);
                if (Now-Changed>.45 && Runner.Aim>.995f) Photo(TEXT("MovingView.png"));
                break;
            case 5:
                Key(EKeys::D,false); Key(EKeys::RightMouseButton,false);
                if (Runner.Aim<.01f && EquipTestZoneWeapon(Runner,1)) { Changed=Now; ++Step; }
                break;
            case 6:
                if (!Runner.bCompact || Now-Changed<.7) break;
                Key(EKeys::RightMouseButton,true);
                Changed=Now; ++Step; break;
            case 7:
                if (Now-Changed>.65 && Runner.Aim>.995f) Photo(TEXT("PX9SView.png"));
                break;
            case 8:
                Key(EKeys::RightMouseButton,false);
                if (Now-Changed>.4 && Runner.Aim<.005f)
                {
                    if (Runner.DesignIndex()!=1) return Finish(false);
                    if (!EquipTestZoneWeapon(Runner,3)) return Finish(false);
                    Key(EKeys::J,true);
                    Changed=Now; ++Step;
                }
                break;
            case 9:
                if (Now-Changed<.7) break;
                Key(EKeys::J,false);
                // SyncMagazines gives a newly equipped AWX its own full magazine.
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_VIEW AWX design=%d charm=%d ammo=%d/%d"),
                    Runner.DesignIndex(),Runner.Pendant,Runner.Ammo(),Runner.Capacity());
                if (Runner.DesignIndex()!=3 || Runner.Pendant!=1 || Runner.Ammo()!=Runner.Capacity()) return Finish(false);
                Photo(TEXT("AWXView.png"));
                break;
            case 10:
                Key(EKeys::RightMouseButton,true);
                Changed=Now; ++Step; break;
            case 11:
            {
                // The scope looks from the head, the server shoots from the same lens, and the glass has cleared.
                static int32 ZoomStep=0;
                if (ZoomStep==8)
                {
                    if (Runner.Aim>.005f) break;
                    if (Runner.ScopeView() || Runner.LookScale()!=1.f) return Finish(false);
                    Key(EKeys::RightMouseButton,true);
                    ++ZoomStep;
                    Changed=Now;
                    break;
                }
                if (Now-Changed<.8 || Runner.Aim<.999f) break;
                FMinimalViewInfo Lens;
                Runner.CalcCamera(0,Lens);
                const double Off=FVector::Dist(Lens.Location,Runner.FindComponentByClass<UCameraComponent>()->GetComponentLocation());
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_VIEW scope=%d fov=%.1f eye_gap=%.2f look=%.3f"),
                    Runner.ScopeView(),Lens.FOV,Off,Runner.LookScale());
                // The scope has its own sensitivity: it scales the glass and leaves the mouse setting alone.
                const float Mouse=Runner.Sensitivity,Before=Runner.LookScale();
                if (!Runner.AdjustMatchSetting(EShadyportSetting::AdsSensitivity,-1) || Runner.LookScale()!=Before ||
                    !Runner.AdjustMatchSetting(EShadyportSetting::AdsSensitivity,1)) return Finish(false);
                const bool bRaised=Runner.AdjustMatchSetting(EShadyportSetting::ScopeSensitivity,1);
                const float Raised=Runner.LookScale();
                Runner.AdjustMatchSetting(EShadyportSetting::ScopeSensitivity,-1);
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_VIEW scope_sensitivity raised=%d ratio=%.3f back=%.3f mouse=%.3f"),
                    bRaised,Raised/Before,Runner.LookScale()/Before,Runner.Sensitivity);
                if (!bRaised || !FMath::IsNearlyEqual(Raised/Before,1.05f,.001f) || !FMath::IsNearlyEqual(Runner.LookScale(),Before,.0001f) ||
                    Runner.Sensitivity!=Mouse) return Finish(false);
                if (!Runner.ScopeView() || Off>.1) return Finish(false);
                ShadyportSettings::FValues Controls;
                constexpr auto ScopeSetting=EShadyportSetting::ScopeSensitivity;
                if (!Controls.Slide(ScopeSetting,1.f,nullptr) || !Controls.AtLimit(ScopeSetting,1) ||
                    !FMath::IsNearlyEqual(Controls.Fraction(ScopeSetting),1.f) ||
                    !FMath::IsNearlyEqual(Runner.LookScale()/Before,12.5f,.001f) ||
                    Runner.LookScale()<1.f || Runner.Sensitivity!=Mouse || ShadyportSettings::AdsSensitivity()!=1.f ||
                    !ShadyportSettings::SetScopeSensitivity(1.f)) return Finish(false);
                constexpr float Expected[]={30,18,10,10,18,30,30,18};
                const float Target=ZoomStep==9 ? 30.f : Expected[ZoomStep];
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_VIEW ZOOM step=%d fov=%.2f scale=%.4f design=%d"),ZoomStep,Lens.FOV,Before,Runner.DesignIndex());
                if (Runner.DesignIndex()!=3 || FMath::Abs(Lens.FOV-Target)>.1f ||
                    !FMath::IsNearlyEqual(Before,FMath::Tan(FMath::DegreesToRadians(Target*.5f))/FMath::Tan(FMath::DegreesToRadians(47.f)),.001f))
                    return Finish(false);
                if (ZoomStep==7)
                {
                    Key(EKeys::RightMouseButton,false);
                    ++ZoomStep;
                    Changed=Now;
                    break;
                }
                if (ZoomStep<7)
                {
                    const FKey Wheel=(ZoomStep<3 || ZoomStep==6) ? EKeys::MouseScrollUp : EKeys::MouseScrollDown;
                    Key(Wheel,true);
                    Key(Wheel,false);
                    ++ZoomStep;
                    Changed=Now;
                    break;
                }
                Photo(TEXT("AWXScope.png"));
                break;
            }
            case 12:
            {
                static int32 Held=0;
                if (!Held) Held=Runner.Ammo();
                Key(EKeys::LeftMouseButton,Runner.Ammo()==Held);
                if (Runner.Ammo()<Held) Photo(TEXT("AWXScopeShot.png"));
                break;
            }
            case 13:
            {
                // The barrel stays under the lens, standing and crouched, or the tracer would come from above.
                static int32 Pose=0;
                Key(EKeys::LeftMouseButton,false);
                // The single-round AWX drops the scope to reload. Aim again after chambering.
                if (!Pose && (Runner.ReloadUntil || !Runner.Ammo()))
                {
                    Key(EKeys::RightMouseButton,false);
                    break;
                }
                Key(EKeys::RightMouseButton,true);
                if (Now-Changed<1.6 || Runner.Aim<.999f) break;
                FMinimalViewInfo Lens;
                Runner.CalcCamera(0,Lens);
                const double Below=Lens.Location.Z-FShadyportScopeTest::Barrel(Runner).Z;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_VIEW scope_barrel crouched=%d below=%.1f height=%.1f"),int32(Runner.bIsCrouched),Below,
                    Lens.Location.Z-Runner.GetActorLocation().Z+Runner.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
                if (!Runner.ScopeView() || Runner.bIsCrouched!=(Pose>0) || Below<3. || Below>45.) return Finish(false);
                if (!Pose) { Pose=1; Key(EKeys::LeftControl,true); Changed=Now; break; }
                Changed=Now; ++Step; break;
            }
            case 14:
            {
                static int32 Loaded=0;
                if (!Loaded) Loaded=Runner.Ammo();
                Key(EKeys::LeftMouseButton,Runner.Ammo()==Loaded);
                if (Runner.Ammo()<Loaded) Photo(TEXT("AWXScopeLow.png"));
                break;
            }
            case 15:
                Key(EKeys::LeftControl,false);
                Key(EKeys::LeftMouseButton,false);
                Key(EKeys::RightMouseButton,false);
                if (Runner.Aim>.005f) break;
                if (Runner.ScopeView() || Runner.LookScale()!=1.f) return Finish(false);
                Changed=Now; ++Step; break;
            case 16:
                if (Now-Changed>.25)
                {
                    // Key 1 is the rifle slot and would keep AWX, so MK4-A is selected directly.
                    if (!EquipTestZoneWeapon(Runner,0)) return Finish(false);
                    Changed=Now; ++Step;
                }
                break;
            case 17:
                if(Now-Changed<.8) break;
                if(Runner.DesignIndex()!=0) return Finish(false);
                Photo(TEXT("MK4ARest.png"));
                break;
            case 18:
                if (Now-Changed>.25) Finish(true);
                break;
            }
            return;
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportBalcony"))) return TickBalcony(Runner);

        const auto Key=[&](FKey Input,bool bDown)
        {
            if (PC->IsInputKeyDown(Input)!=bDown)
                PC->InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,
                    FInputDeviceId::CreateFromInternalId(0),Input,bDown ? IE_Pressed : IE_Released,
                    bDown ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
        };
        const auto Advance=[&]()
        {
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST step=%d pos=%s carrier=%d hp=%d"),Step,*P.ToString(),GS->Carrier,Runner.HP);
            Changed=Now;
            ++Step;
        };
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportPass")))
        {
            static TWeakObjectPtr<AShadyportCar> Car;
            auto* Mode=World->GetAuthGameMode<AShadyportGameMode>();
            if (!Mode || Now-Changed>18) return Finish(false);
            if (Step==0)
            {
                BuildBalconyPlatform(*World);
                Car=PutTestCar(*World,TestZoneRoad+FVector(2321,0,73));
                if (!Car.IsValid()) return Finish(false);
                Mode->PrepareTrial(1);
                Mode->Trial=0;
                Car->TrialSpeed=0;
                Car->SetActorLocation(TestZoneRoad+FVector(2321,0,73));
                // PrepareTrial stacks every team car on the lane, TestZone practice cars included: clear the throw line.
                int32 Aside=0;
                for (TActorIterator<AShadyportCar> It(World);It;++It)
                    if (*It!=Car.Get()) { It->SetActorLocation(TestZoneRoad+FVector(-3000,1500*++Aside,73)); It->ResetMotion(); }
                Car->bOpen=true;
                Car->OpenAngle=68;
                Runner.StartLife(TestZoneRoad+FVector(910,0,300),FRotator::ZeroRotator);
                PC->SetControlRotation(FRotator::ZeroRotator);
                Advance();
            }
            else if (Step==1 && Runner.HasCase() && Now-Changed>.35)
            {
                Key(ShadyportKeys::Get(EShadyportAction::Pass),true);
                Advance();
            }
            else if (Step==2 && GS->bFlying)
            {
                Key(ShadyportKeys::Get(EShadyportAction::Pass),false);
                Advance();
            }
            else if (Step==3 && GS->Cargo==Car.Get() && !GS->bFlying && GS->Carrier<0 && !Car->bOpen)
            {
                Runner.StartLife(TestZoneRoad+FVector(1965,0,105),FRotator::ZeroRotator);
                Advance();
            }
            else if (Step==4 && Now-Changed>.5)
            {
                Mode->Interact(&Runner,GS->Revision,false);
                Advance();
            }
            else if (Step==5 && Runner.HasCase())
            {
                Key(EKeys::G,true);
                Advance();
            }
            else if (Step==6 && GS->Carrier<0 && !GS->Cargo && !GS->bFlying)
            {
                Key(EKeys::G,false);
                Finish(FVector::Dist2D(GS->Bag,P)<140 && !Car->bOpen);
            }
            return;
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportDuel")))
        {
            AShadyportCharacter* Other=nullptr;
            for (TActorIterator<AShadyportCharacter> It(World);It;++It)
                if (*It!=&Runner && !It->IsBot()) { Other=*It; break; }
            if (Now-Changed>20) return Finish(false);
            if (!Other) return;
            static double NextSample=0;
            if (Now>=NextSample)
            {
                NextSample=Now+1;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST Duel step=%d self=%s other=%s ride=%d carrier=%d hp=%d/%d ammo=%d kos=%d"),
                    Step,*P.ToString(),*Other->GetActorLocation().ToString(),int32(Runner.Ride!=nullptr),
                    GS->Carrier,Runner.HP,Other->HP,Runner.Ammo(),Runner.KOs);
            }
            // Every player is knocked before the elimination.
            static bool bKnockSeen=false;
            if (bObserver)
            {
                if (Step==3 && Runner.Downed()) bKnockSeen=true;
                if (Step==0)
                {
                    const FVector StartOnRoad=TestZoneRoad+FVector(-1700,0,73);
                    if (!PutTestCar(*World,StartOnRoad) || !EquipTestZoneWeapon(*Other,0)) return Finish(false);
                    Other->StartLife(StartOnRoad+FVector(-300,0,32),FRotator::ZeroRotator);
                    Advance();
                }
                else if (Step==1 && Other->Ride && Other->Ride->Speed>350 && Other->Ride->bOpen) Advance();
                else if (Step==2 && !Other->Ride && Now-Changed>1.5)
                {
                    auto* Mode=World->GetAuthGameMode<AShadyportGameMode>();
                    if (!Mode) return Finish(false);
                    Mode->PrepareTrial(1);
                    Mode->Trial=0;
                    Runner.StartLife(TestZoneRoad+FVector(910,0,105),FRotator::ZeroRotator);
                    Other->StartLife(TestZoneRoad+FVector(-420,0,105),FRotator::ZeroRotator);
                    Other->GetController()->SetControlRotation(FRotator::ZeroRotator);
                    CastChecked<APlayerController>(Other->GetController())->ClientSetRotation(FRotator::ZeroRotator,true);
                    Advance();
                }
                else if (Step==3 && bKnockSeen && Runner.Out() && Runner.bRagdoll && GS->Carrier<0 && Other->KOs==1) Advance();
                else if (Step==4 && !Runner.Out() && Runner.HP==100 && FVector::Dist2D(P,TestZoneRoad)>1000)
                    Finish(!Runner.HasCase() && Other->KOs==1);
                return;
            }
            if (Step==0 && FMath::Abs(P.Y-TestZoneRoad.Y)<100 && P.X<-1800 && Now-Start>3.5)
            {
                Key(EKeys::F,true);
                Advance();
            }
            else if (Step==1 && Runner.Ride)
            {
                Key(EKeys::F,false); Key(ShadyportKeys::Get(EShadyportAction::Use),true); Key(EKeys::W,true);
                Advance();
            }
            else if (Step==2 && Runner.Ride && Runner.Ride->bOpen && Runner.Ride->Speed>500)
            {
                Key(EKeys::W,false); Key(ShadyportKeys::Get(EShadyportAction::Use),false); Key(EKeys::SpaceBar,true);
                Advance();
            }
            else if (Step==3 && Runner.Ride && FMath::Abs(Runner.Ride->Speed)<20)
            {
                Key(EKeys::SpaceBar,false); Key(EKeys::F,true);
                Advance();
            }
            else if (Step==4 && !Runner.Ride && FMath::Abs(P.X+420)<80 && Other->HasCase() && Now-Changed>3.5)
            {
                Key(EKeys::F,false);
                FMinimalViewInfo Lens;
                Runner.CalcCamera(0.f,Lens);
                PC->SetControlRotation((Other->GetActorLocation()+FVector(0,0,20)-Lens.Location).Rotation());
                Key(EKeys::LeftMouseButton,true);
                Advance();
            }
            else if (Step==5 && Other->Downed())
            {
                // Aim just above the ground, where the body lies, and keep firing. Bones do not help here:
                // under NullRHI this client never poses them and the host leaves them 33 cm low.
                bKnockSeen=true;
                FMinimalViewInfo Lens;
                Runner.CalcCamera(0.f,Lens);
                PC->SetControlRotation((Other->GetActorLocation()-FVector(0,0,49)-Lens.Location).Rotation());
            }
            else if (Step==5 && bKnockSeen && Runner.KOs==1 && Other->Out() && GS->Carrier<0)
            {
                Key(EKeys::LeftMouseButton,false);
                Advance();
            }
            else if (Step==6 && Other->GetMesh()->IsSimulatingPhysics(TEXT("pelvis"))) Advance();
            else if (Step==7 && !Other->Out() && Other->HP==100)
                Finish(!Other->HasCase() && Runner.KOs==1);
            return;
        }
        Finish(false);
    }
}
#endif
