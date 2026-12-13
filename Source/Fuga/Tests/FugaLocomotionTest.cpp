#include "FugaWalkthrough.h"

#if !UE_BUILD_SHIPPING
#include "FugaGame.h"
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

namespace FugaWalkthrough
{
    void TickLocomotion(AFugaCharacter& Runner,APlayerController& PC,const AFugaGameState& GS)
    {
        UWorld* World=Runner.GetWorld();
        const double Now=World->GetTimeSeconds();
        static int32 Step=0;
        static bool bDone=false, bAirborne=false;
        static double Changed=Now;
        static FVector Entry;
        static UBoxComponent* Roof=nullptr;
        static bool bFloor=false, bSawSlide=false, bSawDive=false, bSawProne=false;
        static double PreviousCamera=0., PreviousSpeed=0., PreviousSample=0., MaxCameraRate=0., MaxGlideAcceleration=0.;
        static bool bWasGliding=false;
        static int32 Contacts=0,RecoverySamples=0;
        static double MaxSupportGap=0.;
        static double MinSole=1000.,MaxSole=-1000.,MinKnee=1000.,MaxKnee=0.,MaxElbow=0.,ShoulderGap=0.;
        static int32 Samples=0, MaxAccelerationStage=0;
        const bool bClientMoves=FParse::Param(FCommandLine::Get(),TEXT("FugaClientLocomotion"));
        const auto NetMode=World->GetNetMode();
        const FVector Start(-14200,-11500,3598);
        if (bDone) return;
        const auto Finish=[&](bool bPass)
        {
            bDone=true;
            if (RecoverySamples)
                UE_LOG(LogTemp,Display,TEXT("FUGA_LOCOMOTION recovery=%d support_gap=%.2f"),RecoverySamples,MaxSupportGap);
            if (Contacts)
                UE_LOG(LogTemp,Display,TEXT("FUGA_LOCOMOTION contacts=%d soles=%.2f..%.2f knees=%.2f..%.2f elbow_max=%.2f shoulder_gap=%.2f"),
                    Contacts,MinSole,MaxSole,MinKnee,MaxKnee,MaxElbow,ShoulderGap);
            UE_LOG(LogTemp,Display,TEXT("FUGA_TEST %s locomotion step=%d age=%.2f pos=%s speed=%.1f slide=%d dive=%d prone=%d crouch=%d height=%.1f"),
                bPass ? TEXT("PASS") : TEXT("FAIL"),Step,Now-Changed,*Runner.GetActorLocation().ToCompactString(),
                Runner.GetVelocity().Size2D(),Runner.Sliding(),Runner.Diving(),Runner.Prone(),Runner.bIsCrouched,
                Runner.GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight());
            if (Step==0 && NetMode!=NM_Standalone)
                UE_LOG(LogTemp,Display,TEXT("FUGA_LOCOMOTION peer slide=%d dive=%d prone=%d"),bSawSlide,bSawDive,bSawProne);
            if (NetMode==NM_Standalone)
                UE_LOG(LogTemp,Display,TEXT("FUGA_LOCOMOTION samples=%d max_camera_rate_cm_s=%.2f max_glide_acceleration_cm_s2=%.2f stage=%d"),
                    Samples,MaxCameraRate,MaxGlideAcceleration,MaxAccelerationStage);
        };
        const auto Key=[&](FKey K,bool bDown)
        {
            if (PC.IsInputKeyDown(K)!=bDown)
                PC.InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                    K,bDown ? IE_Pressed : IE_Released,bDown ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
        };
        const auto Photo=[](const TCHAR* Name)
        {
            if (FParse::Param(FCommandLine::Get(),TEXT("FugaCapture")))
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);
        };
        const auto Next=[&](){ ++Step; Changed=Now; };
        const auto PlaceBox=[&](FVector Centre,FVector Extent)
        {
            auto* Fixture=World->SpawnActor<AActor>();
            auto* Box=NewObject<UBoxComponent>(Fixture);
            Fixture->SetRootComponent(Box);
            Box->SetBoxExtent(Extent);
            Box->SetCollisionProfileName(TEXT("BlockAll"));
            Box->RegisterComponent();
            Box->SetWorldLocation(Centre);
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
            for (TActorIterator<AFugaCharacter> It(World);It;++It)
            {
                if (*It==&Runner || It->IsBot()) continue;
                if (bClientMoves && !bFloor && It->GetController())
                {
                    PlaceBox(Start-FVector(0,0,118),FVector(2600,1600,20));
                    bFloor=true;
                    It->StartLife(Start,FRotator::ZeroRotator);
                }
                bSawSlide|=It->Sliding();
                bSawDive|=It->Diving();
                bSawProne|=It->Prone() && It->bIsCrouched && It->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()<=41.;
                if (bSawSlide && bSawDive && bSawProne && !It->Prone() && !It->bIsCrouched) return Finish(true);
            }
            if (Now-Changed>45.) Finish(false);
            return;
        }
        if (GS.Elapsed()<0 || (NetMode==NM_ListenServer && GS.PlayerArray.Num()<2)) return;

