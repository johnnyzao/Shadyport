#if !UE_BUILD_SHIPPING
#include "ShadyportGame.h"
#include "ShadyportBodyMesh.h"
#include "AnimationRuntime.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

// -ShadyportPoseMotionTest [-PoseShots=<folder>]: with a weapon in hand, both shoulders stay inside
// the range of a human collar in every gait, and fast WASD reversals never spin or snap the body.
struct FShadyportPoseMotionTest
{
    enum EInput : int32 { Still=0, W=1, S=2, A=4, D=8, Sprint=16, Aim=32, Slow=64, Low=128 };
    struct FCase { const TCHAR* Name; int32 Input; };

    static void Drive(AShadyportCharacter& R,int32 Input)
    {
        if (Input&W) R.Forward();
        if (Input&S) R.Backward();
        if (Input&A) R.Left();
        if (Input&D) R.Right();
        if (bool(Input&Sprint)!=R.bShiftHeld) { if (Input&Sprint) R.Run(); else R.Walk(); }
        if (bool(Input&Aim)!=R.bAiming) { if (Input&Aim) R.StartAim(); else R.EndAim(); }
        if (bool(Input&Low)!=bool(R.bIsCrouched)) { if (Input&Low) R.Duck(); else R.Stand(); }
    }

    // Angle between a bone and its rest direction, both seen from the chest.
    static double Strain(const USkeletalMeshComponent& Body,const TCHAR* From,const TCHAR* To)
    {
        const auto& Ref=Body.GetSkeletalMeshAsset()->GetRefSkeleton();
        const auto Bind=[&](const TCHAR* Name)
            { return FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ref.FindBoneIndex(Name)); };
        const auto Live=[&](const TCHAR* Name){ return Body.GetSocketTransform(Name,RTS_Component); };
        const TCHAR* Chest=TEXT("spine_05");
        const FVector Rest=Bind(Chest).GetRotation().UnrotateVector(Bind(To).GetLocation()-Bind(From).GetLocation());
        const FVector Now=Live(Chest).GetRotation().UnrotateVector(Live(To).GetLocation()-Live(From).GetLocation());
        return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Rest.GetSafeNormal(),Now.GetSafeNormal()),-1.,1.)));
    }

    static void Tick(AShadyportCharacter& R)
    {
        static const FCase Cases[]={{TEXT("idle"),Still},{TEXT("run"),W},{TEXT("sprint"),W|Sprint},
            {TEXT("aim"),Aim},{TEXT("aim_fwd"),W|Aim},{TEXT("aim_left"),A|Aim},{TEXT("aim_right"),D|Aim},
            {TEXT("aim_back"),S|Aim},{TEXT("low"),Low},{TEXT("low_walk"),W|Low},{TEXT("reload"),Still}};
        // Alternate keys faster than the body can finish the turn.
        static const FCase Flips[]={{TEXT("flip_ad"),A|(D<<8)},{TEXT("flip_ws"),W|(S<<8)},
            {TEXT("flip_wd"),W|(D<<8)},{TEXT("flip_aim_ad"),A|Aim|((D|Aim)<<8)},{TEXT("flip_aim_ws"),W|Aim|((S|Aim)<<8)},
            {TEXT("flip_sprint_ad"),A|Sprint|((D|Sprint)<<8)}};
        constexpr int32 Poses=UE_ARRAY_COUNT(Cases)*4, Total=Poses+UE_ARRAY_COUNT(Flips);
        static const FVector Start(-14200,-11500,3598);
        static const TCHAR* const Joints[]={TEXT("pelvis"),TEXT("spine_05"),TEXT("clavicle_l"),TEXT("clavicle_r"),
            TEXT("upperarm_l"),TEXT("upperarm_r"),TEXT("thigh_l"),TEXT("thigh_r"),TEXT("calf_l"),TEXT("calf_r")};
        static int32 Step=0, Shot=0, Switches=0, LastClip=-1, YawSign=0, YawTurns=0;
        static double At=-1, Worst[4]={}, LastYaw=0, LastRate=0, MaxRate=0, MaxJerk=0, Travel=0, Snap=0;
        static int32 SnapBone=0;
        static FQuat Last[UE_ARRAY_COUNT(Joints)];
        static bool Passed=true, HasLast=false, Asked=false;
        static TWeakObjectPtr<ACameraActor> Lens;
        static FString Folder;
        auto* PC=Cast<APlayerController>(R.GetController());
        const double Now=R.GetWorld()->GetTimeSeconds();
        if (!PC || Step>Total || Now<2.) return;
        if (At<0)
        {
            FParse::Value(FCommandLine::Get(),TEXT("PoseShots="),Folder);
            auto* Floor=R.GetWorld()->SpawnActor<AActor>();
            auto* Box=NewObject<UBoxComponent>(Floor);
            Floor->SetRootComponent(Box);
            Box->SetBoxExtent(FVector(9000,9000,20));
            Box->SetCollisionProfileName(TEXT("BlockAll"));
            Box->SetWorldLocation(Start-FVector(0,0,118));
            Box->SetMobility(EComponentMobility::Static);
            Box->RegisterComponent();
            auto* Plate=NewObject<UStaticMeshComponent>(Floor);
            Plate->SetupAttachment(Box);
            Plate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Plate->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
            Plate->SetRelativeScale3D(FVector(180,180,.4));
            Plate->RegisterComponent();
            Lens=R.GetWorld()->SpawnActor<ACameraActor>();
            Lens->GetCameraComponent()->SetFieldOfView(32);
            Lens->GetCameraComponent()->bConstrainAspectRatio=false;
        }
        const auto Begin=[&]()
        {
            At=Now;
            Shot=Switches=YawSign=YawTurns=0; LastClip=-1; HasLast=Asked=false;
            LastRate=MaxRate=MaxJerk=Travel=Snap=0;
            for (double& V:Worst) V=0;
            R.SetActorLocationAndRotation(Start,FRotator::ZeroRotator,false,nullptr,ETeleportType::ResetPhysics);
            R.GetCharacterMovement()->StopMovementImmediately();
            PC->SetControlRotation(FRotator::ZeroRotator);
        };
        if (At<0) Begin();
        if (Step==Total)
        {
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s pose_motion"),Passed ? TEXT("PASS") : TEXT("FAIL"));
            ++Step;
            FPlatformMisc::RequestExit(false);
            return;
        }
        auto* Body=CastChecked<UShadyportBodyMesh>(R.GetMesh());
        R.PerspectiveOptions.Mode=ShadyportSettings::EPerspectiveMode::Third;
        R.Utility=0;
        const bool Flip=Step>=Poses;
        const int32 Design=Flip ? 0 : (Step/UE_ARRAY_COUNT(Cases))%2;
        const bool Left=!Flip && Step/UE_ARRAY_COUNT(Cases)>=2;
        R.PerspectiveOptions.ShoulderMode=Left ? ShadyportSettings::EShoulderMode::Left : ShadyportSettings::EShoulderMode::Right;
        if (R.DesignIndex()!=Design) R.SelectDesign(Design);
        const FCase& Case=Flip ? Flips[Step-Poses] : Cases[Step%UE_ARRAY_COUNT(Cases)];
        const double Age=Now-At;
        // Uneven presses catch every phase of the stride. The first second settles the gait.
        const bool Second=Flip && Age>1. && FMath::Frac((Age-1.)/.46)<.5;
        Drive(R,Flip ? (Second ? Case.Input>>8 : Case.Input&255) : Case.Input);

        if (Lens.IsValid())
        {
            static const double Orbit[]={35.,90.,180.,-35.};
            const double Yaw=R.GetActorRotation().Yaw+Orbit[FMath::Min(Shot,3)];
            const FVector Eye=R.GetActorLocation()+FRotator(0,Yaw,0).RotateVector(FVector(430,0,45));
            Lens->SetActorLocationAndRotation(Eye,(R.GetActorLocation()+FVector(0,0,12)-Eye).Rotation());
            if (!Folder.IsEmpty() && PC->GetViewTarget()!=Lens.Get()) PC->SetViewTarget(Lens.Get());
        }
        // The reload starts late enough for the pictures to catch both hands on the weapon.
        if (FCString::Strcmp(Case.Name,TEXT("reload"))==0 && Age>.8 && !Asked)
        {
            Asked=true;
            R.Charge=R.SpareCharge=1;
            R.Reload();
        }
        const double Dt=R.GetWorld()->GetDeltaSeconds();
        if (Age>1.)
        {
            const double Now4[]={Strain(*Body,TEXT("clavicle_l"),TEXT("upperarm_l")),Strain(*Body,TEXT("clavicle_r"),TEXT("upperarm_r")),
                Strain(*Body,TEXT("upperarm_l"),TEXT("lowerarm_l")),Strain(*Body,TEXT("upperarm_r"),TEXT("lowerarm_r"))};
            for (int32 I=0;I<4;++I) Worst[I]=FMath::Max(Worst[I],Now4[I]);
            const double Yaw=Body->VisibleYaw();
            const FQuat Frame(FVector::UpVector,FMath::DegreesToRadians(-Body->FacingOffset()));
            for (int32 I=0;I<UE_ARRAY_COUNT(Joints);++I)
            {
                const FQuat Q=Frame*Body->GetSocketTransform(Joints[I],RTS_Component).GetRotation();
                if (HasLast)
                {
                    const double Step1=FMath::RadiansToDegrees(Q.AngularDistance(Last[I]))/Dt;
                    if (Step1>Snap) { Snap=Step1; SnapBone=I; }
                }
                Last[I]=Q;
            }
            if (HasLast)
            {
                const double Rate=FRotator::NormalizeAxis(Yaw-LastYaw)/Dt;
                MaxRate=FMath::Max(MaxRate,FMath::Abs(Rate));
                MaxJerk=FMath::Max(MaxJerk,FMath::Abs(Rate-LastRate)/Dt);
                Travel+=Rate*Dt;
                LastRate=Rate;
                Switches+=Body->Motion.Clip()!=LastClip;
            }
            LastYaw=Yaw; HasLast=true;
            LastClip=Body->Motion.Clip();
            if (Flip && FParse::Param(FCommandLine::Get(),TEXT("PoseTrace")))
                UE_LOG(LogTemp,Display,TEXT("POSE_TRACE %s t=%.3f key=%d yaw=%.1f rate=%.0f vel=%.0f,%.0f clip=%d"),Case.Name,Age,int32(Second),
                    Yaw,LastRate,R.GetVelocity().X,R.GetVelocity().Y,LastClip);
        }
        if (!Folder.IsEmpty() && Age>1.2+.17*Shot && Shot<(Flip ? 8 : 4))
        {
            FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("%s_d%d%s_%d.png"),Case.Name,Design,Left ? TEXT("_left") : TEXT(""),Shot),false,false);
            ++Shot;
            return;
        }
        if (Age<(Flip ? 4. : 2.2)) return;
        if (FParse::Param(FCommandLine::Get(),TEXT("PoseDump")) && !Flip && !Left && (Case.Input==Aim || Case.Input==Still))
        {
            const auto& Ref=Body->GetSkeletalMeshAsset()->GetRefSkeleton();
            for (int32 I=0;I<Ref.GetNum();++I)
            {
                const FTransform Bone=Body->GetBoneTransform(Ref.GetBoneName(I),RTS_Component);
                const FTransform Bind=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,I);
                const FVector P=Bone.GetLocation(), B=Bind.GetLocation();
                const FQuat Q=Bone.GetRotation(), C=Bind.GetRotation();
                UE_LOG(LogTemp,Display,TEXT("POSE_BONE %s %d %s %d %f %f %f %f %f %f %f %f %f %f %f %f %f %f"),Case.Name,Design,*Ref.GetBoneName(I).ToString(),
                    Ref.GetParentIndex(I),P.X,P.Y,P.Z,Q.X,Q.Y,Q.Z,Q.W,B.X,B.Y,B.Z,C.X,C.Y,C.Z,C.W);
            }
        }
        const bool Ok=Worst[0]<30. && Worst[1]<30. && MaxRate<1000. && FMath::Abs(Travel)<400. && (!Flip || (Snap<2100. && Switches<16 && MaxJerk<20000.));
        Passed&=Ok;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_POSE %s design=%d left=%d collar=%.1f/%.1f arm=%.1f/%.1f yaw_rate=%.0f yaw_accel=%.0f travel=%.0f switches=%d snap=%.0f@%s ok=%d"),
            Case.Name,Design,Left,Worst[0],Worst[1],Worst[2],Worst[3],MaxRate,MaxJerk,Travel,Switches,Snap,Joints[SnapBone],Ok);
        ++Step;
        Begin();
    }
};

namespace ShadyportPoseMotionTest
{
    void Tick(AShadyportCharacter& Runner){ FShadyportPoseMotionTest::Tick(Runner); }
}
#endif
