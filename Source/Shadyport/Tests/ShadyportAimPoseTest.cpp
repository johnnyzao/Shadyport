#if !UE_BUILD_SHIPPING
#include "ShadyportGame.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

// -ShadyportAimPoseTest [-AimShots=<folder>]: the held barrel follows the view pitch in the
// shoulder view and every streak starts at the barrel the local player sees. Add -AimLeft for the left shoulder.
struct FShadyportAimPoseTest
{
    static void Tick(AShadyportCharacter& Runner)
    {
        static const float Pitches[]={0.f,-60.f,40.f};
        static const uint8 Designs[]={0,1};
        constexpr int32 Count=UE_ARRAY_COUNT(Designs)*2*UE_ARRAY_COUNT(Pitches);
        static int32 Step=0;
        static int32 Phase=0;
        static bool Passed=true;
        static double At=-1;
        static float Yaw=0;
        auto* PC=Cast<APlayerController>(Runner.GetController());
        const double Now=Runner.GetWorld()->GetTimeSeconds();
        if (!PC || Step>Count) return;
        // -AimLeft repeats every check over the left shoulder, with the mirrored left-handed hold.
        static const bool bLeft=FParse::Param(FCommandLine::Get(),TEXT("AimLeft"));
        if (bLeft) Runner.PerspectiveOptions.ShoulderMode=ShadyportSettings::EShoulderMode::Left;
        if (At<0) { At=Now+2.; Yaw=PC->GetControlRotation().Yaw; }
        const int32 Index=FMath::Min(Step,Count-1);
        const int32 Design=Designs[Index/(2*UE_ARRAY_COUNT(Pitches))];
        const bool First=(Index/UE_ARRAY_COUNT(Pitches))%2!=0;
        const float Pitch=Pitches[Index%UE_ARRAY_COUNT(Pitches)];
        if (Step<Count)
        {
            Runner.Utility=0;
            if (Runner.DesignIndex()!=Design) Runner.SelectDesign(Design);
            Runner.PerspectiveOptions.Mode=First ? ShadyportSettings::EPerspectiveMode::First : ShadyportSettings::EPerspectiveMode::Third;
            // The relaxed third-person carry is intentionally low. Request the actual aim state.
            if (!First && !Runner.bAiming) Runner.StartAim();
            if (First && Runner.bAiming) Runner.EndAim();
            PC->SetControlRotation(FRotator(Pitch,Yaw,0));
        }
        if (Step==Count)
        {
            // Moving trials in the shoulder view: strafe while firing, then sprint with the trigger held.
            static int32 Trial=0;
            static double TrialStart=-1;
            static double SprintStart=0;
            const FRotator View(0,Yaw,0);
            const FVector Side=-FRotationMatrix(View).GetUnitAxis(EAxis::Y);
            Runner.PerspectiveOptions.Mode=ShadyportSettings::EPerspectiveMode::Third;
            if (TrialStart<0)
            {
                // Give every city spawn the same unobstructed stride, as in the locomotion test.
                const FVector Start(-14200,-11500,3598);
                auto* Floor=Runner.GetWorld()->SpawnActor<AActor>();
                auto* Box=NewObject<UBoxComponent>(Floor);
                Floor->SetRootComponent(Box);
                Box->SetBoxExtent(FVector(3000,3000,20));
                Box->SetCollisionProfileName(TEXT("BlockAll"));
                Box->SetWorldLocation(Start-FVector(0,0,118));
                Box->SetMobility(EComponentMobility::Static);
                Box->RegisterComponent();
                Runner.SetActorLocationAndRotation(Start,View,false,nullptr,ETeleportType::ResetPhysics);
                if (Runner.DesignIndex()!=0) Runner.SelectDesign(0);
                PC->SetControlRotation(View);
                TrialStart=Now+1.;
                return;
            }
            if (Now<TrialStart) return;
            if (Trial<2 || (Trial==2 && Now-SprintStart<1.)) Runner.Left();
            if (Trial==0)
            {
                Runner.Walk();
                if (!Runner.bFiring) Runner.StartFire();
                if (Now-TrialStart<1.2) return;
                const FVector Barrel=Runner.OuterProp->GetForwardVector();
                const double Level=FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Barrel.Z,-1.,1.)));
                const double Facing=FVector::DotProduct(Barrel.GetSafeNormal2D(),View.Vector());
                const bool Ok=Runner.GetVelocity().Size2D()>85. && Now-Runner.LastShotAt<.3 && FMath::Abs(Level)<6. && Facing>.93;
                Passed&=Ok;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_AIM_STRAFE speed=%.0f shot_age=%.2f level=%.1f facing=%.3f ok=%d"),
                    Runner.GetVelocity().Size2D(),Now-Runner.LastShotAt,Level,Facing,Ok);
                FString Folder;
                if (FParse::Value(FCommandLine::Get(),TEXT("AimShots="),Folder))
                    FScreenshotRequest::RequestScreenshot(Folder/TEXT("strafe_fire.png"),false,false);
                Trial=1;
                SprintStart=Now;
                Runner.Run();
                return;
            }
            if (Trial==1)
            {
                // The trigger stays down: the sprint must release it and turn the body to the path.
                Runner.StartFire();
                // Sample before reaching the garage wall, while the feet still travel.
                static int32 Sample=0;
                static double MinFree=1000.,MaxFree=-1000.,MinCarry=1000.,MaxCarry=-1000.;
                static int32 Strides=0;
                if (Now-SprintStart>.36 && Runner.GetVelocity().Size2D()>650.)
                {
                    auto* Rig=Runner.GetMesh();
                    const auto Hand=[&](FName Name) {
                        return Rig->GetSocketTransform(Name,RTS_Component).GetLocation()-
                            Rig->GetSocketTransform(TEXT("pelvis"),RTS_Component).GetLocation();
                    };
                    const FVector Free=Hand(bLeft ? TEXT("hand_r") : TEXT("hand_l"));
                    const FVector Carry=Hand(bLeft ? TEXT("hand_l") : TEXT("hand_r"));
                    MinFree=FMath::Min(MinFree,Free.Y);
                    MaxFree=FMath::Max(MaxFree,Free.Y);
                    MinCarry=FMath::Min(MinCarry,Carry.Y);
                    MaxCarry=FMath::Max(MaxCarry,Carry.Y);
                    // The lowered weapon swings with the arm (approved 17 Dec 2026): the hand peaks about 21 cm above
                    // the pelvis in the sprint. The barrel still points down.
                    Passed&=Carry.Z<25. && Runner.OuterProp->GetForwardVector().Z<-.9;
                    ++Strides;
                }
                if (Sample<5 && Now-SprintStart>.32+.1*Sample && Runner.GetVelocity().Size2D()>620.)
                {
                    auto* Body=Runner.GetMesh();
                    const FVector Base=Body->GetSocketTransform(TEXT("pelvis"),RTS_Component).GetLocation();
                    const FVector L=Body->GetSocketTransform(TEXT("hand_l"),RTS_Component).GetLocation()-Base;
                    const FVector R=Body->GetSocketTransform(TEXT("hand_r"),RTS_Component).GetLocation()-Base;
                    const double Down=Runner.OuterProp->GetForwardVector().Z;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_STRIDE sample=%d left=%s right=%s down=%.3f"),
                        Sample,*L.ToString(),*R.ToString(),Down);
                    FString StrideFolder;
                    if (FParse::Value(FCommandLine::Get(),TEXT("AimShots="),StrideFolder))
                        FScreenshotRequest::RequestScreenshot(StrideFolder/(Sample==0 ? FString(TEXT("stride.png")) :
                            FString::Printf(TEXT("stride_%d.png"),Sample)),false,false);
                    ++Sample;
                }
                if (Now-SprintStart<.9) return;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CARRY frames=%d free_cm=%.2f carry_cm=%.2f range_cm=%.2f..%.2f"),Strides,MaxFree-MinFree,MaxCarry-MinCarry,MinFree,MaxFree);
                // Gesto 11 full sprint in the gallery spans 5.87..38.17 cm.
                // This short in-game window can miss a peak. Test both sides of
                // the swing here, and compare every rotation in gesto11_arm.cjs.
                Passed&=Strides>=5 && MinFree<14. && MaxFree>28. && MaxCarry-MinCarry>10.;
                const double Turned=FVector::DotProduct(Runner.GetActorForwardVector(),Side);
                const bool Ok=Runner.Sprinting() && !Runner.bFiring && Runner.LastShotAt<SprintStart+.1 && Turned>.9;
                Passed&=Ok;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_AIM_SPRINT sprinting=%d firing=%d shot_after=%.2f turned=%.3f ok=%d"),
                    Runner.Sprinting(),Runner.bFiring,Runner.LastShotAt-SprintStart,Turned,Ok);
                FString Folder;
                if (FParse::Value(FCommandLine::Get(),TEXT("AimShots="),Folder))
                    FScreenshotRequest::RequestScreenshot(Folder/TEXT("sprint.png"),false,false);
                Runner.StopFire();
                Runner.Walk();
                Trial=2;
                SprintStart=Now;
                return;
            }
            if (Trial==2)
            {
                if (Now-SprintStart<.85) return;
                // Walking/running without firing keeps the body oriented towards the travel path.
                const double WalkTurned=FVector::DotProduct(Runner.GetActorForwardVector(),Side);
                const bool WalkOk=!Runner.Sprinting() && !Runner.bUseControllerRotationYaw &&
                    Runner.GetCharacterMovement()->bOrientRotationToMovement && WalkTurned>.9;
                Passed&=WalkOk;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_AIM_WALK turned=%.3f control=%d orient=%d ok=%d"),
                    WalkTurned,Runner.bUseControllerRotationYaw,Runner.GetCharacterMovement()->bOrientRotationToMovement,WalkOk);
                Runner.StartFire();
                Trial=3;
                SprintStart=Now;
                return;
            }
            if (Now-SprintStart<.8) return;
            // Firing eases the body back to the current view heading and locks control yaw.
            const double Back=FMath::Abs(FRotator::NormalizeAxis(Runner.GetActorRotation().Yaw-PC->GetControlRotation().Yaw));
            const bool Ok=Back<3. && Runner.bUseControllerRotationYaw;
            Passed&=Ok;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_AIM_RETURN yaw_error=%.1f control=%d ok=%d"),Back,Runner.bUseControllerRotationYaw,Ok);
            Runner.StopFire();
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s aim_pose"),Passed ? TEXT("PASS") : TEXT("FAIL"));
            ++Step;
            FPlatformMisc::RequestExit(false);
            return;
        }
        if (Now<At) return;
        if (Phase==0)
        {
            const FVector Barrel=Runner.OuterProp->GetForwardVector();
            const double Held=FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Barrel.Z,-1.,1.)));
            const FVector Tip=Runner.MuzzlePoint(First);
            const FVector Lens=PC->PlayerCameraManager->GetCameraLocation();
            const FVector Look=PC->PlayerCameraManager->GetCameraRotation().Vector();
            const double Ahead=FVector::DotProduct(Runner.MuzzlePoint(false)-Runner.OuterProp->GetComponentLocation(),Barrel);
            // Shoulder view: the body's barrel matches the view. First person: the tip sits just ahead of the lens.
            const bool Ok=Runner.DesignIndex()==Design && Runner.ShowsFirstPerson()==First && Ahead>4. &&
                (First ? FVector::Dist(Tip,Lens)<120. && FVector::DotProduct(Tip-Lens,Look)>5. : FMath::Abs(Held-Pitch)<4.);
            Passed&=Ok;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_AIM_POSE design=%d first=%d pitch=%.0f held=%.1f ahead=%.1f tip=%s lens=%s ok=%d"),
                Design,First,Pitch,Held,Ahead,*Tip.ToString(),*Lens.ToString(),Ok);
            Runner.bPressPending=false;
            Runner.StartFire();
            Phase=1;
            At=Now+.03;
            return;
        }
        Runner.StopFire();
        FString Folder;
        if (FParse::Value(FCommandLine::Get(),TEXT("AimShots="),Folder))
            FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("aim_d%d_%s_p%d.png"),Design,First ? TEXT("fp") : TEXT("tp"),int32(Pitch)),false,false);
        Phase=0;
        ++Step;
        At=Now+1.1;
    }
};

namespace ShadyportAimPoseTest
{
    void Tick(AShadyportCharacter& Runner){ FShadyportAimPoseTest::Tick(Runner); }
}
#endif