        const double Age=Now-Changed;
        const FVector Position=Runner.GetActorLocation();
        const double Speed=Runner.GetVelocity().Size2D();
        const float Height=Runner.GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
        if (NetMode==NM_Standalone && Step>=2 && Step<=10)
        {
            FMinimalViewInfo View;
            Runner.CalcCamera(0,View);
            const bool bGliding=Runner.Sliding() || Runner.Diving();
            const double SampleTime=Now-PreviousSample;
            if (bGliding && PreviousSample>0. && SampleTime>UE_SMALL_NUMBER)
            {
                ++Samples;
                MaxCameraRate=FMath::Max(MaxCameraRate,FMath::Abs(View.Location.Z-PreviousCamera)/SampleTime);
                const double Acceleration=FMath::Abs(Speed-PreviousSpeed)/SampleTime;
                if (bWasGliding && Acceleration>MaxGlideAcceleration)
                {
                    MaxGlideAcceleration=Acceleration;
                    MaxAccelerationStage=Step;
                }
            }
            PreviousCamera=View.Location.Z;
            PreviousSpeed=Speed;
            PreviousSample=Now;
            bWasGliding=bGliding;
        }
        if (NetMode==NM_Standalone && FApp::CanEverRender() && Step>=3 && Step<=13)
        {
            const double FloorZ=Start.Z-98.;
            const auto HeightOf=[&](FName Name){ return Runner.GetMesh()->GetSocketLocation(Name).Z-FloorZ; };
            const bool bFront=Step==7 && Age>.09 && Age<.24;
            const bool bRest=Step==10 && Age>.45;
            const bool bSide=Step==4 && Age>.09 && Age<.24;
            const bool bRise=Step==13 && Age>.10 && Age<.32;
            if (bFront || bRest || bSide || bRise)
            {
                double Shoe[2]={1000.,1000.};
                for (USceneComponent* Child:Runner.GetMesh()->GetAttachChildren())
                {
                    const auto* Part=Cast<UStaticMeshComponent>(Child);
                    if (!Part || !Part->GetStaticMesh()) continue;
                    const FName Socket=Part->GetAttachSocketName();
                    if (Socket!=TEXT("foot_l") && Socket!=TEXT("foot_r")) continue;
                    const auto Box=Part->GetStaticMesh()->GetBounds().GetBox().TransformBy(Part->GetComponentTransform());
                    const int I=Socket==TEXT("foot_l") ? 0 : 1;
                    Shoe[I]=FMath::Min(Shoe[I],Box.Min.Z-FloorZ);
                }
                if (bRise)
                {
                    ++RecoverySamples;
                    MaxSupportGap=FMath::Max(MaxSupportGap,FMath::Min(Shoe[0],Shoe[1]));
                }
                else
                {
                    ++Contacts;
                    MinSole=FMath::Min3(MinSole,Shoe[0],Shoe[1]);
                    MaxSole=FMath::Max3(MaxSole,Shoe[0],Shoe[1]);
                }
                if (bFront || bRest)
                {
                    MaxKnee=FMath::Max3(MaxKnee,HeightOf(TEXT("calf_l")),HeightOf(TEXT("calf_r")));
                    MinKnee=FMath::Min3(MinKnee,HeightOf(TEXT("calf_l")),HeightOf(TEXT("calf_r")));
                }
                if (bRest) MaxElbow=FMath::Max3(MaxElbow,HeightOf(TEXT("lowerarm_l")),HeightOf(TEXT("lowerarm_r")));
                if (bRest)
                    ShoulderGap=FMath::Max(ShoulderGap,FMath::Abs(HeightOf(TEXT("upperarm_l"))-HeightOf(TEXT("upperarm_r"))));
            }
        }
        if (NetMode==NM_Standalone && FApp::CanEverRender() && Step>=2 && Step<=13)
        {
            // Measure actual joint excursions in mesh space, excluding the actor's travel.
            static const FName Joints[]={TEXT("pelvis"),TEXT("calf_l"),TEXT("calf_r"),TEXT("foot_l"),TEXT("foot_r"),
                TEXT("lowerarm_l"),TEXT("lowerarm_r"),TEXT("hand_l"),TEXT("hand_r"),TEXT("head")};
            static FVector Last[UE_ARRAY_COUNT(Joints)];
            static double Peak=0., PeakAge=0., LastTime=0., Sum=0.;
            static int32 LastStep=0,PeakJoint=0,Count=0;
            if (Step!=LastStep)
            {
                if (Count)
                    UE_LOG(LogTemp,Display,TEXT("FUGA_LOCOMOTION pose=%d peak=%.2f joint=%s age=%.3f mean=%.2f"),
                        LastStep,Peak,*Joints[PeakJoint].ToString(),PeakAge,Sum/Count);
                LastStep=Step;
                Peak=Sum=0.;
                Count=0;
            }
            double Delta=0.;
            for (int32 I=0;I<int32(UE_ARRAY_COUNT(Joints));++I)
            {
                const FVector Current=Runner.GetMesh()->GetSocketLocation(Joints[I])-Position+FVector(0,0,Height);
                const double Change=FVector::Distance(Last[I],Current);
                Last[I]=Current;
                if (LastTime>0. && Change>Peak)
                {
                    Peak=Change;
                    PeakAge=Age;
                    PeakJoint=I;
                }
                Delta=FMath::Max(Delta,Change);
            }
            if (LastTime>0.) { Sum+=Delta; ++Count; }
            LastTime=Now;
            if (Step==13 && Age>.32)
            {
                static bool bLogged=false;
                if (!bLogged)
                {
                    UE_LOG(LogTemp,Display,TEXT("FUGA_LOCOMOTION pose=13 peak=%.2f joint=%s age=%.3f mean=%.2f"),
                        Peak,*Joints[PeakJoint].ToString(),PeakAge,Sum/FMath::Max(Count,1));
                    bLogged=true;
                }
            }

        }
        // A second view at full support makes shoe and knee contact visible beyond the shoulder camera.
        if (NetMode==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("FugaCapture")))
        {
            static double FrontStart=0.;
            static int32 Recorded=-1;
            if (Step==6 || Step==7)
            {
                if (Step==6) FrontStart=Changed;
                const double Time=Now-FrontStart;
                const int32 Frame=FMath::RoundToInt(60.*Time);
                if (Frame!=Recorded && Time<.615)
                {
                    Recorded=Frame;
                    FString Row=FString::Printf(TEXT("%.4f,%.2f,%.2f"),Time,Position.X-Entry.X,Speed);
                    for (FName Bone:{FName("pelvis"),FName("calf_l"),FName("calf_r"),FName("foot_l"),FName("foot_r")})
                    {
                        const FVector P=Runner.GetMesh()->GetSocketLocation(Bone)-FVector(Position.X,Position.Y,Start.Z-98.);
                        Row+=FString::Printf(TEXT(",%.2f,%.2f,%.2f"),P.X,P.Y,P.Z);
                    }
                    UE_LOG(LogTemp,Display,TEXT("FUGA_LOCOMOTION frontal=%s"),*Row);
                }
            }
            static int32 LastCheckpoint=0;
            const auto Checkpoint=[&](int Id,double Time,const TCHAR* Name)
            {
                if (Age>=Time && LastCheckpoint<Id)
                {
                    LastCheckpoint=Id;
                    Photo(Name);
                }
            };
            if (Step==5 && Speed>=650.) Checkpoint(1,.54,TEXT("Locomocao-09-Corrida.png"));
            if (Step==6) Checkpoint(2,.065,TEXT("Locomocao-10-Entrada.png"));
            if (Step==7) Checkpoint(3,.32,TEXT("Locomocao-11-Saida.png"));
            if (Step==10) Checkpoint(4,.10,TEXT("Locomocao-12-Voo.png"));
            if (Step==12) Checkpoint(5,.50,TEXT("Locomocao-13-Rastejo.png"));
            if (Step==13) Checkpoint(6,.22,TEXT("Locomocao-14-Recuperacao.png"));
            if (Step==17) Checkpoint(7,.65,TEXT("Locomocao-15-Recuo.png"));
            if (Step==18) Checkpoint(8,.65,TEXT("Locomocao-16-Lado.png"));
            static ACameraActor* Profile=nullptr;
            static int32 LastPhoto=0;
            const bool bSupportView=(Step==4 || Step==7 || Step==10) && Age>.06 && Age<.31;
            const bool bProfile=bSupportView || (Step==5 && Age>.35 && Age<.67) || Step==12 || Step==13 || Step==17 || Step==18;
            if (bProfile)
            {
                if (!Profile)
                {
                    Profile=World->SpawnActor<ACameraActor>();
                    Profile->GetCameraComponent()->SetFieldOfView(49.f);
                    Profile->GetCameraComponent()->bConstrainAspectRatio=false;
                }
                const FVector Centre(Position.X,Position.Y,Start.Z-98.+(Step==10 || Step==12 ? 32. : Step==5 ? 90. : 59.));
                const FVector Offset=Step==18 ? FVector(440.,50.,5.) : Step==4 ? FVector(360.,50.,5.) :
                    FVector(0.,Step==5 || Step==13 || Step==17 ? 450. : 360.,5.);
                Profile->SetActorLocationAndRotation(Centre+Offset,(-Offset).Rotation());
                if (PC.GetViewTarget()!=Profile) PC.SetViewTarget(Profile);
                if (bSupportView && Age>.19 && LastPhoto!=Step)
                {
                    LastPhoto=Step;
                    Photo(Step==4 ? TEXT("Locomocao-06-Anca.png") : Step==7 ? TEXT("Locomocao-07-Joelhos.png") : TEXT("Locomocao-08-Apoio.png"));
                }
            }
            else if (Profile && PC.GetViewTarget()==Profile) PC.SetViewTarget(&Runner);
        }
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
                if (NetMode==NM_ListenServer)
                    for (TActorIterator<AFugaCharacter> It(World);It;++It)
                        if (*It!=&Runner && !It->IsBot() && It->GetController())
                            It->StartLife(Start+FVector(0,450,0),FRotator::ZeroRotator);
            }
            PC.SetControlRotation(FRotator::ZeroRotator);
            return Next();
        }
        case 1:
            if (!Runner.GetCharacterMovement()->IsMovingOnGround() || Age<.25) return;
            Photo(TEXT("Locomocao-01-EmPe.png"));
            Key(EKeys::A,true);
            Key(EKeys::LeftShift,true);
            return Next();
        case 2:
            if (Speed<675.) return;
            Entry=Position;
            Key(EKeys::LeftControl,true);
            return Next();
        case 3:
            if (!Runner.Sliding() || Age<.16) return;
            if (!FMath::IsNearlyEqual(Height,FugaLocomotion::CrouchHalfHeight,.5f) || Entry.Y-Position.Y<45.) return Finish(false);
            Photo(TEXT("Locomocao-02-Lateral.png"));
            Key(EKeys::A,false);
            Key(EKeys::LeftShift,false);
            Key(EKeys::LeftControl,false);
            return Next();
        case 4:
            if (Runner.Sliding() || Runner.bIsCrouched || Speed>10. || Age<.45) return;
            Key(EKeys::W,true);
            Key(EKeys::LeftShift,true);
            return Next();
        case 5:
            if (Speed<675. || (NetMode==NM_Standalone && Age<.78)) return;
            Entry=Position;
            Key(EKeys::LeftControl,true);
            return Next();
        case 6:
            if (!Runner.Sliding() || Age<.16) return;
            if (Position.X-Entry.X<45.) return Finish(false);
            Photo(TEXT("Locomocao-03-Frontal.png"));
            Key(EKeys::W,false);
            Key(EKeys::LeftShift,false);
            Key(EKeys::LeftControl,false);
            return Next();
        case 7:
            if (Runner.Sliding() || Runner.bIsCrouched || Speed>10. || Age<.45) return;
            Key(EKeys::W,true);
            Key(EKeys::LeftShift,true);
            return Next();
        case 8:
            if (Speed<675.) return;
            Entry=Position;
            Key(EKeys::N,true);
            return Next();
        case 9:
            Key(EKeys::N,false);
            bAirborne|=Runner.GetCharacterMovement()->IsFalling() && Runner.Diving();
            if (Age<.12) return;
            if (!bAirborne || !Runner.Diving() || Position.X-Entry.X<45.) return Finish(false);
            Photo(TEXT("Locomocao-04-Mergulho.png"));
            Key(EKeys::W,false);
            Key(EKeys::LeftShift,false);
            return Next();
        case 10:
            if (!Runner.Prone() || Speed>10. || Age<.85) return;
            if (!FMath::IsNearlyEqual(Height,FugaLocomotion::ProneHalfHeight,.5f)) return Finish(false);
            Photo(TEXT("Locomocao-05-Deitado.png"));
            if (bClientMoves)
            {
                Key(EKeys::LeftControl,true);
                Step=14;
                Changed=Now;
                return;
            }
            Roof=PlaceBox(Position+FVector(0,0,80),FVector(100,120,20));
            Key(EKeys::LeftControl,true);
            return Next();
        case 11:
            Key(EKeys::LeftControl,false);
            if (Age<.18) return;
            if (!Runner.Prone()) return Finish(false);
            Entry=Position;
            Key(EKeys::W,true);
            return Next();
        case 12:
            if (Runner.Prone())
            {
                if (Speed>FugaLocomotion::CrawlSpeed+4.) return Finish(false);
                return;
            }
            if (Position.X-Entry.X<110. || !FMath::IsNearlyEqual(Height,FugaLocomotion::CrouchHalfHeight,.5f)) return Finish(false);
            Key(EKeys::W,false);
            // Remove the visible surface as well as the collision before returning under it.
            Roof->GetOwner()->Destroy();
            Roof=nullptr;
            Key(EKeys::LeftControl,true);
            return Next();
        case 13:
            Key(EKeys::LeftControl,false);
            if (Age>.35)
            {
                const bool bContinuous=NetMode!=NM_Standalone || (Samples>=40 && MaxCameraRate<1450. && MaxGlideAcceleration<6500.);
                const bool bSupported=NetMode!=NM_Standalone || !FApp::CanEverRender() ||
                    (Contacts>=15 && MinSole>=-1. && MaxSole<3. && MinKnee>=5. && MaxKnee<14. &&
                        MaxElbow>0. && MaxElbow<12. && ShoulderGap<4. && RecoverySamples>=4 && MaxSupportGap<3.);
                if (Runner.bIsCrouched || Runner.Prone() || Height<=90. || !bContinuous || !bSupported) return Finish(false);
                if (NetMode!=NM_Standalone || !FApp::CanEverRender()) return Finish(true);
                Key(EKeys::LeftControl,true);
                Step=16;
                Changed=Now;
                return;
            }
            return;
        case 14:
            Key(EKeys::LeftControl,false);
            if (Runner.Prone() || Runner.Diving()) return;
            if (!Runner.bIsCrouched) return Finish(Height>90.);
            Key(EKeys::LeftControl,true);
            return Next();
        case 15:
            Key(EKeys::LeftControl,false);
            if (!Runner.bIsCrouched) return Finish(Height>90.);
            return;
        case 16:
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
            UE_LOG(LogTemp,Display,TEXT("FUGA_LOCOMOTION crouch=%d aligned=%d/%d min_width=%.2f"),Step,Aligned,Swings,MinWidth);
            if (Swings<5 || Aligned<.85*Swings || MinWidth<10.) return Finish(false);
            Swings=Aligned=0;
            MinWidth=1000.;
            Key(Step==17 ? EKeys::S : EKeys::D,false);
            if (Step==17) Key(EKeys::D,true);
            else Key(EKeys::LeftControl,false);
            return Next();
        }
        case 19:
            if (Age<=.4) return;
            if (Runner.bIsCrouched || Speed>=10.) return Finish(false);
            Key(EKeys::D,true);
            Key(EKeys::LeftShift,true);
            return Next();
        case 20:
            if (Speed<675.) return;
            Entry=Position;
            Key(EKeys::LeftControl,true);
            return Next();
        case 21:
            if (Age<.28) return;
            if (!Runner.Sliding() || Position.Y-Entry.Y<90.) return Finish(false);
            {
                const double Hip=Runner.GetMesh()->GetSocketLocation(TEXT("pelvis")).Z-(Start.Z-98.);
                UE_LOG(LogTemp,Display,TEXT("FUGA_LOCOMOTION right_slide distance=%.2f hip=%.2f"),Position.Y-Entry.Y,Hip);
                if (Hip<10. || Hip>30.) return Finish(false);
            }
            Photo(TEXT("Locomocao-17-Direita.png"));
            Key(EKeys::D,false);
            Key(EKeys::LeftShift,false);
            Key(EKeys::LeftControl,false);
            return Next();
        case 22:
            if (Age>.75) return Finish(!Runner.Sliding() && !Runner.bIsCrouched && Speed<10.);
            return;
        }
    }
}
#endif
