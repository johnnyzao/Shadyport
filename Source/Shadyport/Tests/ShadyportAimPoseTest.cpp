#if !UE_BUILD_SHIPPING
#include "ShadyportCharacter.h"
#include "ShadyportBodyMesh.h"
#include "ShadyportConnection.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

// -ShadyportAimPoseTest [-AimShots=<folder>]: the held barrel follows the view pitch in the
// shoulder view and every streak starts at the barrel the local player sees. Add -AimLeft for the left shoulder.
// Runs solo in TestZone?Admin?Parque?Profile=1?Kit, whose kit holds the KA-47 (4) and the PX9-S (1).
struct FShadyportAimPoseTest
{
    // Exercise the real input callbacks and the local firing tick in TestZone.
    static void CheckRedraw(AShadyportCharacter& R,AShadyportPlayerController& PC,double Now)
    {
        static int32 Index=0,Phase=0;
        static double At=0,First=-1;
        static bool Ok=true;
        if (Index>=6 || Now<At) return;
        const int32 Model=Index<3 ? 1 : 4;
        // The first shot leaves when the draw gesture ends.
        const double Draw=Shipyard::IsPistol(Model) ? .4816 : .56;
        const bool Cancel=Index%3==0;
        if (Phase==0)
        {
            if (!PC.FieldReady() && Now<5.) return;
            Ok&=PC.EquipTestZoneItem(R,Model);
            (R.bCompact ? R.SpareCharge : R.Charge)=R.Capacity();
            At=Now+.9;
            Phase=1;
            return;
        }
        if (Phase==1)
        {
            R.SelectDesign(Model,true);
            Ok&=R.bHolstered;
            if (Index%3==1) R.StartFire();
            // Let the weapon reach the holster.
            At=Now+.7;
            Phase=2;
            return;
        }
        if (Phase==2)
        {
            R.SelectDesign(Model,true);
            Ok&=!R.bHolstered && FMath::IsNearlyEqual(R.EquipUntil-Now,Draw,.001);
            if (Index%3!=1) R.StartFire();
            First=-1;
            At=Now;
            Phase=3;
            return;
        }
        const double Age=Now-At;
        const int32 Shots=R.Capacity()-R.Ammo();
        if (Shots && First<0) First=Age;
        if (Cancel && Phase==3 && Age>=.06)
        {
            Ok&=Age<Draw;
            R.ReleaseFire();
            Phase=4;
        }
        if (Age<1.) return;
        R.ReleaseFire();
        const bool Pass=Cancel ? Shots==0 : First>=Draw-.001 && First<Draw+.05 && (Model==1 ? Shots==1 : Shots>1);
        Ok&=Pass;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_REDRAW_INPUT case=%d shots=%d first=%.3f ok=%d"),Index,Shots,First,int(Pass));
        Phase=0;
        if (++Index==6)
        {
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s redraw"),Ok ? TEXT("PASS") : TEXT("FAIL"));
            FPlatformMisc::RequestExit(false);
        }
    }

