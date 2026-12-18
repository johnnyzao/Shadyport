#include "ShadyportWalkthrough.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportStreet.h"
#include "ShadyportBodyMesh.h"
#include "ShadyportSoles.h"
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
        static bool bFloor=false, bSawSlide=false;
        static double PreviousCamera=0., PreviousSpeed=0., PreviousSample=0., MaxCameraRate=0., MaxGlideAcceleration=0.;
        static bool bWasGliding=false;
        static int32 Contacts=0,FrontContacts=0;
        static double MaxFrontError=0.;
        static double MinSole=1000.,MaxSole=-1000.,MinKnee=1000.,MaxKnee=0.;
        static int32 Samples=0, MaxAccelerationStage=0;
        const bool bClientMoves=FParse::Param(FCommandLine::Get(),TEXT("ShadyportClientLocomotion"));
        const auto NetMode=World->GetNetMode();
        const FVector Start(-14200,-11500,3598);
        if (bDone) return;
        const auto Finish=[&](bool bPass)
        {
            bDone=true;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOCOMOTION frontal_samples=%d sole_error=%.3f"),FrontContacts,MaxFrontError);
            if (Contacts)
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOCOMOTION contacts=%d soles=%.2f..%.2f knees=%.2f..%.2f"),
                    Contacts,MinSole,MaxSole,MinKnee,MaxKnee);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s locomotion step=%d age=%.2f pos=%s speed=%.1f slide=%d crouch=%d height=%.1f"),
                bPass ? TEXT("PASS") : TEXT("FAIL"),Step,Now-Changed,*Runner.GetActorLocation().ToCompactString(),
                Runner.GetVelocity().Size2D(),Runner.Sliding(),Runner.bIsCrouched,
                Runner.GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight());
            if (Step==0 && NetMode!=NM_Standalone)
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOCOMOTION peer slide=%d"),bSawSlide);
            if (NetMode==NM_Standalone)
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOCOMOTION samples=%d max_camera_rate_cm_s=%.2f max_glide_acceleration_cm_s2=%.2f stage=%d"),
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
                bSawSlide|=It->Sliding();
                if (bSawSlide && !It->Sliding() && !It->bIsCrouched) return Finish(true);
            }
            if (Now-Changed>45.) Finish(false);
            return;
        }
        if (GS.Elapsed()<0 || (NetMode==NM_ListenServer && GS.PlayerArray.Num()<2)) return;

        const double Age=Now-Changed;
        const FVector Position=Runner.GetActorLocation();
        const double Speed=Runner.GetVelocity().Size2D();
        const float Height=Runner.GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
        if (NetMode==NM_Standalone && Step>=2 && Step<=8)
        {
            FMinimalViewInfo View;
            Runner.CalcCamera(0,View);
            const bool bGliding=Runner.Sliding();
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
        if (NetMode==NM_Standalone && bPoseTest && Step>=3 && Step<=8)
        {
            const double FloorZ=Start.Z-98.;
            const auto HeightOf=[&](FName Name){ return Runner.GetMesh()->GetSocketLocation(Name).Z-FloorZ; };
            const bool bFront=Step==7 && Age>.09 && Age<.24;
            const bool bSide=Step==4 && Age>.09 && Age<.24;
            if (bFront || bSide)
            {
                double Shoe[2]={1000.,1000.};
                const auto* Skin=Runner.GetMesh();
                const auto* Mesh=Skin->GetSkeletalMeshAsset();
                if (!Mesh || Mesh->GetOutermost()->GetName()!=ShadyportStreet::Driver) return Finish(false);
                for (int I=0;I<2;++I)
                {
                    const FName Bone=I==0 ? TEXT("foot_l") : TEXT("foot_r");
                    const int32 Index=Skin->GetBoneIndex(Bone);
                    if (Index==INDEX_NONE) return Finish(false);
                    const auto Bind=FAnimationRuntime::GetComponentSpaceTransformRefPose(Mesh->GetRefSkeleton(),Index);
                    const auto WorldFoot=Skin->GetSocketTransform(Bone);
                    for (const FVector& P:ShadyportSoles::ForFoot(I))
                        Shoe[I]=FMath::Min(Shoe[I],WorldFoot.TransformPosition(Bind.InverseTransformPosition(P)).Z-FloorZ);
                }
                ++Contacts;
                MinSole=FMath::Min3(MinSole,Shoe[0],Shoe[1]);
                if (bSide) MaxSole=FMath::Max3(MaxSole,Shoe[0],Shoe[1]);
                // The approved frontal slides on the knees. Both toes lift off the floor.
                // Compare the sole heights to Gesto 11 at the rendered frame instead.
                if (bFront)
                {
                    const auto& Player=CastChecked<UShadyportBodyMesh>(Skin)->Motion;
                    if (Player.Clip()!=Gesto11::FrontSlide) return Finish(false);
                    const double Frame=Player.Seconds()*60.;
                    if (Frame>=28. && Frame<=38.)
                    {
                        static constexpr double Sole[][2]={{4.59,4.53},{4.22,4.57},{4.13,4.85},{4.11,5.03},{3.75,4.74},{2.76,3.23}};
                        const double T=(Frame-28.)*.5;
                        const int32 J=FMath::Min(4,FMath::FloorToInt(T));
                        for (int I=0;I<2;++I)
                            MaxFrontError=FMath::Max(MaxFrontError,FMath::Abs(Shoe[I]-FMath::Lerp(Sole[J][I],Sole[J+1][I],T-J)));
                        ++FrontContacts;
                    }
                }
                if (bFront)
                {
                    MaxKnee=FMath::Max3(MaxKnee,HeightOf(TEXT("calf_l")),HeightOf(TEXT("calf_r")));
                    MinKnee=FMath::Min3(MinKnee,HeightOf(TEXT("calf_l")),HeightOf(TEXT("calf_r")));
                }
            }
        }
        if (NetMode==NM_Standalone && bPoseTest && Step>=2 && Step<=8)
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
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOCOMOTION pose=%d peak=%.2f joint=%s age=%.3f mean=%.2f"),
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
            if (Step==8 && Age>.32)
            {
                static bool bLogged=false;
                if (!bLogged)
                {
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOCOMOTION pose=8 peak=%.2f joint=%s age=%.3f mean=%.2f"),
                        Peak,*Joints[PeakJoint].ToString(),PeakAge,Sum/FMath::Max(Count,1));
                    bLogged=true;
                }
            }

        }
        // Optional video evidence. Run at a fixed 60 Hz and sample every other frame.
        // Exit separately so a capture can never report a passing locomotion suite.
        if (Step==5 && NetMode==NM_Standalone && FApp::CanEverRender() &&
            FParse::Param(FCommandLine::Get(),TEXT("ShadyportSprintCapture")))
        {
            static ACameraActor* Follow=nullptr;
            static int32 Frame=0;
            FString Folder;
            if (!FParse::Value(FCommandLine::Get(),TEXT("LocomotionShots="),Folder) || Folder.IsEmpty())
                return Finish(false);
            if (!Follow)
            {
                Follow=World->SpawnActor<ACameraActor>();
                Follow->GetCameraComponent()->SetFieldOfView(49.f);
                Follow->GetCameraComponent()->bConstrainAspectRatio=false;
                PC.SetViewTarget(Follow);
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SPRINT mesh=%s"),*GetPathNameSafe(Runner.GetMesh()->GetSkeletalMeshAsset()));
            }
            const FVector Centre(Position.X,Position.Y,Start.Z-8.);
            const double Progress=FMath::SmoothStep(0.,2.,Age-.25);
            const FVector Offset=FRotator(0.,35.+110.*Progress,0.).RotateVector(FVector(430.,0.,12.));
            Follow->SetActorLocationAndRotation(Centre+Offset,(-Offset).Rotation());
            if (Age>=.25 && Frame<60 && Age+.001>=.25+Frame/30.)
            {
                FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("Sprint-%03d.png"),Frame),false,false);
                ++Frame;
            }
            if (Age>2.3)
            {
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SPRINT frames=%d speed=%.1f"),Frame,Speed);
                FPlatformMisc::RequestExit(false);
            }
            return;
        }
        // A second view at full support makes shoe and knee contact visible beyond the shoulder camera.
        if (NetMode==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("ShadyportCapture")))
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
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOCOMOTION frontal=%s"),*Row);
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
            if (Step==17) Checkpoint(7,.65,TEXT("Locomocao-15-Recuo.png"));
            if (Step==18) Checkpoint(8,.65,TEXT("Locomocao-16-Lado.png"));
            static ACameraActor* Profile=nullptr;
            static int32 LastPhoto=0;
            const bool bSupportView=(Step==4 || Step==7) && Age>.06 && Age<.31;
            const bool bProfile=bSupportView || (Step==5 && Age>.35 && Age<.67) || Step==17 || Step==18;
            if (bProfile)
            {
                if (!Profile)
                {
                    Profile=World->SpawnActor<ACameraActor>();
                    Profile->GetCameraComponent()->SetFieldOfView(49.f);
                    Profile->GetCameraComponent()->bConstrainAspectRatio=false;
                }
                const FVector Centre(Position.X,Position.Y,Start.Z-98.+(Step==5 ? 90. : 59.));
                const FVector Offset=Step==18 ? FVector(440.,50.,5.) : Step==4 ? FVector(360.,50.,5.) :
                    FVector(0.,Step==5 || Step==17 ? 450. : 360.,5.);
                Profile->SetActorLocationAndRotation(Centre+Offset,(-Offset).Rotation());
                if (PC.GetViewTarget()!=Profile) PC.SetViewTarget(Profile);
                if (bSupportView && Age>.19 && LastPhoto!=Step)
                {
                    LastPhoto=Step;
                    Photo(Step==4 ? TEXT("Locomocao-06-Anca.png") : TEXT("Locomocao-07-Joelhos.png"));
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
            Photo(TEXT("Locomocao-01-EmPe.png"));
            Key(EKeys::A,true);
            Key(EKeys::LeftShift,true);
            return Next();
        case 2:
            if (Speed<675.) return;
            Entry=Position;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOCOMOTION entry=%d body=%.1f view=%.1f travel=%.1f"),
                Step,Runner.GetActorRotation().Yaw,PC.GetControlRotation().Yaw,Runner.GetVelocity().Rotation().Yaw);
            Key(EKeys::LeftControl,true);
            return Next();
        case 3:
            if (!Runner.Sliding() || Age<(NetMode==NM_Standalone ? .28 : .16)) return;
            if (!FMath::IsNearlyEqual(Height,ShadyportLocomotion::CrouchHalfHeight,.5f) || Entry.Y-Position.Y<45.) return Finish(false);
            if (NetMode==NM_Standalone)
            {
                const double Hip=Runner.GetMesh()->GetSocketLocation(TEXT("pelvis")).Z-(Start.Z-98.);
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOCOMOTION left_slide distance=%.2f hip=%.2f"),Entry.Y-Position.Y,Hip);
                if (Hip<10. || Hip>30.) return Finish(false);
            }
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
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOCOMOTION entry=%d body=%.1f view=%.1f travel=%.1f"),
                Step,Runner.GetActorRotation().Yaw,PC.GetControlRotation().Yaw,Runner.GetVelocity().Rotation().Yaw);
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
            Entry=Position;
            Key(EKeys::LeftShift,true);
            Key(EKeys::LeftControl,true);
            return Next();
        case 8:
            if (Runner.Sliding() || Speed>1. || FVector::Dist2D(Position,Entry)>1.) return Finish(false);
            if (Age<.55) return;
            if (!Runner.bIsCrouched || !FMath::IsNearlyEqual(Height,ShadyportLocomotion::CrouchHalfHeight,.5f)) return Finish(false);
            Key(EKeys::LeftShift,false);
            return Next();
        case 9:
            Key(EKeys::LeftControl,false);
            if (Age>.35)
            {
                const bool bContinuous=NetMode!=NM_Standalone || (Samples>=40 && MaxCameraRate<1450. && MaxGlideAcceleration<6500.);
                const bool bSupported=NetMode!=NM_Standalone || !bPoseTest ||
                    (Contacts>=15 && FrontContacts>=3 && MaxFrontError<.8 && MinSole>=-1. && MaxSole<3. && MinKnee>=5. && MaxKnee<14.);
                if (Runner.bIsCrouched || Height<=90. || !bContinuous || !bSupported) return Finish(false);
                if (NetMode!=NM_Standalone || !bPoseTest) return Finish(true);
                Key(EKeys::LeftControl,true);
                Step=16;
                Changed=Now;
                return;
            }
            return;
        case 16:
            if (Runner.Sliding() || Speed>1. || FVector::Dist2D(Position,Entry)>1.) return Finish(false);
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
            if (Age<=.4) return;
            if (Runner.bIsCrouched || Speed>=10.) return Finish(false);
            Key(EKeys::D,true);
            Key(EKeys::LeftShift,true);
            return Next();
        case 20:
            if (Speed<675.) return;
            Entry=Position;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOCOMOTION entry=%d body=%.1f view=%.1f travel=%.1f"),
                Step,Runner.GetActorRotation().Yaw,PC.GetControlRotation().Yaw,Runner.GetVelocity().Rotation().Yaw);
            Key(EKeys::LeftControl,true);
            return Next();
        case 21:
            if (Age<.28) return;
            if (!Runner.Sliding() || Position.Y-Entry.Y<90.) return Finish(false);
            {
                const double Hip=Runner.GetMesh()->GetSocketLocation(TEXT("pelvis")).Z-(Start.Z-98.);
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOCOMOTION right_slide distance=%.2f hip=%.2f"),Position.Y-Entry.Y,Hip);
                if (Hip<10. || Hip>30.) return Finish(false);
            }
            Photo(TEXT("Locomocao-17-Direita.png"));
            Key(EKeys::D,false);
            Key(EKeys::LeftShift,false);
            Key(EKeys::LeftControl,false);
            return Next();
        case 22:
            if (Age<=.75) return;
            if (Runner.Sliding() || Runner.bIsCrouched || Speed>=10.) return Finish(false);
            // Separate keys: Ctrl only crouches and the slide key only slides.
            ShadyportKeys::Set(EShadyportAction::Slide,EKeys::ThumbMouseButton2);
            return Next();
        case 23:
            // Keys held while the pawn rebuilds its mappings are ignored until released.
            if (Age<.2) return;
            Key(EKeys::A,true);
            Key(EKeys::LeftShift,true);
            return Next();
        case 24:
            if (Speed<675.) return;
            Key(EKeys::LeftControl,true);
            return Next();
        case 25:
            if (Runner.Sliding()) return Finish(false);
            if (Age<.3) return;
            if (!Runner.bIsCrouched) return Finish(false);
            Key(EKeys::LeftControl,false);
            return Next();
        case 26:
            if (Runner.bIsCrouched || Speed<675. || Age<.3) return;
            Entry=Position;
            Key(EKeys::ThumbMouseButton2,true);
            return Next();
        case 27:
            if (Age<.16) return;
            if (!Runner.Sliding() || Entry.Y-Position.Y<45.) return Finish(false);
            Key(EKeys::A,false);
            Key(EKeys::LeftShift,false);
            return Next();
        case 28:
            // The slide button is still held: it must not keep the runner crouched.
            if (Age<1.2) return;
            Key(EKeys::ThumbMouseButton2,false);
            ShadyportKeys::Reset();
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOCOMOTION separate_keys crouched=%d sliding=%d"),Runner.bIsCrouched,Runner.Sliding());
            if (Runner.Sliding() || Runner.bIsCrouched || Speed>=10.) return Finish(false);
            if (!FParse::Param(FCommandLine::Get(),TEXT("ShadyportFreeHandsTest"))) return Finish(true);
            Step=33;
            Changed=Now;
            return;
        case 33:
            // Reset rebuilds the mappings and discards keys already held.
            if (Age<.2) return;
            Key(EKeys::W,true);
            Step=29;
            Changed=Now;
            return;
        case 29:
            if (Age<.8) return;
            if (CastChecked<UShadyportBodyMesh>(Runner.GetMesh())->Motion.Clip()!=Gesto11::Run) return Finish(false);
            Key(EKeys::SpaceBar,true);
            return Next();
        case 30:
            if (Age<.25) return;
            Key(EKeys::SpaceBar,false);
            if (!Runner.GetCharacterMovement()->IsFalling() ||
                CastChecked<UShadyportBodyMesh>(Runner.GetMesh())->Motion.Clip()!=Gesto11::RunningJump) return Finish(false);
            Photo(TEXT("Locomocao-18-Salto.png"));
            return Next();
        case 31:
            if (!Runner.GetCharacterMovement()->IsMovingOnGround() || Age<1.85) return;
            if (CastChecked<UShadyportBodyMesh>(Runner.GetMesh())->Motion.Clip()!=Gesto11::Run) return Finish(false);
            Key(EKeys::W,false);
            Key(EKeys::S,true);
            return Next();
        case 32:
            if (Age<.85) return;
            Key(EKeys::S,false);
            // Outside the sights the body turns to its path, so a reversal ends running forwards.
            return Finish(CastChecked<UShadyportBodyMesh>(Runner.GetMesh())->Motion.Clip()==Gesto11::Run);
        }
    }
}
#endif