    // -ShadyportAimPoseTest -RecoilTest in the standalone TestZone. Measure actual
    // control rotation and ammo after the normal input and shot paths have run.
    static void CheckRecoil(AShadyportCharacter& Runner,APlayerController& PC,double Now)
    {
        static constexpr int32 Models[]={0,4,5,7,1,8,2,6,3};
        static constexpr double ExpectedPeak[]={1.40,2.80,1.26,1.40,.14,.70,1.10,1.45,2.20};
        static int32 Index=0,Phase=0;
        static double At=0,Peak=0,Yaw=0;
        static bool Ok=true;
        if (Index>=UE_ARRAY_COUNT(Models)) return;
        const int32 Target=Index<4 ? 10 : 1;
        if (Phase==0)
        {
            Runner.StopFire();
            auto& Player=*CastChecked<AShadyportPlayerController>(&PC);
            if (!Player.FieldReady() && Now<5.) return;
            Ok&=Player.EquipTestZoneItem(Runner,Models[Index]);
            Ok&=Runner.DesignIndex()==Models[Index];
            (Runner.bCompact ? Runner.SpareCharge : Runner.Charge)=Runner.Capacity();
            Yaw=PC.GetControlRotation().Yaw;
            At=Now+1.;
            Phase=1;
            return;
        }
        if (Now<At) return;
        if (Phase==1)
        {
            if (!Runner.bAiming) Runner.StartAim();
            if (Runner.Aim<.999f && Now-At<1.) return;
            PC.SetControlRotation(FRotator(15,Yaw,0));
            Runner.StartFire();
            Phase=2;
            At=Now;
            return;
        }
        const int32 Count=Runner.Capacity()-Runner.Ammo();
        const FRotator View=PC.GetControlRotation();
        const double Rise=View.Pitch-15.;
        if (Phase==2)
        {
            if (Count<Target && Now-At<4.) return;
            // Keep the trigger held on single-shot weapons through recovery.
            if (Target>1) Runner.StopFire();
            Peak=Rise;
            Phase=3;
            At=Now+.55;
            return;
        }
        Runner.StopFire();
        const bool Pass=Count==Target && FMath::Abs(Peak-ExpectedPeak[Index])<.02 &&
            FMath::Abs(Rise-.3*Peak)<.04 && FMath::Abs(FRotator::NormalizeAxis(View.Yaw-Yaw))<.01;
        Ok&=Pass;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RECOIL model=%d shots=%d peak=%.4f residual=%.4f ok=%d"),
            Models[Index],Count,Peak,Rise,int(Pass));
        Phase=0;
        if (++Index==UE_ARRAY_COUNT(Models))
        {
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s recoil"),Ok ? TEXT("PASS") : TEXT("FAIL"));
            FPlatformMisc::RequestExit(false);
        }
    }

    // Interrupt an automatic MX7 reload, a manual one and an R-880 shell chain.
    static void CheckReloadSwap(AShadyportCharacter& R,AShadyportPlayerController& PC,double Now)
    {
        static int32 Case=0,Phase=0,Reserve=0;
        static double At=0,Deadline=0;
        static bool Ok=true;
        if (Case>=3 || Now<At) return;
        const int32 Model=Case==2 ? 2 : 5;
        const int32 Loaded=Case==1 ? 3 : 0;
        if (Phase==0)
        {
            if (!PC.FieldReady() && Now<5.) return;
            R.StopFire();
            Ok&=PC.EquipTestZoneItem(R,Model) && R.DesignIndex()==Model;
            R.Charge=R.Capacity();
            R.SpareCharge=8;
            if (R.Reserve()<2)
                Ok&=PC.BuyTestZoneAmmo(ShadyportFieldGrid::AmmoOf(Model)-ShadyportFieldGrid::AmmoBase);
            At=Now+1.;
            Phase=1;
            return;
        }
        if (Phase==1)
        {
            R.bAutoReload=Case==0;
            R.Charge=Loaded;
            Reserve=R.Reserve();
            if (Case!=0) R.Reload();
            At=Now+(Case==0 ? .15 : .7);
            Phase=2;
            return;
        }
        const int32 Shells=Case==2 ? 1 : 0;
        if (Phase==2)
        {
            Deadline=R.ReloadUntil;
            R.SelectDesign(Model,true);
            Ok&=Deadline>Now && R.ReloadUntil==Deadline && !R.bHolstered;
            if (Case==1) R.Swap();
            else R.SelectDesign(1,true);
            Ok&=R.DesignIndex()==1 && !R.ReloadUntil && !R.bReloadChain && R.EquipUntil>Now;
            UE_LOG(LogTemp,Display,TEXT("RELOAD_SWAP case=%d remaining=%.3f draw=%.3f ok=%d"),
                Case,Deadline-Now,R.EquipUntil-Now,int(Ok));
            R.bAutoReload=false;
            At=FMath::Max(Deadline,R.EquipUntil)+.2;
            Phase=3;
            return;
        }
        Ok&=R.SpareCharge==8 && R.Charge==Loaded+Shells && !R.ReloadUntil;
        R.SelectDesign(Model);
        Ok&=R.DesignIndex()==Model && R.Reserve()==Reserve-Shells;
        Phase=0;
        if (++Case==3)
        {
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s reload swap"),Ok ? TEXT("PASS") : TEXT("FAIL"));
            FPlatformMisc::RequestExit(false);
        }
    }

    // -ShadyportAimPoseTest -ShellTest: the R-880 from empty, half full and interrupted, then the AWX from empty and partial.
    static void CheckShells(AShadyportCharacter& Runner,APlayerController& PC,double Now)
    {
        static constexpr int32 Models[]={2,2,2,3,3}, Loaded[]={0,3,0,0,3}, Final[]={6,4,1,5,5};
        static constexpr double Seconds[]={3.3,.55,1.1,2.8,2.8};
        static int32 Case=0,Phase=0,Last=0;
        static double At=0,Finished=0;
        static bool Ok=true,Steps=true;
        if (Case>=UE_ARRAY_COUNT(Models)) return;
        if (Phase==0)
        {
            auto& Player=*CastChecked<AShadyportPlayerController>(&PC);
            if (!Player.FieldReady() && Now<5.) return;
            Runner.StopFire();
            Ok&=Player.EquipTestZoneItem(Runner,Models[Case]) && Runner.DesignIndex()==Models[Case];
            Runner.Charge=Runner.Capacity();
            if (!Runner.Reserve())
                Ok&=Player.BuyTestZoneAmmo(ShadyportFieldGrid::AmmoOf(Models[Case])-ShadyportFieldGrid::AmmoBase) && Runner.Reserve()>=6;
            At=Now+1.;
            Phase=1;
            return;
        }
        if (Now<At) return;
        if (Phase==1)
        {
            Last=Runner.Charge=Loaded[Case];
            Runner.ReloadUntil=0;
            Runner.Reload();
            Ok&=Runner.ReloadUntil>0;
            At=Now;
            Finished=0;
            Steps=true;
            Phase=2;
            return;
        }
        if (Runner.Charge!=Last)
        {
            if (Runner.Charge>Last) { Steps&=Runner.Charge==(ShadyportFps::LoadsByShell(Models[Case]) ? Last+1 : Runner.Capacity()); Finished=Now-At; }
            Last=Runner.Charge;
            if (Case==2 && Last==2) { Runner.StartFire(); Phase=3; }
        }
        // Wait past the end to catch an extra shell.
        if (Now-At<Seconds[Case]+.8) return;
        Runner.StopFire();
        const bool Pass=Steps && Runner.Charge==Final[Case] && !Runner.ReloadUntil && FMath::Abs(Finished-Seconds[Case])<.12;
        Ok&=Pass;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SHELLS case=%d model=%d loaded=%d seconds=%.3f ok=%d"),
            Case,Models[Case],Runner.Charge,Finished,int(Pass));
        Phase=0;
        At=0;
        if (++Case==UE_ARRAY_COUNT(Models))
        {
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s shells"),Ok ? TEXT("PASS") : TEXT("FAIL"));
            FPlatformMisc::RequestExit(false);
        }
    }

    static void CheckDryFire(AShadyportCharacter& R,AShadyportPlayerController& PC,double Now)
    {
        static int32 Phase=0;
        static double At=0,ShotAt=0;
        static float Peak=0;
        static bool Ok=true;
        if (Phase==0)
        {
            if (!PC.FieldReady() && Now<5.) return;
            R.bAutoReload=false;
            Ok=PC.EquipTestZoneItem(R,4) && R.DesignIndex()==4;
            R.Charge=0;
            R.Crouch();
            At=Now+1.5;
            Phase=1;
            return;
        }
        const float Weight=CastChecked<UShadyportBodyMesh>(R.GetMesh())->WorldPoseWeight();
        if (Phase==2 || Phase==3)
        {
            Peak=FMath::Max(Peak,Weight);
            Ok&=R.Ammo()==0 && R.LastShotAt==ShotAt;
        }
        if (Now<At || Phase>4) return;
        if (Phase==1)
        {
            ShotAt=R.LastShotAt;
            R.StartFire();
            Ok&=R.bPressPending && R.bIsCrouched;
        }
        else if (Phase==2)
        {
            Ok&=R.bFiring && !R.bPressPending;
            R.ReleaseFire();
        }
        else if (Phase==3)
        {
            R.StartAim();
            R.StartFire();
        }
        else
        {
            Ok&=Peak<.001f && Weight>.99f && R.LastShotAt==ShotAt;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s dry fire peak=%.4f aimed=%.4f"),Ok ? TEXT("PASS") : TEXT("FAIL"),Peak,Weight);
            FPlatformMisc::RequestExit(false);
        }
        ++Phase;
        At=Now+.6;
    }

    static void Tick(AShadyportCharacter& Runner)
    {
        static const float Pitches[]={0.f,-60.f,40.f};
        static const uint8 Designs[]={4,1};
        constexpr int32 Count=UE_ARRAY_COUNT(Designs)*UE_ARRAY_COUNT(Pitches);
        static int32 Step=0;
        static int32 Phase=0;
        static bool Passed=true;
        static double At=-1;
        static float Yaw=0;
        auto* PC=Cast<APlayerController>(Runner.GetController());
        const double Now=Runner.GetWorld()->GetTimeSeconds();
        if (!PC || Step>Count) return;
        if (FParse::Param(FCommandLine::Get(),TEXT("RedrawTest"))) return CheckRedraw(Runner,*CastChecked<AShadyportPlayerController>(PC),Now);
        if (FParse::Param(FCommandLine::Get(),TEXT("RecoilTest"))) return CheckRecoil(Runner,*PC,Now);
        if (FParse::Param(FCommandLine::Get(),TEXT("ReloadSwapTest"))) return CheckReloadSwap(Runner,*CastChecked<AShadyportPlayerController>(PC),Now);
        if (FParse::Param(FCommandLine::Get(),TEXT("ShellTest"))) return CheckShells(Runner,*PC,Now);
        // -AimLeft repeats every check over the left shoulder, with the mirrored left-handed hold.
        static const bool bLeft=FParse::Param(FCommandLine::Get(),TEXT("AimLeft"));
        if (bLeft) Runner.PerspectiveOptions.ShoulderMode=ShadyportSettings::EShoulderMode::Left;
        if (FParse::Param(FCommandLine::Get(),TEXT("DryFireTest"))) return CheckDryFire(Runner,*CastChecked<AShadyportPlayerController>(PC),Now);
        if (At<0) { At=Now+2.; Yaw=PC->GetControlRotation().Yaw; }
        const int32 Index=FMath::Min(Step,Count-1);
        const int32 Design=Designs[Index/UE_ARRAY_COUNT(Pitches)];
        const float Pitch=Pitches[Index%UE_ARRAY_COUNT(Pitches)];
        if (Step<Count)
        {
            Runner.Utility=0;
            if (Runner.DesignIndex()!=Design) Runner.SelectDesign(Design);
            // The relaxed third-person carry is intentionally low. Request the actual aim state.
            if (!Runner.bAiming) Runner.StartAim();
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
                if (Runner.DesignIndex()!=4) Runner.SelectDesign(4);
                Runner.EndAim();
                Runner.Charge=Runner.Capacity();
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
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_AIM_STRAFE design=%d speed=%.0f shot_age=%.2f level=%.1f facing=%.3f ok=%d"),
                    Runner.DesignIndex(),Runner.GetVelocity().Size2D(),Now-Runner.LastShotAt,Level,Facing,Ok);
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
                // The trigger stays down: starting the sprint must release it and turn the body to the path.
                // Sample before reaching the garage wall, while the feet still travel.
                static int32 Sample=0;
                static double MinFree=1000.,MaxFree=-1000.,MinCarry=1000.,MaxCarry=-1000.;
                static int32 Strides=0;
                if (Now-SprintStart>.36 && Runner.GetVelocity().Size2D()>600.)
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
                    // Every weapon is carried up beside the head (approved 18 Dec 2026).
                    Passed&=Carry.Z>25. && Runner.OuterProp->GetForwardVector().Z>.9;
                    ++Strides;
                }
                if (Sample<5 && Now-SprintStart>.32+.1*Sample && Runner.GetVelocity().Size2D()>600.)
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
                // Gesture 11 full sprint in the gallery spans 5.87..38.17 cm.
                // This short in-game window can miss a peak. Test both sides of
                // the swing here, and compare every rotation in gesture11_arm.cjs.
                Passed&=Strides>=5 && MinFree<14. && MaxFree>28. && MaxCarry-MinCarry>5.;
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
            if (Trial>3)
            {
                // A new press with the sprint key held, first in a jump and then on the ground: the shot
                // leaves at once, the run pace stays while firing and the sprint returns by itself.
                static int32 Stage=0;
                static double StageAt=0, PressedAt=0, Takeoff=0;
                static bool bShotInAir=false;
                auto* Move=Runner.GetCharacterMovement();
                const bool bJump=Trial==4;
                const double Speed=Runner.GetVelocity().Size2D();
                Runner.Forward();
                if (Stage==0)
                {
                    Runner.SetActorLocationAndRotation(FVector(-16800,-11500,3598),View,false,nullptr,ETeleportType::ResetPhysics);
                    Runner.Charge=Runner.Capacity();
                    Runner.Run();
                    bShotInAir=false;
                    StageAt=Now; Stage=1;
                }
                else if (Stage==1 && Now-StageAt>.7 && Runner.Sprinting() && Speed>600. && Move->IsMovingOnGround())
                {
                    if (bJump) Runner.Jump();
                    StageAt=Now; Stage=2;
                }
                else if (Stage==2 && (!bJump || (Move->IsFalling() && Now-StageAt>.15)))
                {
                    Takeoff=Speed;
                    PressedAt=Now;
                    Runner.StartFire();
                    Stage=3;
                }
                else if (Stage==3)
                {
                    if (Runner.LastShotAt>=PressedAt && Move->IsFalling()) bShotInAir=true;
                    if (Now-PressedAt<.1) return;
                    const bool Ok=Runner.LastShotAt>=PressedAt && Runner.bFiring && !Runner.Sprinting() && Runner.bShiftHeld &&
                        (!bJump || (bShotInAir && Speed>Takeoff-40.));
                    Passed&=Ok;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SPRINT_FIRE jump=%d shot=%d air=%d speed=%.0f..%.0f ok=%d"),
                        bJump,Runner.LastShotAt>=PressedAt,bShotInAir,Takeoff,Speed,Ok);
                    Stage=4;
                }
                else if (Stage==4 && Now-PressedAt>1.1)
                {
                    const bool Ok=Runner.bFiring && !Runner.Sprinting() && Now-Runner.LastShotAt<.3 &&
                        Move->IsMovingOnGround() && Speed<450.;
                    Passed&=Ok;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SPRINT_HOLD jump=%d speed=%.0f firing=%d ok=%d"),bJump,Speed,Runner.bFiring,Ok);
                    Runner.StopFire();
                    StageAt=Now; Stage=5;
                }
                else if (Stage==5 && Now-StageAt>.8)
                {
                    const bool Ok=Runner.Sprinting() && !Runner.bFiring && Speed>600.;
                    Passed&=Ok;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SPRINT_RESUME jump=%d speed=%.0f ok=%d"),bJump,Speed,Ok);
                    Runner.StopJumping();
                    Runner.Walk();
                    Stage=0;
                    if (++Trial<6) return;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s aim_pose"),Passed ? TEXT("PASS") : TEXT("FAIL"));
                    ++Step;
                    FPlatformMisc::RequestExit(false);
                }
                return;
            }
            if (Now-SprintStart<.8) return;
            // Firing eases the body back to the current view heading and locks control yaw.
            const double Back=FMath::Abs(FRotator::NormalizeAxis(Runner.GetActorRotation().Yaw-PC->GetControlRotation().Yaw));
            const bool Ok=Back<3. && Runner.bUseControllerRotationYaw;
            Passed&=Ok;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_AIM_RETURN yaw_error=%.1f control=%d ok=%d"),Back,Runner.bUseControllerRotationYaw,Ok);
            Runner.StopFire();
            Trial=4;
            return;
        }
        if (Now<At) return;
        if (Phase==0)
        {
            const FVector Barrel=Runner.OuterProp->GetForwardVector();
            const double Held=FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Barrel.Z,-1.,1.)));
            const FVector Tip=Runner.MuzzlePoint();
            const FVector Lens=PC->PlayerCameraManager->GetCameraLocation();
            const double Ahead=FVector::DotProduct(Tip-Runner.OuterProp->GetComponentLocation(),Barrel);
            const FVector Offset=FRotator(0,PC->GetControlRotation().Yaw,0).UnrotateVector(Tip-Runner.ShotOrigin());
            // Shoulder view: the body's barrel matches the view.
            const double Error=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(
                FVector::DotProduct(Barrel,PC->GetControlRotation().Vector()),-1.,1.)));
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_BORE design=%d pitch=%.0f left=%d error_deg=%.3f"),
                Design,Pitch,int(bLeft),Error);
            const bool Ok=Runner.DesignIndex()==Design && Ahead>4. && FMath::Abs(Held-Pitch)<4. && Error<4.;
            Passed&=Ok;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_AIM_POSE design=%d pitch=%.0f held=%.1f ahead=%.1f lateral=%.1f reach=%.1f drop=%.1f tip=%s lens=%s ok=%d"),
                Design,Pitch,Held,Ahead,Offset.Y,Offset.X,Offset.Z,*Tip.ToString(),*Lens.ToString(),Ok);
            Runner.bPressPending=false;
            Runner.StartFire();
            Phase=1;
            At=Now+.03;
            return;
        }
        Runner.StopFire();
        FString Folder;
        if (FParse::Value(FCommandLine::Get(),TEXT("AimShots="),Folder))
            FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("aim_d%d_tp_p%d.png"),Design,int32(Pitch)),false,false);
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
